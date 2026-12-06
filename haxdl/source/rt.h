#pragma once
// Minimal runtime pieces that replace heavier libctru/newlib parts (size optimization).
#include <3ds.h>
#include <stdarg.h>

// Text console on a screen (8x8 font, RGB565). Understands '\n' and the escapes
// ESC[r;cH (cursor), ESC[2K (clear line), ESC[2J (clear screen), ESC[Nm (0/31/32/33/36).
typedef struct
{
	u16* fb;
	int w, x, y;
	u16 fg;
} Console;

void conInit(Console* c, gfxScreen_t screen);
void conSelect(Console* c);
void conPrintf(const char* f, ...);

// snprintf subset: %s %d %u %X %c %%, flag '0', width, .precision (for %s), 'l' ignored
void fmt(char* out, size_t n, const char* f, ...);
void vfmt(char* out, size_t n, const char* f, va_list ap);
