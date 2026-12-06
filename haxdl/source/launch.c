#include "launch.h"

#include <string.h>

// Chainload sdmc:/boot.3dsx (the homebrew launcher) via the *hax 2.x bootloader.
// We hand control back to HBL and let it launch the next app with the right service
// rights (nimdsphax needs to run inside a target title, which HBL handles).
// Port of 3ds-hbmenu source/loaders/hax2.c, current-process path only.

typedef void (*callBootloader_2x_fn)(Handle file, u32* argbuf, u32 arglength);
#define callBootloader_2x ((callBootloader_2x_fn)0x00100000)

extern void (*__system_retAddr)(void);

// argv buffer: u32 argc, then NUL-separated strings (hbmenu argData_s layout)
static u32 s_argBuf[0x100];
static u32 s_argBufLen;
static Handle s_fileHandle;

static void bootloaderJump(void)
{
	callBootloader_2x(s_fileHandle, s_argBuf, s_argBufLen);
}

bool launchPrepare3dsx(const char* path)
{
	if (R_FAILED(FSUSER_OpenFileDirectly(&s_fileHandle, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""),
		fsMakePath(PATH_ASCII, path), FS_OPEN_READ, 0)))
		return false;

	// argv[0] = "sdmc:/boot.3dsx"
	char* dst = (char*)&s_argBuf[1];
	memcpy(dst, "sdmc:", 5);
	size_t len = strlen(path) + 1;
	memcpy(dst + 5, path, len);
	s_argBuf[0] = 1;
	s_argBufLen = 4 + 5 + len;

	__system_retAddr = bootloaderJump; // runs once main() returns
	return true;
}
