// haxdl (console version)
//
// Top screen   : log of each item's result
// Bottom screen: current progress / summary
// Starts automatically. All OK -> chainload sdmc:/boot.3dsx, otherwise halt (infinite loop) with the error shown.
//
// Size-optimized: no stdio/printf/console (see rt.c), no sdmc devoptab (FSUSER calls),
// no mbedtls (small SHA-256 below).

#include <3ds.h>
#include <string.h>

#include "launch.h"
#include "rt.h"

#define URL_MAX      255
#define MAX_REDIRECT 5
#define MAX_ATTEMPTS 3   // download attempts per file (1 + retries)
#define RETRY_WAIT   2   // seconds between attempts
#define BASE_URL     "http://tekito.cloudfree.jp/hax/haxdl"

typedef struct
{
	const char* path;   // SD path; also the URL suffix (BASE_URL + path). Parent dirs are created.
	const char* sha256; // expected hash, lowercase hex (NULL or "" = don't verify)
} item_s;

// ---------------------------------------------------------------------------
// Download list: { SD path (= URL suffix), SHA-256 }
// ---------------------------------------------------------------------------
static const item_s s_items[] =
{
	{ "/3ds/nimdsphax/Readme.txt",      "7057568fb800420677a9cf6e08dce2b4ef1c8365ed3c908db43ed6cd26819bdd" },
	{ "/3ds/nimdsphax/nim_config.xml",   "1788a41d25ca3fdebb723fe2cb0ba3b53261463fe6d2574d0aec0cc48c385976" },
	{ "/3ds/nimdsphax/nimdsphax.3dsx",   "ddb6b48aa66e061b20a934221de13bdcea937cd6a4b378ae0a3b367f6b3a602a" },
	{ "/3ds/nimdsphax/nimdsphax.smdh",   "1765af342f29cc1bfc3a8350c3fdbbe0b2f3b891b7808e27d0cc4ad3908dc66b" },
	{ "/3ds/nimdsphax/nimdsphax.xml",    "32256f5ced984a74eace0f348fa429ba2f70faff2f20a3fa5a9b49da22a9d086" },
	{ "/SafeB9SInstaller.bin",           "5c31f0feee8d5a7ae840b28456498797ada7384e5bc74750deb149f6fb9fd154" },
	{ "/cias/FBI.cia",                   "09b535826caa9b04a682ec07e0df605b5d8774af35b4dd77955e6c913df1a48b" },
	{ "/cias/ftpd-classic.cia",          "4094e0d86d7fb457c187dfd47847e280cbc26f131dff9292b69648a367735321" },
	{ "/boot.firm",                    "0d563fcb82f066474ba7839b2be314829dde20d473290065210c255f7dda7ed9" },
	{ "/boot9strap/boot9strap.firm",     "72002296d1b8b1d4e462ea340124d836ba7f8d6bf16617f369ed90983c42bb98" },
	{ "/boot9strap/boot9strap.firm.sha", "a8e163486b124685709492059344d347544745c95ece3b66a8cea373722def52" },
	{ "/gm9/scripts/GM9Megascript.gm9",  "d2597ef60153cd2e53ee8c9a0bbe264de6d4966cf3cd4f2d6aff5f0e53a54860" },
	{ "/gm9/scripts/NANDManager.gm9",    "16fdc962821f1eae88042a0e7dd1ffe149e05084839ac0f4003aaa8a90f0bdc3" },
	{ "/luma/payloads/GodMode9.firm",    "596a3d5af92d60e6c39612a33a90c095c37e822f4a4351b4b4100e026249c9cc" },
	{ "/config/ssl/cacert.pem",         "796f1389bfea13c0ed78f663b765baaff54a508e5483786bd6ece73c5e3e3cbe" },
	// Last: overwrites sdmc:/boot.3dsx (hbmenu). This app does not use romfs, so the
	// file is not held open even if this app was itself launched as boot.3dsx.
	{ "/boot.3dsx",                      "ee0759707f87bf16d17c5dbe3332d1c5f57bc80b27ef7eaf375b20fb7ec7aefb" },
};

#define NUM_ITEMS (sizeof(s_items)/sizeof(s_items[0]))

typedef enum
{
	RESULT_OK = 0,      // downloaded, hash matched
	RESULT_SKIPPED,     // already on SD with matching hash, not downloaded
	RESULT_UNVERIFIED,  // downloaded, no hash given
	RESULT_MISMATCH,    // hash mismatch (download discarded)
	RESULT_FAILED,      // network / HTTP / SD error
	RESULT_COUNT
} result_e;

