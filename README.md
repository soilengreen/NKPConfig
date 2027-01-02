# NKPConfig

On-console editor of `E:\NKP12\nkpatcher.ini` for **NKPatcher 1.2** (original Xbox).
Change every NKPatcher setting with the controller, pick dashboards with a
file browser and patch the CCI loaders of your games, all without a PC.

## Features

- **UDMA auto** (2.24, NKPatcher 1.2 U36): the fastest UDMA of the disk
  if it says it sees an 80-wire cable. **Only with an 80-wire cable** (2.25):
  with the original cable the disk can say 80-wire too. Order: default
  (UDMA 2), 3, 4, 5, auto. UDMA 3 / 4 / 5 and auto need LT held. In the
  ini: `UDMA = AUTO`. The default is still UDMA 2.
- **VIDEO FIX** (2.23): some games (The Warriors) hang when they are
  launched from a dashboard that was in 720p (UnleashX, XBMC...) and are
  fine from EvoX, which leaves its last picture saved for the next XBE.
  VideoFix (built with `make_videofix.bat`, a separate project) starts the
  video in 480p, leaves its picture saved and launches
  `unfixed_game.xbe`. Put `videofix.bin` next to NKPConfig (like
  `attach.bin`). The VIDEO FIX line installs it in the folder of any game
  (its `default.xbe` becomes `unfixed_game.xbe`, and VideoFix, with
  the game's title ID, title and icon, is the new `default.xbe`) or removes
  it. CCI LOADERS gives it to The Warriors by itself; restoring the loaders
  removes it too.
- **All the settings of `nkpatcher.ini`** (NKPatcher 1.2 U17 or later;
  BIOSCHECK needs U20), with the same rules as NKPatcher, so it never writes
  a value that is not valid:
  LED, FAN, VIDEO, FLICKER, REPEATMODE, SHADOWC, HDD, UDMA, BIOSCHECK, DASH, DUALBOOT,
  LED_DUALBOOT, DASH_DUALBOOT, IGR_DASH, IGR_GAME, IGR_FULL.
- **VIDEO "480p auto"** (2.22, `VIDEO = 3`, needs NKPatcher 1.2 U34): force
  480p only if 480p is on in the dashboard, for the games that ask 480i even
  with 480p on (Antz Extreme Racing, SpongeBob, Broken Sword, Catwoman,
  Hitman 2...). Order on screen: default, 480p auto (the default, as
  NKPatcher 1.2 U35), 480p forced, VGA.
- **Names, not numbers** (2.22): the list shows on / off, level 1-5, F /
  F + G, UDMA 3 (44 MB/s)..., and only the buttons for the IGR combos. The
  ini keeps the usual numbers.
- **UDMA** (2.21, needs NKPatcher 1.2 U26): hard disk speed. 2 = default
  (UDMA 2, 33 MB/s), 3 / 4 / 5 = UDMA 44 / 66 / 100 MB/s if the disk has it.
  3 or more needs an 80-wire cable. Going up needs LT + A; going down is free.
  Booting with the tray open always uses UDMA 2.
- **REPEATMODE** (2.20, needs NKPatcher 1.2 U25): 1 = every video mode change
  is done twice, which fixes the scrambled picture of some games in 480p on a
  v1.6 Xbox (Serious Sam, Fable, Panzer Dragoon Orta...) without the 480p game
  loaders; 0 = once.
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
- On exit: full reboot, so NKPatcher runs again and applies the changes.

## Controls

| Button | Settings list |
|---|---|
| Up / Down | choose a setting |
| Left / Right | change the value (not HDD, nor BIOSCHECK, SHADOWC, REPEATMODE when they are 1) |
| A | BIOSCHECK, SHADOWC, REPEATMODE at 0: set to 1 |
| LT + A | HDD, and BIOSCHECK, SHADOWC, REPEATMODE from 1 to 0: change (beware); UDMA: one step up |
| LT / RT | FAN in steps of 10 % |
| A | DASH: file browser · IGR: capture · CCI LOADERS: patch / restore |
| Y | DASH: on-screen keyboard |
| X | IGR: OFF / previous value |
| Start | save |
| Back | exit (full reboot) |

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
