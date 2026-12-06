bawertL Zelda OoTR Cheat Menu V0.2.1 — Public Beta / standalone candidate
=======================================================================
PS5 / Longshot Oberon 3.0.0 + matching bugfix / PPSA93339

ENGLISH
-------
This is a source patch, NOT a prebuilt executable. It contains no game
ROM, NUP, image.bin, eboot.bin or generated game code. You need your own
compatible, successfully built Windows Oberon installation, including its
local build cache and Windows tools. Supported game build: 1.1.1, build ID
E0F3CCFAF50065AE4EA01EB5AEB13B1A45DA3348. Other builds are not verified.

1. Close the game on PS5. Back up your game saves and working PS5 eboot.bin.
2. Extract this ZIP into a separate folder. Open BGH_Cheats_Install.cmd.
3. Enter the original, CLEAN Oberon folder, or press Enter for
   C:\GAMES\longshot. Confirm J. No prior cheat installation is needed.
4. The upstream builder runs locally (3 jobs by default). At the end of
   its output, press a key if prompted. Wait for BUILD-PRUEFUNG OK from
   our installer. If the launcher was closed after installation, run
   BGH_Cheats_Verify.cmd with the same folder to check the result.
5. Only after verification succeeds: transfer dist\PPSA93339\eboot.bin
   to /data/homebrew/PPSA93339/ using FTP, replacing ONLY eboot.bin after
   backing up the working original. Never copy a failed build.
6. Launch your game, load a save, then press L3 + R3. Up/down selects,
   left/right changes values, Cross toggles, Circle or L3 + R3 closes.
   The game is NOT paused while the menu is open. Cheats start disabled.
   Old shortcuts remain: R3 + up (rupees), R3 + down (jump).

Features: Infinite Rupees; Super Jump (1x–5x displacement multiplier,
not a guaranteed exact jump height); Infinite Health; Infinite Magic;
No Fall Damage. In-game labels are German in this version.

Restore: Close any build process, then run BGH_Cheats_Restore.cmd.
It restores the backed-up local sources, affected generated files and
original eboot.bin/image.bin. The verified backup is retained under a
_restored name. Other Oberon build outputs/cache are not a full snapshot.
On PS5, restore the separately saved original eboot.bin manually.
If the backup directory ends in .creating, the installer stopped before
changing original inputs. Do not delete it until you have checked it.
Do not run this standalone installer on an older BGH-modified folder;
restore those versions using their own installers or use a clean folder.

DEUTSCH
-------
Voraussetzung ist eine bereits erfolgreich gebaute, unveraenderte
Longshot-Oberon-3.0.0-Installation mit passendem Bugfix unter Windows.
Eigene Spieldateien und Build-Cache muessen lokal vorhanden sein.
Keine vorherige Cheat-Version erforderlich.
ZIP entpacken, BGH_Cheats_Install.cmd starten, Ordner angeben (Standard:
C:\GAMES\longshot), J bestaetigen und Build durchlaufen lassen.
Bei BUILD-PRUEFUNG OK nur die neue eboot.bin auf die PS5 uebertragen.
Original-eboot und Spielstaende vorher separat sichern. Bei STOP nichts
uebertragen. BGH_Cheats_Verify.cmd: statische Pruefung erneut ausfuehren.
BGH_Cheats_Restore.cmd: lokal gesicherte Originaldateien wiederherstellen.

TEST STATUS / TESTSTAND
-----------------------
Confirmed on standard PS5 firmware 13.60 with earlier development builds:
menu, jump multiplier selection, health refill, no fall damage; rupee
refill confirmed in v0.1.0. Magic effect not verified (no magic meter).
V0.2.1 standalone: installer transformations, backup, verification and
restore tested using actual host/lifter sources and synthetic generated
files/menu fixture/binaries. Full Windows compilation and PS5 runtime
of this standalone package are NOT yet confirmed. Public prerelease only.
Flight, movement speed and infinite ammo were removed due to instability.

Credits: bawertL (project and PS5 testing); Longshot Oberon upstream
https://github.com/rimidalv333/longshot-oberon
Wayfarer (cheat implementation reference, GPL-3.0)
https://github.com/MelianLuthien/Wayfarer
See LICENSE.txt (GNU GPL v3). Unofficial fan-made project.