static Console s_top, s_bot;
static FS_Archive s_sd;
static u8 s_buf[0x4000]; // shared I/O buffer (download / hashing)

// ---------------------------------------------------------------------------
// SHA-256
// ---------------------------------------------------------------------------
typedef struct { u32 h[8], len; u8 buf[64]; } sha256_s;

static const u32 s_shaK[64] =
{
	0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
	0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
	0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
	0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
	0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
	0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
	0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
	0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2,
};

#define ROR(x,n) ((x) >> (n) | (x) << (32 - (n)))

static void shaBlock(u32* h, const u8* p)
{
	u32 w[64], s[8];
	for (int i = 0; i < 64; i ++)
	{
		if (i < 16)
			w[i] = p[i*4] << 24 | p[i*4+1] << 16 | p[i*4+2] << 8 | p[i*4+3];
		else
		{
			u32 a = w[i-15], b = w[i-2];
			w[i] = w[i-16] + w[i-7] + (ROR(a,7) ^ ROR(a,18) ^ (a >> 3)) + (ROR(b,17) ^ ROR(b,19) ^ (b >> 10));
		}
	}
	memcpy(s, h, sizeof(s));
	for (int i = 0; i < 64; i ++)
	{
		u32 a = s[0], e = s[4];
		u32 t1 = s[7] + (ROR(e,6) ^ ROR(e,11) ^ ROR(e,25)) + ((e & s[5]) ^ (~e & s[6])) + s_shaK[i] + w[i];
		u32 t2 = (ROR(a,2) ^ ROR(a,13) ^ ROR(a,22)) + ((a & s[1]) ^ (a & s[2]) ^ (s[1] & s[2]));
		for (int j = 7; j; j --) s[j] = s[j-1];
		s[4] += t1;
		s[0] = t1 + t2;
	}
	for (int i = 0; i < 8; i ++) h[i] += s[i];
}

