// Minimal runtime: replaces libctru's console, newlib's printf/malloc and some
// default init code with small versions that do only what this app needs.

#include "rt.h"

#include <string.h>

// ---------------------------------------------------------------------------
// libctru / newlib overrides
// ---------------------------------------------------------------------------
// Only the services this app needs (default also starts hid and mounts the sdmc devoptab)
void __appInit(void) { srvInit(); aptInit(); fsInit(); }
void __appExit(void) { fsExit(); aptExit(); srvExit(); }

// argv is unused; the default parser also links in 3dslink + the socket layer
void __system_initArgv(void) { }

// Bump allocator. libctru only allocates a few small blocks (APT thread stack, linear/VRAM
// pool nodes) and the process is short-lived, so free() does nothing.
static u8 s_heap[0x10000] __attribute__((aligned(8)));
static u8* s_heapPos = s_heap;

void* __attribute__((used)) memalign(size_t align, size_t size)
{
	u8* p = (u8*)(((uintptr_t)s_heapPos + align - 1) & ~(uintptr_t)(align - 1));
	if (p + size > s_heap + sizeof(s_heap)) return NULL;
	s_heapPos = p + size;
	return p;
}

void* __attribute__((used)) malloc(size_t size) { return memalign(8, size); }
void  __attribute__((used)) free(void* p) { }

// ---------------------------------------------------------------------------
// Formatter
// ---------------------------------------------------------------------------
void vfmt(char* out, size_t n, const char* f, va_list ap)
{
	size_t o = 0;
	for (; *f; f ++)
	{
		char c = *f, tmp[12];
		const char* s = tmp;
		int len = 1, width = 0, prec = -1;
		char pad = ' ';
		if (c == '%')
		{
			c = *++f;
			if (c == '0') { pad = '0'; c = *++f; }
			for (; c >= '0' && c <= '9'; c = *++f) width = width*10 + c - '0';
			if (c == '.') for (prec = 0, c = *++f; c >= '0' && c <= '9'; c = *++f) prec = prec*10 + c - '0';
			while (c == 'l') c = *++f;

			if (c == 's')
			{
				s = va_arg(ap, const char*);
				for (len = 0; s[len] && len != prec; len ++);
			} else if (c == 'd' || c == 'u' || c == 'X')
			{
				u32 v = va_arg(ap, u32), base = c == 'X' ? 16 : 10;
				bool neg = c == 'd' && (s32)v < 0;
				if (neg) v = -v;
				char* p = tmp + sizeof(tmp);
				do { *--p = "0123456789ABCDEF"[v % base]; v /= base; } while (v);
				if (neg) *--p = '-';
				s = p;
				len = tmp + sizeof(tmp) - p;
			} else if (c == 'c')
				tmp[0] = va_arg(ap, int);
			else
				tmp[0] = c; // "%%" and unknown
		} else
			tmp[0] = c;

		for (; width > len; width --) { if (o + 1 < n) out[o] = pad; o ++; }
		for (; len; len --)            { if (o + 1 < n) out[o] = *s; s ++; o ++; }
	}
	out[o < n ? o : n - 1] = 0;
}

void fmt(char* out, size_t n, const char* f, ...)
{
	va_list ap;
	va_start(ap, f);
	vfmt(out, n, f, ap);
	va_end(ap);
}

// ---------------------------------------------------------------------------
// Console
// Framebuffers are 240 px tall and stored column by column, bottom row first:
// pixel (x, y) is fb[x*240 + 239 - y].
// ---------------------------------------------------------------------------
#define CON_ROWS 30
#define RGB(r,g,b) ((r) << 11 | (g) << 6 | (b)) // 5 bits each

extern const u8 default_font_bin[]; // libctru 8x8 font, 256 glyphs, 1 byte per row, MSB = left

static Console* s_con;

static void conClearRows(Console* c, int row, int count)
{
	for (int x = 0; x < c->w * 8; x ++)
		memset(&c->fb[x*240 + 240 - (row + count)*8], 0, count*8*2);
}

void conInit(Console* c, gfxScreen_t screen)
{
	gfxSetScreenFormat(screen, GSP_RGB565_OES);
	gfxSetDoubleBuffering(screen, false);
	gfxSwapBuffersGpu();
	gspWaitForVBlank();

	c->fb = (u16*)gfxGetFramebuffer(screen, GFX_LEFT, NULL, NULL);
	c->w = screen == GFX_TOP ? 50 : 40;
	c->x = c->y = 0;
	c->fg = RGB(24,24,24);
	conClearRows(c, 0, CON_ROWS);
	s_con = c;
}

void conSelect(Console* c)
{
	s_con = c;
}

static void conNewline(Console* c)
{
	c->x = 0;
	if (++ c->y < CON_ROWS) return;

	// Scroll up one text row
	c->y = CON_ROWS - 1;
	for (int x = 0; x < c->w * 8; x ++)
		memmove(&c->fb[x*240 + 8], &c->fb[x*240], (240 - 8) * 2);
	conClearRows(c, CON_ROWS - 1, 1);
}

static void conPutChar(Console* c, u8 ch)
{
	if (c->x >= c->w) conNewline(c);
	const u8* g = &default_font_bin[ch * 8];
	u16* col = &c->fb[c->x*8*240 + 239 - c->y*8];
	for (int dx = 0; dx < 8; dx ++, col += 240)
		for (int dy = 0; dy < 8; dy ++)
			col[-dy] = (g[dy] << dx) & 0x80 ? c->fg : 0;
	c->x ++;
}

static void conWrite(Console* c, const char* s)
{
	static const u16 colors[8] = // ESC[30m..37m
	{
		RGB(0,0,0), RGB(21,0,0), RGB(0,21,0), RGB(21,21,0),
		RGB(0,0,21), RGB(21,0,21), RGB(0,21,21), RGB(24,24,24),
	};

	while (*s)
	{
		char ch = *s ++;
		if (ch == '\n') { conNewline(c); continue; }
		if (ch != 0x1b || *s != '[') { conPutChar(c, ch); continue; }

		// ESC [ n1 ; n2 <cmd>
		int arg[2] = { 0, 0 }, i = 0;
		for (s ++; *s == ';' || (*s >= '0' && *s <= '9'); s ++)
			if (*s == ';') { if (i < 1) i ++; }
			else arg[i] = arg[i]*10 + *s - '0';

		switch (*s)
		{
			case 'H': c->y = arg[0] - 1; c->x = arg[1] - 1; break;   // rows/cols are 1-based
			case 'K': conClearRows(c, c->y, 1); break;                // only "2K" is used
			case 'J': conClearRows(c, 0, CON_ROWS); c->x = c->y = 0; break;
			case 'm': c->fg = arg[0] >= 30 && arg[0] <= 37 ? colors[arg[0] - 30] : colors[7]; break;
		}
		if (*s) s ++;
	}
}

void conPrintf(const char* f, ...)
{
	char buf[256];
	va_list ap;
	va_start(ap, f);
	vfmt(buf, sizeof(buf), f, ap);
	va_end(ap);
	conWrite(s_con, buf);
}
