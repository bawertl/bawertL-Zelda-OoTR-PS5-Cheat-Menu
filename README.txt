bawertL Zelda OoTR Cheat Menu V0.2.2 - Apple Design & Diving Update
Public Beta - source-only package.

Seven independent options, default OFF: Infinite Rupees, Super Jump 1x-5x,
Infinite Health, Infinite Magic, No Fall Damage, Infinite Diving, Increased Dive Depth (20).
Diving duration and depth were reported working by the developer on a standard PS5
(firmware 13.60) with the V0.2.2 development build. The developer subsequently confirmed that the
final label-only build starts and displays all seven options correctly on PS5.
The full clean standalone install path has not yet been tested end to end.
Depth is capped at 20 if the original positive limit was lower; not unlimited depth.
Enable before diving; disable before the next dive to restore the normal limit.
No separate oxygen/drowning damage cheat. Infinite Magic is not yet verified in-game.
Apple-style native menu: animated switches and focus, active count, translucent panel.
Optional reduced motion: BGH_REDUCED_MOTION=1 in longshot_env.txt.

INSTALLATION (Windows; compatible Oberon 3.0.0 + matching bugfix, existing successful build)
Clean build: BGH_Cheats_Install.cmd (no earlier cheat version required).
Matching V0.2.1: BGH_Design_Install.cmd.
Exact V0.2.2 development build installed via BGH_Design_Install.cmd: BGH_Release_Install.cmd.
Other modified builds: restore them using their own installer first, or use a clean build.
At the folder prompt press Enter to accept C:\GAMES\longshot, THEN J to confirm.
The original local files are backed up; do not delete backups. If the builder pauses,
press a key. Wait for BUILD-PRUEFUNG OK (and RELEASE-LABEL VERIFICATION OK for label upgrade).
If needed run the corresponding Verify CMD. Never transfer a failed/unverified executable.
Close the game, back up PS5 saves and working eboot.bin separately. Transfer only
 dist/PPSA93339/eboot.bin to /data/homebrew/PPSA93339/eboot.bin.
If the console refuses to launch after replacement, restart it completely and enable
its homebrew environment again; do not delete the game folder or saves.
Open/close with L3+R3. D-pad selects/adjusts, X toggles, Circle closes.
Rollback: use the Restore CMD corresponding to the installer, then restore the
separately saved PS5 executable. Release-label restore restores the tested build;
the earlier V0.2.1 backup remains available. Not a complete build-cache backup.

DE: V0.2.2 kombiniert Apple-Design und zwei Tauchfunktionen. Fuer den exakt
passenden Testbuild BGH_Release_Install.cmd verwenden; fuer V0.2.1 den Design-
Installer, fuer eine saubere Oberon-Installation den Cheats-Installer.
Die finale Beschriftung wurde auf der PS5 bestaetigt. Der eigenstaendige
Installer auf einer sauberen Windows-Installation ist nicht vollstaendig praktisch getestet.

Compatibility: game 1.1.1, build ID E0F3CCFAF50065AE4EA01EB5AEB13B1A45DA3348,
Title PPSA93339. Other builds/consoles are not verified.
Design principles: https://github.com/bawertl/Apple-Design-Skill (MIT).
Credits: Longshot Oberon upstream; Wayfarer (GPL-3.0) prior cheat reference.
GPL-3.0, LICENSE.txt. No game binaries, generated game code or ROMs distributed.
