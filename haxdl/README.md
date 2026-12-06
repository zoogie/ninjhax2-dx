# haxdl

A 3DS homebrew tool, launched from the *hax 2.x Homebrew Launcher, that downloads the files needed for CFW setup to the SD card in one go.

**This is an unofficial tool.** It is not affiliated with any of the projects listed below. Please do not contact their authors or support channels about problems with this tool.

## Included software and licenses

Every downloaded file is an **unmodified official release** of its project. Copyright remains with the respective authors.

| SD path | Software | Version | Author(s) | License | Source code |
|---|---|---|---|---|---|
| `/boot.firm` | Luma3DS | v13.5 | LumaTeam (AuroraWright, TuxSH, et al.) | GPL-3.0 + additional terms 7(b)(c) | https://github.com/LumaTeam/Luma3DS/tree/v13.5 |
| `/boot9strap/boot9strap.firm`<br>`/boot9strap/boot9strap.firm.sha` | boot9strap | 1.4 | SciresM, et al. | GPL-3.0 | https://github.com/SciresM/boot9strap/tree/1.4 |
| `/SafeB9SInstaller.bin` | SafeB9SInstaller | v0.0.7 | d0k3 | GPL-3.0 | https://github.com/d0k3/SafeB9SInstaller/tree/v0.0.7 |
| `/luma/payloads/GodMode9.firm`<br>`/gm9/scripts/GM9Megascript.gm9`<br>`/gm9/scripts/NANDManager.gm9` | GodMode9 | v2.2.3 | d0k3, et al. | GPL-3.0 | https://github.com/d0k3/GodMode9/tree/v2.2.3 |
| `/cias/ftpd-classic.cia` | ftpd (classic) | v3.2.1 | mtheall | GPL-3.0 | https://github.com/mtheall/ftpd/tree/v3.2.1 |
| `/cias/FBI.cia` | FBI | 2.6.1 | Steveice10 | MIT | https://github.com/Steveice10/FBI/tree/2.6.1 |
| `/3ds/nimdsphax/*` (5 files) | nimdsphax | v1.0 | luigoalma | Not specified | https://github.com/luigoalma/nimdsphax/tree/v1.0 |
| `/boot.3dsx` | Homebrew Menu (3ds-hbmenu) | v2.4.4 | devkitPro (fincs, WinterMute, et al.) | Not specified | https://github.com/devkitPro/3ds-hbmenu/tree/v2.4.4 |
| `/config/ssl/cacert.pem` | Mozilla CA certificate bundle (curl) | As bundled with Luma3DS v13.5 | Mozilla / curl | MPL-2.0 | https://curl.se/docs/caextract.html |

- **GPL-3.0 software:** the corresponding source code is available at the release tags linked in the table. For the full license text, see https://www.gnu.org/licenses/gpl-3.0.html.
- **Luma3DS** is licensed under GPL-3.0 with additional terms 7(b) and 7(c): keep the author attributions, do not misrepresent the origin, and mark modified versions as such. It is redistributed here unmodified.
- **FBI (MIT):** Copyright (c) Steveice10. For the full license text, see https://github.com/Steveice10/FBI/blob/master/LICENSE.
- **nimdsphax** uses ctr-httpwn (yellows8) and kernelhaxcode_3ds (TuxSH).
- **nimdsphax and Homebrew Menu** do not state a license. They are redistributed here as their official releases, and they will be removed promptly if their authors ask.

For the latest versions and more information, see each project's official releases.

## SHA-256

| Path | SHA-256 |
|---|---|
| `/3ds/nimdsphax/Readme.txt` | `7057568fb800420677a9cf6e08dce2b4ef1c8365ed3c908db43ed6cd26819bdd` |
| `/3ds/nimdsphax/nim_config.xml` | `1788a41d25ca3fdebb723fe2cb0ba3b53261463fe6d2574d0aec0cc48c385976` |
| `/3ds/nimdsphax/nimdsphax.3dsx` | `ddb6b48aa66e061b20a934221de13bdcea937cd6a4b378ae0a3b367f6b3a602a` |
| `/3ds/nimdsphax/nimdsphax.smdh` | `1765af342f29cc1bfc3a8350c3fdbbe0b2f3b891b7808e27d0cc4ad3908dc66b` |
| `/3ds/nimdsphax/nimdsphax.xml` | `32256f5ced984a74eace0f348fa429ba2f70faff2f20a3fa5a9b49da22a9d086` |
| `/SafeB9SInstaller.bin` | `5c31f0feee8d5a7ae840b28456498797ada7384e5bc74750deb149f6fb9fd154` |
| `/cias/FBI.cia` | `09b535826caa9b04a682ec07e0df605b5d8774af35b4dd77955e6c913df1a48b` |
| `/cias/ftpd-classic.cia` | `4094e0d86d7fb457c187dfd47847e280cbc26f131dff9292b69648a367735321` |
| `/boot.firm` | `0d563fcb82f066474ba7839b2be314829dde20d473290065210c255f7dda7ed9` |
| `/boot9strap/boot9strap.firm` | `72002296d1b8b1d4e462ea340124d836ba7f8d6bf16617f369ed90983c42bb98` |
| `/boot9strap/boot9strap.firm.sha` | `a8e163486b124685709492059344d347544745c95ece3b66a8cea373722def52` |
| `/gm9/scripts/GM9Megascript.gm9` | `d2597ef60153cd2e53ee8c9a0bbe264de6d4966cf3cd4f2d6aff5f0e53a54860` |
| `/gm9/scripts/NANDManager.gm9` | `16fdc962821f1eae88042a0e7dd1ffe149e05084839ac0f4003aaa8a90f0bdc3` |
| `/luma/payloads/GodMode9.firm` | `596a3d5af92d60e6c39612a33a90c095c37e822f4a4351b4b4100e026249c9cc` |
| `/config/ssl/cacert.pem` | `796f1389bfea13c0ed78f663b765baaff54a508e5483786bd6ece73c5e3e3cbe` |
| `/boot.3dsx` | `ee0759707f87bf16d17c5dbe3332d1c5f57bc80b27ef7eaf375b20fb7ec7aefb` |

## Credits
- Chainloading 3dsx files uses the *hax 2.x bootloader. The loader code is based on `source/loaders/hax2.c` from [3ds-hbmenu](https://github.com/devkitPro/3ds-hbmenu) (devkitPro).