static void shaInit(sha256_s* c)
{
	static const u32 h0[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
	memcpy(c->h, h0, sizeof(h0));
	c->len = 0;
}

static void shaUpdate(sha256_s* c, const u8* p, size_t n)
{
	while (n --)
	{
		c->buf[c->len ++ & 63] = *p ++;
		if (!(c->len & 63)) shaBlock(c->h, c->buf);
	}
}

// Finish and write the digest as lowercase hex
static void shaFinish(sha256_s* c, char hex[65])
{
	u32 hi = c->len >> 29, lo = c->len << 3; // length in bits, big endian
	u8 b = 0x80;
	shaUpdate(c, &b, 1);
	for (b = 0; (c->len & 63) != 56;) shaUpdate(c, &b, 1);
	for (int i = 0; i < 8; i ++) { b = (i < 4 ? hi : lo) >> (24 - (i & 3)*8); shaUpdate(c, &b, 1); }
	for (int i = 0; i < 64; i ++) hex[i] = "0123456789abcdef"[c->h[i >> 3] >> (28 - (i & 7)*4) & 15];
	hex[64] = 0;
}

// ---------------------------------------------------------------------------
// Console helpers
// ---------------------------------------------------------------------------
static void flushScreens(void)
{
	gfxFlushBuffers();
	gfxSwapBuffers();
}

// Bottom screen: fixed header + 4 status lines + key hint
static void drawStatus(const char* l1, const char* l2, const char* l3, const char* l4, const char* hint)
{
	const char* l[4] = { l1, l2, l3, l4 };
	conSelect(&s_bot);
	for (int i = 0; i < 4; i ++)
		conPrintf("\x1b[%d;1H\x1b[2K%.38s", i + 4, l[i] ? l[i] : "");
	if (hint)
		conPrintf("\x1b[29;1H\x1b[2K%.38s", hint);
	conSelect(&s_top);
	flushScreens();
}

// ---------------------------------------------------------------------------
// SD helpers (paths are relative to the SD root, ASCII)
// ---------------------------------------------------------------------------
static Result sdOpen(Handle* f, const char* path, u32 flags)
{
	return FSUSER_OpenFile(f, s_sd, fsMakePath(PATH_ASCII, path), flags, 0);
}

static void sdRemove(const char* path)
{
	FSUSER_DeleteFile(s_sd, fsMakePath(PATH_ASCII, path));
}

// mkdir -p for the parent directory of path ("/a/b/file" -> /a, /a/b)
static void makeParentDirs(const char* path)
{
	char tmp[URL_MAX+1];
	fmt(tmp, sizeof(tmp), "%s", path);
	for (char* p = tmp + 1; *p; p ++)
	{
		if (*p != '/') continue;
		*p = 0;
		FSUSER_CreateDirectory(s_sd, fsMakePath(PATH_ASCII, tmp), 0);
		*p = '/';
	}
}

static bool hashMatches(const item_s* item, const char* hex)
{
	return memcmp(item->sha256, hex, 65) == 0;
}

// True if the file already exists on SD and its SHA-256 matches the expected hash.
static bool alreadyInstalled(const item_s* item, int index)
{
	if (!item->sha256 || !item->sha256[0]) return false; // no hash: always download

	char l1[64], hex[65];
	fmt(l1, sizeof(l1), "[%d/%d] Checking SD...", index + 1, NUM_ITEMS);
	drawStatus(l1, NULL, item->path, NULL, NULL);

	Handle f;
	if (R_FAILED(sdOpen(&f, item->path, FS_OPEN_READ))) return false;

	sha256_s sha;
	shaInit(&sha);
	u32 got, off = 0;
	Result rc;
	while (R_SUCCEEDED(rc = FSFILE_Read(f, &got, off, s_buf, sizeof(s_buf))) && got)
	{
		shaUpdate(&sha, s_buf, got);
		off += got;
	}
	FSFILE_Close(f);
	shaFinish(&sha, hex);
	return R_SUCCEEDED(rc) && hashMatches(item, hex);
}

// ---------------------------------------------------------------------------
// Installer logic (same as hbmenu)
// ---------------------------------------------------------------------------

// Open a GET request, following redirects. On success ctx is open and *code is set.
static Result openRequest(httpcContext* ctx, const char* path, u32* code)
{
	char url[URL_MAX+1];
	fmt(url, sizeof(url), BASE_URL "%s", path);

	for (int redirects = 0;; redirects ++)
	{
		Result rc = httpcOpenContext(ctx, HTTPC_METHOD_GET, url, 1);
		if (R_FAILED(rc)) return rc;

		httpcSetSSLOpt(ctx, SSLCOPT_DisableVerify);
		httpcSetKeepAlive(ctx, HTTPC_KEEPALIVE_DISABLED);
		httpcAddRequestHeaderField(ctx, "User-Agent", "haxdl/1.0");
		httpcAddRequestHeaderField(ctx, "Connection", "close");

		rc = httpcBeginRequest(ctx);
		if (R_SUCCEEDED(rc)) rc = httpcGetResponseStatusCode(ctx, code);
		if (R_FAILED(rc))
		{
			httpcCloseContext(ctx);
			return rc;
		}

		bool isRedirect = *code >= 301 && *code <= 308 && *code != 304;
		if (!isRedirect || redirects >= MAX_REDIRECT)
			return 0;

		char location[URL_MAX+1];
		if (R_FAILED(httpcGetResponseHeader(ctx, "Location", location, sizeof(location))) || !location[0])
			return 0;

		httpcCloseContext(ctx);
		if (location[0] == '/')
		{
			// Relative redirect: keep scheme://host (url is "http://..." or "https://...")
			char* p = url + 8;
			while (*p && *p != '/') p ++;
			*p = 0;
			size_t len = p - url;
			fmt(p, sizeof(url) - len, "%s", location);
		} else
			fmt(url, sizeof(url), "%s", location);
	}
}

static result_e downloadOne(const item_s* item, int index, int attempt, char actualHex[65], u32* outBytes, char* err, size_t errSize)
{
	char tmpPath[URL_MAX+16];
	fmt(tmpPath, sizeof(tmpPath), "%s.tmp", item->path);

	actualHex[0] = 0;
	*outBytes = 0;
	err[0] = 0;

	char l1[64], l2[64], l4[64] = "";
	if (attempt > 1)
		fmt(l4, sizeof(l4), "Retry %d/%d", attempt - 1, MAX_ATTEMPTS - 1);
	fmt(l1, sizeof(l1), "[%d/%d] Connecting...", index + 1, NUM_ITEMS);
	drawStatus(l1, NULL, item->path, l4, NULL);

	httpcContext ctx;
	u32 code = 0;
	Result rc = openRequest(&ctx, item->path, &code);
	if (R_FAILED(rc))
	{
		fmt(err, errSize, "request failed: %08lX", rc);
		return RESULT_FAILED;
	}
	if (code != 200)
	{
		fmt(err, errSize, "HTTP status %lu", code);
		httpcCloseContext(&ctx);
		return RESULT_FAILED;
	}

	u32 contentSize = 0;
	httpcGetDownloadSizeState(&ctx, NULL, &contentSize);

	makeParentDirs(item->path);
	Handle out;
	if (R_FAILED(sdOpen(&out, tmpPath, FS_OPEN_WRITE | FS_OPEN_CREATE)))
	{
		fmt(err, errSize, "cannot create %s", tmpPath);
		httpcCloseContext(&ctx);
		return RESULT_FAILED;
	}
	FSFILE_SetSize(out, 0);

	sha256_s sha;
	shaInit(&sha);

	bool writeFailed = false;
	u32 total = 0;
	fmt(l1, sizeof(l1), "[%d/%d] Downloading...", index + 1, NUM_ITEMS);
	do
	{
		u32 got = 0, written = 0;
		rc = httpcDownloadData(&ctx, s_buf, sizeof(s_buf), &got);
		if (got)
		{
			shaUpdate(&sha, s_buf, got);
			if (R_FAILED(FSFILE_Write(out, &written, total, s_buf, got, 0)) || written != got)
				writeFailed = true;
			total += got;
		}

		if (contentSize)
			fmt(l2, sizeof(l2), "%lu / %lu KB", total / 1024, contentSize / 1024);
		else
			fmt(l2, sizeof(l2), "%lu KB", total / 1024);
		drawStatus(l1, l2, item->path, l4, NULL);
	} while (rc == (Result)HTTPC_RESULTCODE_DOWNLOADPENDING && !writeFailed);

	if (R_FAILED(FSFILE_Flush(out))) writeFailed = true;
	FSFILE_Close(out);
	httpcCloseContext(&ctx);
	*outBytes = total;
	shaFinish(&sha, actualHex);

	if (R_FAILED(rc) || writeFailed)
	{
		if (writeFailed)
			fmt(err, errSize, "SD write failed");
		else
			fmt(err, errSize, "download failed: %08lX", rc);
		sdRemove(tmpPath);
		return RESULT_FAILED;
	}

	bool hasHash = item->sha256 && item->sha256[0];
	bool match = hasHash && hashMatches(item, actualHex);

	if (hasHash && !match)
	{
		sdRemove(tmpPath); // bad download: discard it
		return RESULT_MISMATCH;
	}

	sdRemove(item->path); // rename fails if the target exists
	if (R_FAILED(FSUSER_RenameFile(s_sd, fsMakePath(PATH_ASCII, tmpPath), s_sd, fsMakePath(PATH_ASCII, item->path))))
	{
		fmt(err, errSize, "cannot rename to %s", item->path);
		sdRemove(tmpPath);
		return RESULT_FAILED;
	}

	return hasHash ? RESULT_OK : RESULT_UNVERIFIED;
}

// Skip if already installed; otherwise download, retrying on network errors and
// hash mismatches (a mismatch may be a truncated/corrupted transfer).
static result_e installOne(const item_s* item, int index, char actualHex[65], u32* outBytes, int* outAttempts, char* err, size_t errSize)
{
	actualHex[0] = 0;
	*outBytes = 0;
	*outAttempts = 0;
	err[0] = 0;

	if (alreadyInstalled(item, index))
		return RESULT_SKIPPED;

	result_e r = RESULT_FAILED;
	for (int attempt = 1; attempt <= MAX_ATTEMPTS; attempt ++)
	{
		*outAttempts = attempt;
		r = downloadOne(item, index, attempt, actualHex, outBytes, err, errSize);
		if (r != RESULT_FAILED && r != RESULT_MISMATCH)
			break;

		if (attempt < MAX_ATTEMPTS)
		{
			conPrintf("\x1b[33m  retry %d/%d:\x1b[0m %.40s\n", attempt, MAX_ATTEMPTS - 1,
				r == RESULT_MISMATCH ? "SHA256 mismatch" : err);
			flushScreens();
			svcSleepThread((s64)RETRY_WAIT * 1000000000LL);
		}
	}
	return r;
}

// Returns true if every item ended up OK / SKIPPED / UNVERIFIED.
static bool runInstaller(void)
{
	conSelect(&s_top);
	conPrintf("haxdl: %d items\n\n", NUM_ITEMS);
	drawStatus("Starting...", NULL, NULL, NULL, "Please wait...");

	int counts[RESULT_COUNT] = { 0 };

	Result rc = httpcInit(0);
	if (R_FAILED(rc))
	{
		char l2[64];
		fmt(l2, sizeof(l2), "httpcInit failed: %08lX", rc);
		conPrintf("\x1b[31m%s\x1b[0m\n", l2);
		drawStatus("Error", l2, "No access to http:C?", NULL, NULL);
		return false;
	}

	// Details of the first failed item (shown on the bottom screen)
	char ng1[96] = "", ng2[96] = "";
	int numNg = 0;

	for (u32 i = 0; i < NUM_ITEMS; i ++)
	{
		const item_s* item = &s_items[i];
		char actual[65], err[320];
		u32 bytes;
		int attempts;
		result_e r = installOne(item, i, actual, &bytes, &attempts, err, sizeof(err));
		counts[r] ++;

		// Top screen log
		switch (r)
		{
			case RESULT_OK:
				conPrintf("\x1b[32m[OK]\x1b[0m     %s (%lu B)\n", item->path, bytes);
				break;
			case RESULT_SKIPPED:
				conPrintf("\x1b[36m[SKIP]\x1b[0m   %s (already OK)\n", item->path);
				break;
			case RESULT_UNVERIFIED:
				conPrintf("\x1b[33m[NOHASH]\x1b[0m %s (%lu B)\n", item->path, bytes);
				break;
			case RESULT_MISMATCH:
				conPrintf("\x1b[31m[HASH NG]\x1b[0m %s\n  got %.40s...\n", item->path, actual);
				break;
			default:
				conPrintf("\x1b[31m[FAIL]\x1b[0m   %s\n  %s\n", item->path, err);
				break;
		}
		flushScreens();

		if (r != RESULT_MISMATCH && r != RESULT_FAILED) continue;
		if (numNg ++) continue;

		if (r == RESULT_MISMATCH)
		{
			fmt(ng1, sizeof(ng1), "NG #%lu: SHA256 mismatch x%d", i + 1, attempts);
			fmt(ng2, sizeof(ng2), "got %.24s...", actual);
		} else
		{
			fmt(ng1, sizeof(ng1), "NG #%lu: %.80s", i + 1, err);
			fmt(ng2, sizeof(ng2), "%.90s", item->path); // never show the URL
		}
	}

	httpcExit();

	char l1[64], l2[64];
	fmt(l1, sizeof(l1), "Done: %d items", NUM_ITEMS);
	fmt(l2, sizeof(l2), "OK %d Skip %d NoHash %d NG %d Fail %d",
		counts[RESULT_OK], counts[RESULT_SKIPPED], counts[RESULT_UNVERIFIED],
		counts[RESULT_MISMATCH], counts[RESULT_FAILED]);
	if (numNg > 1)
	{
		size_t len = strlen(ng1);
		fmt(ng1 + len, sizeof(ng1) - len, " (+%d more)", numNg - 1);
	}

	conPrintf("\n%s\n%s\n", l1, l2);
	drawStatus(l1, l2, numNg ? ng1 : NULL, numNg ? ng2 : NULL, NULL);
	return numNg == 0;
}

// Show the error and stop here forever, leaving it on screen.
// (svcBreak / a null write did not visibly crash on this setup.)
static void __attribute__((noreturn)) failAndHalt(const char* why)
{
	conSelect(&s_top);
	conPrintf("\n\x1b[31mFAILED: %s\x1b[0m\n", why);
	conSelect(&s_bot);
	conPrintf("\x1b[29;1H\x1b[2K\x1b[31mFAILED - halted. Power off.\x1b[0m");
	conSelect(&s_top);
	flushScreens();

	for (;;)
		svcSleepThread(1000000000LL);
}

int main(void)
{
	gfxInitDefault();
	conInit(&s_top, GFX_TOP);
	conInit(&s_bot, GFX_BOTTOM); // leaves the bottom console selected

	// Bottom header
	conPrintf("\x1b[1;1H\x1b[36mhaxdl\x1b[0m\x1b[2;1H----------------------------------------");
	conSelect(&s_top);

	if (R_FAILED(FSUSER_OpenArchive(&s_sd, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""))))
		failAndHalt("cannot open SD card");

	// Start immediately
	bool ok = runInstaller();
	FSUSER_CloseArchive(s_sd);
	if (!ok)
		failAndHalt("install did not complete");

	if (!launchPrepare3dsx("/boot.3dsx"))
		failAndHalt("cannot open /boot.3dsx");

	conPrintf("\nAll done. Returning to HBL...\nPick nimdsphax from the launcher.\n");
	drawStatus("All done", "Returning to HBL", "Pick nimdsphax there", NULL, NULL);
	svcSleepThread(2000000000LL);

	gfxExit();
	return 0; // the loader starts the target after main() returns
}
