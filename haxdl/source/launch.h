#pragma once
#include <3ds.h>

// Prepare chainloading of a 3dsx on the SD card (path from the SD root, e.g. "/boot.3dsx")
// that starts once main() returns.
// Uses the *hax 2.x bootloader at 0x00100000 (no hb:ldr). Ported from 3ds-hbmenu loaders/hax2.c.
// Returns false if the file cannot be opened.
bool launchPrepare3dsx(const char* path);
