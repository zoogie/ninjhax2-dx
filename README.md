# b1hax

A PC-free, SD-manipulation-free Nintendo 3DS CFW (`boot9strap` + `Luma3DS`) installation method via *Yo-kai Watch Busters*.

> **Note:** Currently supports **JPN region only**.

## Overview

`b1hax` exploits the QR scanner in the B1F Tekkigun license registration menu using a modified `ninjhax` payload. Leveraging the game's network permissions, it fetches all required files remotely to the SD card and chains directly into the Homebrew Launcher, `nimdsphax`, and `SafeB9SInstaller`—no PC or manual SD card setup required.

## Requirements

### Console
- **JPN** Nintendo 3DS family system on **11.17.0-50J**, Both O3DS/N3DS
- Active internet connection
- Sufficient free space on the SD card

### Game
- *Yo-kai Watch Busters* (JPN) updated to **Ver 2.3**
- Party set to **Jibanyan only**
- B1F Tekkigun tutorial completed

## Usage

1. Save in front of the Tekkigun machine on B1F, exit the game, and **reboot your 3DS**.
2. Launch *Yo-kai Watch Busters* and load the same save file.
3. Open **Busters License Registration** at the Tekkigun machine and scan the QR code for your 3DS model.
4. When **Invalid QR code** appears, press `B` to close the scanner. The screen will flash and boot into the **Homebrew Launcher**.
5. Launch **`nimdsphax`** from the list to start **SafeB9SInstaller**.
6. Follow the instructions for SafeB9SInstaller.

Proceed to finalizing setup (installing core apps, NAND backup, etc.) after rebooting.
GM9 Scripts, FBI.cia, and ftpd-classic.cia have been downloaded.

## Disclaimer

Use at your own risk. The author is not responsible for any bricked consoles, data loss, or bans. Because this exploit relies on specific memory layout, deviating from the game requirements (e.g., party composition or skipping the reboot) may cause it to fail.

## Credits
- **[yw-QR-pwn](https://github.com/0xiuks/yw-QR-pwn)** — 0xiuks
- **ninjhax** — smea & contributors
- **nimdsphax** — zoogie & contributors
- **boot9strap / SafeB9SInstaller** — SciresM, d0k3 & contributors
- **Luma3DS** — LumaTeam & contributors
