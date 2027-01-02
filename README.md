 NKPConfig 2.25 - on-console settings editor for NKPatcher 1.2

 Edits E:\NKP12\nkpatcher.ini on the console with the controller.
 No PC needed.


-----------------------------------------------------------------------------
 1. SETTINGS
-----------------------------------------------------------------------------
 * Every setting of nkpatcher.ini:
     LED, FAN, VIDEO, FLICKER, REPEATMODE, SHADOWC, HDD, UDMA, BIOSCHECK,
     DASH, DUALBOOT, LED_DUALBOOT, DASH_DUALBOOT,
     IGR_DASH, IGR_GAME, IGR_FULL
 * Checked with the same rules as NKPatcher, so it never writes a value
   NKPatcher would reject. FAN 20 % is shown as "default".
 * Names, not numbers (2.22): the list shows default / 480p auto / ...,
   on / off, level 1-5, F / F + G, UDMA 3 (44 MB/s, 80-wire cable
   only)..., and only the
   buttons for the IGR combinations. The ini keeps the usual numbers.
 * VIDEO (2.22), in this order on screen:
     default       NKPatcher doesn't touch the video          (VIDEO = 0)
     480p auto     forces 480p only if 480p is on in the      (VIDEO = 3)
                   dashboard (needs NKPatcher 1.2 U34; the
                   default, as NKPatcher 1.2 U35)
     480p forced   always forces 480p (component cable)       (VIDEO = 1)
     VGA           RGB + 480p                                 (VIDEO = 2)
   480p auto is for the games that ask for 480i even with 480p on in the
   dashboard (Antz Extreme Racing, SpongeBob, Broken Sword, Catwoman,
   Hitman 2, I-Ninja...). Without the component cable nothing is forced.
 * Each setting has two lines of help on screen.
 * Guarded settings (LT + A to change; A alone shows a red "Beware: ..."
   warning that explains the risk, cleared when you move to another
   setting):
     HDD                            always
     UDMA                           to UDMA 3 / 4 / 5 or auto: hold LT
                                    (LT + Left / Right, or LT + A). To
                                    default it changes freely.
     BIOSCHECK, SHADOWC, REPEATMODE only from on to off. From off to on
                                    they change like the other settings
                                    (Left / Right, or A), with no warning.
 * REPEATMODE (new in 2.20, needs NKPatcher 1.2 U25):
     on  = every video mode change is done twice (default). Fixes the
           scrambled picture of some games in 480p on a v1.6 Xbox
           (Serious Sam, Fable, Panzer Dragoon Orta...).
     off = once.
 * UDMA (new in 2.21, needs NKPatcher 1.2 U26): hard disk speed.
   As shown on screen, in this order:
     default (33 MB/s, stock 40-wire)        UDMA 2, the kernel's
     UDMA 3 (44 MB/s, 80-wire cable only)    if the disk has it
     UDMA 4 (66 MB/s, 80-wire cable only)    if the disk has it
     UDMA 5 (100 MB/s, 80-wire cable only)   if the disk has it
     auto (80-wire cable only)               (2.24) the fastest UDMA of
                                             the disk if it says it sees
                                             an 80-wire cable (needs
                                             NKPatcher 1.2 U36; ini:
                                             UDMA = AUTO)
   auto is only for an 80-wire cable (2.25): tested on a console with the
   original cable, the disk says it sees an 80-wire cable too, UDMA goes
   up and the Xbox stops with error 21. So auto is guarded like UDMA 3-5:
   without LT, "Beware: UDMA 3-5 and auto need an 80-wire cable. Hold LT."
   The ini help says the same.
   UDMA 3 or more needs an 80-wire cable: with the original 40-wire cable
   it can damage the data on the disk. Booting with the tray open
   NKPatcher always uses UDMA 2, so a bad value can be fixed with
   NKPConfig.


-----------------------------------------------------------------------------
 2. DASHBOARDS AND IGR
-----------------------------------------------------------------------------
 * File browser for DASH and DASH_DUALBOOT: drives C, E, F, G, folders and
   only .xbe files. It starts in the folder of the current dashboard.
 * On-screen keyboard to type a path. Only paths that are valid for
   NKPatcher are accepted (127 characters at most).
 * IGR capture: hold the button combination for 2 seconds.
   X turns the IGR off or gives back the previous value.


-----------------------------------------------------------------------------
 3. CCI LOADERS
