NKPatcher 1.2 (U23): what's new compared to NKPatcher 1.1 U04

New features

CCI support. The virtual DVD drive mounts CCI images (compressed ISOs from Repackinator / Cerbios) as well as ISOs, including split games (name.1.cci, name.2.cci). Sectors are decompressed with LZ4 as they are read. Since U23, a dedicated high-priority thread does the CCI reads, as a real DVD drive does. This fixes games that read from a raised IRQL, such as music streaming in Frogger: Ancient Shadow.
E:\NKP12\nkpatcher.ini. One plain-text settings file, read at boot, replaces all the old .bin files. Keys:
LED, FAN, VIDEO, FLICKER, SHADOWC, HDD, BIOSCHECK;
DASH, DUALBOOT, LED_DUALBOOT, DASH_DUALBOOT;
IGR_DASH, IGR_GAME, IGR_FULL.

Missing or invalid keys fall back to config.inc. The file is written by NKPConfig, an on-console editor.

Original BIOS check. At boot, NKPatcher reads the flash, computes its CRC32 and compares it with the 9 Microsoft BIOSes (3944 to 5838). With a non-original BIOS (Cerbios, X2...), it patches nothing and only starts the dashboard, respecting dual boot. It can be turned off with BIOSCHECK = 0.
Configurable IGR, as in Cerbios. Three button combinations: back to the dashboard, restart the current game, and full reboot.
Disk partitions chosen at runtime: F takes the rest of the disk, or F up to 137 GB and G the rest. A partition table already on the disk is always respected.
Minimum clock date (CLOCK_MIN), which works with any BIOS.
Third rescue dashboard, and alternative dashboards for tray-open boot.
Per-game patches in memory, matched by Title ID. Kung Fu Chaos is never forced to 480p, so it no longer shows a corrupted picture.
ernie.asm with a list of fallback paths: it launches the first XBE that exists.

Fixes

Corrupted picture in some games. Leftover code turned the flicker filter on for every game.
Macrovision patch. It now only disables option 1, as M8+ and Cerbios do. Before, it also blocked the video encoder commit, which corrupted the picture.
IGR hook now preserves the ECX and EDX registers.
Reboot loop with forced 480p, caused by the order in which the patches were installed.
nkpatcher.ini read up to 8 KB (it was 2 KB, so later keys were ignored).
Mounting an image no longer fails at random (a return value was checked that the function doesn't return).
Builds the same with old and new NASM versions, and dashboard paths can now be up to 127 characters.

Removed (smaller and simpler)

Runtime config file, virtual EEPROM, Xbox Live block, patch-back MS key.
Tri-boot and King boot (dual boot stays).
clock.xbe check, and the old .bin settings files.

Credits: soilengreen and Claude (Anthropic), 2026, on top of rmenhal's NKPatcher and Xman954's 1.1. A full credits section is in
