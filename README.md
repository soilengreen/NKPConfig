NKPConfig 2.19: on-console editor for NKPatcher 1.2

NKPConfig is an Xbox application, built with the Microsoft XDK, that edits E:\NKP12\nkpatcher.ini with the controller. No PC or FTP is needed.

Settings

Every nkpatcher.ini key, checked with the same rules as NKPatcher, so it never writes an invalid value:
LED, FAN, VIDEO, FLICKER, SHADOWC, HDD, BIOSCHECK;
DASH, DUALBOOT, LED_DUALBOOT, DASH_DUALBOOT;
IGR_DASH, IGR_GAME, IGR_FULL.
Fan: default (the factory 20 %), then 21 to 100 %, in steps of 1 or 10.
Protected options: BIOSCHECK, HDD and SHADOWC only change with LT + A. Pressing A alone shows a "Beware" warning, because a wrong value can stop the console from booting.
The file is written with all the settings at the top and a help section at the end, so even older NKPatcher builds read every key.

Dashboards

File browser for DASH and DASH_DUALBOOT: drives C, E, F and G, folders, and only .xbe files.
On-screen keyboard to type a path by hand.

IGR

Capture a combination by holding the buttons for 2 seconds. The combination is shown with button names, for example "LT+RT+START+BACK".

CCI LOADERS

Patches the Repackinator loader (Hermes attach) of every CCI game so it works under NKPatcher. It is the same patch as the PC tool parchear_loader_cci.bat. It recognises the old loader and both modern ones.
Where it looks: E:\Games, F:\Games, G:\Games, or any folder chosen with the browser.
The original is kept as default.xbe.cerbios, and Restore puts it back.
If an attach.bin (the modern loader, unpatched, not included) is next to NKPConfig, old loaders are upgraded to the modern one. The game's title ID, title, regions, save keys and icon are copied over, then the loader is patched.
A summary at the end, with counts and the folders that had problems.

On exit

Launch the dashboard, or do a full reboot so NKPatcher applies the changes.

Build and install

make_nkpconfig.bat builds the NKPConfig\ folder, ready to copy to the Xbox. It holds:
default.xbe (with its own icon and Title ID 4E4B0012);
the XBMC4Gamers artwork (cover, fanart, case, disc, screenshots and synopsis), unpacked from _resources.zip without needing Windows zip support.
License: GNU GPL v2. The font is from DejaVu and keeps its own license.
Credits: soilengreen and Claude (Anthropic), 2026.