-----------------------------------------------------------------------------
 * Patches the Repackinator (Hermes) loader of every CCI game so it
   accepts .cci images under NKPatcher (the same patch as the PC .bat).
 * Searches E:\Games, F:\Games, G:\Games or a folder you choose. Shows how
   many it found and asks before changing anything.
 * The original is kept as default.xbe.cerbios. Restore gives it back.
 * Modern loader: if attach.bin (the modern Repackinator loader, unpatched,
   renamed; not included) is next to NKPConfig, every OLD loader is
   replaced by the modern one. The certificate (Title ID, title, regions,
   keys) and the icon of the game are kept, the SHA1 of the sections is
   computed again, and then it is patched.
 * A summary at the end lists the folders that had problems.
 * The Warriors (2.23): it also gets VIDEO FIX by itself (see 4). Its
   patched loader is written as unfixed_game.xbe and VideoFix as
   default.xbe; a folder patched before gets it too. Restore also deletes
   unfixed_game.xbe. Without videofix.bin it is patched as before (the
   summary says so).


-----------------------------------------------------------------------------
 4. VIDEO FIX (new in 2.23)
-----------------------------------------------------------------------------
 * Some games (The Warriors) hang when they are launched from a dashboard
   that was in 720p (UnleashX, XBMC...) and are fine from EvoX, which
   leaves its last picture saved for the next XBE. VideoFix (a separate
   small XBE, see its own summary) does the same in front of the game.
 * videofix.bin (built by make_videofix.bat) goes next to NKPConfig, like
   attach.bin.
 * The VIDEO FIX line (the last one): A, then choose the folder of a game.
     - Not installed: the title and Title ID of the game are shown; A
       installs it: default.xbe becomes unfixed_game.xbe, and VideoFix,
       with the Title ID, the title and the icon of the game, is the new
       default.xbe (the icon can be of any size; the SHA1 of the sections
       is computed again).
     - Installed: A removes it (unfixed_game.xbe back to default.xbe).
 * Works for CCI games (the loader) and for games in folders.


-----------------------------------------------------------------------------
 5. SAVE AND EXIT
-----------------------------------------------------------------------------
 * Start saves the whole file: the settings first and the English help at
   the end (about 2.9 KB). It warns if the file would be bigger than the
   8 KB that NKPatcher reads. No .bak copy is made.
 * Back exits. If there are unsaved changes it asks first.
 * Exit (2.20): always a full reboot, so NKPatcher runs again with the new
   settings. The old "launch the dash" choice is gone.


-----------------------------------------------------------------------------
 6. BUILD AND INSTALL
-----------------------------------------------------------------------------
 * Built with the Xbox XDK. make_nkpconfig.bat leaves everything in a
   NKPConfig\ folder: default.xbe and the resources (unpacked from
   _resources.zip).
 * Copy that folder to the Xbox, for example to E:\Apps\. Put attach.bin
   and videofix.bin in it by hand (not included).
 * Artwork: default.jpg (icon for dashboards) and default.tbn, fanart.jpg,
   icon.png and _resources\ for XBMC4Gamers.
 * The picture is a full-screen linear texture, so it looks right in 480i,
   480p, 720p and 1080i.
 * License: GPL v2 (COPYING). The font has its own license
   (LICENSE-font.txt).


-----------------------------------------------------------------------------
 7. CONTROLS
-----------------------------------------------------------------------------
   Up / Down       choose a setting (also the left stick)
   Left / Right    change the value (not HDD, nor BIOSCHECK, SHADOWC,
                   REPEATMODE when they are on; UDMA to 3 / 4 / 5 or auto
                   needs LT held)
   LT + A          HDD, and BIOSCHECK, SHADOWC, REPEATMODE from on to off:
                   change (beware)
                   UDMA: one step up (to 3 / 4 / 5 / auto: beware)
   LT / RT         FAN in steps of 10 %
   A               BIOSCHECK, SHADOWC, REPEATMODE off: set to on
                   DASH / DASH_DUALBOOT: file browser
                   IGR_*: capture a combination
                   CCI LOADERS: patch / restore
                   VIDEO FIX: choose a game folder, install / remove
   Y               DASH / DASH_DUALBOOT: on-screen keyboard
   X               IGR_*: off / previous value
   Start           save
   Back            exit (full reboot)

-----------------------------------------------------------------------------
 8. CREDITS
-----------------------------------------------------------------------------
   soilengreen and Claude (Anthropic)   NKPConfig (2026-2027)

=============================================================================
