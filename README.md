# NKPConfig

On-console editor of `E:\NKP12\nkpatcher.ini` for **NKPatcher 1.2** (original Xbox).
Change every NKPatcher setting with the controller, pick dashboards with a
file browser and patch the CCI loaders of your games, all without a PC.

## Features

- **All the settings of `nkpatcher.ini`** (NKPatcher 1.2 U17 or later;
  BIOSCHECK needs U20), with the same rules as NKPatcher, so it never writes
  a value that is not valid:
  LED, FAN, VIDEO, FLICKER, SHADOWC, HDD, BIOSCHECK, DASH, DUALBOOT, LED_DUALBOOT,
  DASH_DUALBOOT, IGR_DASH, IGR_GAME, IGR_FULL.
- **File browser** for `DASH` / `DASH_DUALBOOT`: drives C, E, F, G, folders and
  only `.xbe` files. On-screen keyboard as well.
- **IGR capture**: hold the button combination for 2 seconds.
- **CCI LOADERS**: patches the Repackinator loader (Hermes attach, old and new
  `.cso` versions) so it accepts `.cci` images under NKPatcher, the same patch
  as `parchear_loader_cci.bat` on the PC. Searches `E:\Games`, `F:\Games`,
  `G:\Games` or a folder you choose. The original is kept as
  `default.xbe.cerbios` and can be restored from the same menu.
  If an `attach.bin` (the modern Repackinator loader, unpatched, renamed; not
  included) is next to NKPConfig, every OLD loader is replaced by the modern
  one with the certificate (title ID, title, regions, keys) and the icon of
  the old one, and then patched. Restore gives the old one back.
- On exit: launch the dashboard, or full reboot so NKPatcher applies the
  changes.

## Controls

| Button | Settings list |
|---|---|
| Up / Down | choose a setting |
| Left / Right | change the value (not BIOSCHECK, HDD, SHADOWC) |
| LT + A | BIOSCHECK, HDD, SHADOWC: change (beware) |
| LT / RT | FAN in steps of 10 % |
| A | DASH: file browser · IGR: capture · CCI LOADERS: patch / restore |
| Y | DASH: on-screen keyboard |
| X | IGR: OFF / previous value |
| Start | save |
| Back | exit |

## Install

`make_nkpconfig.bat` leaves everything in the `NKPConfig` folder: copy it to
the Xbox, for example to `E:\Apps\`, and launch `default.xbe`.

It holds `default.jpg` (icon for the dashboards) and, for **XBMC4Gamers**,
`default.tbn`, `fanart.jpg`, `icon.png` and the `_resources` folder (artwork,
screenshots and the `default.xml` synopsis), all unpacked from
`_resources.zip`. Enable the _Resources settings in XBMC4Gamers.

## Building

You need the **Microsoft Xbox Development Kit (XDK)** with Visual Studio .NET
2003. The XDK is **not** included and is not part of this project.

- `make_nkpconfig.bat` (double click works if the `XDK` variable is set), or
- open `NKPConfig.vcproj` and build `Release | Xbox`.

The result is `NKPConfig\default.xbe` (Title ID `4E4B0012`) with the icon inside
(`titleimage.bmp` → `bundler` → `/TITLEIMAGE`).

## Files

| File | |
|---|---|
| `nkpconfig.cpp` | program: screen, controller, menus, browser, CCI tool |
| `nkpini.cpp/.h` | read, check and write `nkpatcher.ini` (plain C) |
| `ccipatch.cpp/.h` | CCI loader patch with its own SHA1 (plain C) |
| `font.h` | 8x16 font from DejaVu Sans Mono |
| `titleimage.bmp`, `titleimage.rdf` | icon inside the XBE |
| `unzip_store.vbs` | unpacks `_resources.zip` (made with no compression) when building |
| `_resources.zip` | `default.jpg` (icon for the dashboards) and the XBMC4Gamers artwork, screenshots and synopsis (unpacked by `make_nkpconfig.bat`) |
| `LEEME.txt` | full notes (Spanish) |

## Credits

- **soilengreen and Claude (Anthropic), 2026**: NKPConfig and NKPatcher 1.2.
- **rmenhal**: the original NKPatcher.
- **Team Resurgent**: CCI format and Repackinator / Hermes loader.
- **DejaVu fonts / Bitstream**: the font used in `font.h`.

If any credit is missing or wrong, please accept my apologies and let me know
so I can correct it.

## License

NKPConfig is free software under the **GNU General Public License version 2**
(see `COPYING`). The font in `font.h` keeps its own license (Bitstream Vera /
DejaVu, see `LICENSE-font.txt`).
