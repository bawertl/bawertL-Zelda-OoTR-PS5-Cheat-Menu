bawertL Zelda OoTR Cheat Menu V0.2.3 | PS5
13 functions - incremental release build

REQUIREMENTS
- Windows, Longshot Oberon 3.0.0 + matching bugfix, existing successful build.
- Supported existing BGH V0.2.2 or V0.2.3 installation (Test 1, Test 2,
  complete 14-function version or Heartfix). Missing Heartfix backup manifest
  is supported when exact reconstructed sources and executable markers match.
  This is an update, not a clean standalone installer for a previously
  unmodified Oberon installation. Install the supported V0.2.2 first.
- OoT game version 1.1.1, supported build ID
  E0F3CCFAF50065AE4EA01EB5AEB13B1A45DA3348, title PPSA93339.
- Own game file and the matching local Windows compiler tools/build cache.

INSTALLATION
1. Close the game. Back up the working console eboot.bin and your save.
2. Extract this ZIP. Keep src/ together with the three CMD files.
3. Run INSTALL.cmd, accept C:\GAMES\longshot or enter your actual path, then J.
4. The script checks sources, saves the previous local executable and modified
   files, and uses the existing Longshot title builder. It does NOT run the
   game-code generator. Existing complete V0.2.3 combat code is left unchanged.
   If the cache preflight reports unexpected stale files, stop and inspect
   the output; do not delete the cache or run build.cmd to bypass the check.
5. Only after the FINAL message:
   BUILD-PRUEFUNG OK: V0.2.3, 13 functions. Release present.
   transfer C:\GAMES\longshot\dist\PPSA93339\eboot.bin via FTP to
   /data/homebrew/PPSA93339/eboot.bin. Do not copy other game files.
6. Restart the PS5, enable the homebrew environment and start the game.
7. L3+R3 opens the cheat menu. D-pad navigates all four directions.
   X toggles actions; X opens jump/damage value editing; left/right adjusts;
   X confirms. Circle closes the menu. Teleportation has its own 31 destinations.

FEATURES (13)
Infinite Rupees; Super Jump; Infinite Health; Infinite Magic; No Fall Damage;
Infinite Diving; Increased Dive Depth (20); Infinite Bombs; Infinite Arrows;
Maximum Wallet; Teleportation; One Hit Kill; Damage Multiplier (1-10x).
The experimental maximum-health-capacity action is removed from the active
menu and runtime. Infinite Health is retained. Historical templates in src/
are used to verify and migrate earlier versions; do not run them directly.

VERIFY.cmd: Repeat the static local verification; no compilation.
RESTORE.cmd: Restore the previously backed up local files and eboot.bin;
             restore your separately saved console eboot.bin manually.
             It preserves older BGH backups and does not roll back save data.
If a build stops, keep the backup and report the full final error. Running
INSTALL.cmd again resumes a fully applied source update. If sources differ,
use RESTORE.cmd before retrying. Do not transfer a failed or partial build.

TEST STATUS
Developer's PS5 test of the preceding complete V0.2.3 confirmed rupees,
super jump, bombs, wallet, teleport to marketplace, One Hit Kill and damage
multiplier x2 (including return to x1). Arrows were not tested (no bow yet);
the five older functions were not retested during that session. Combat is
receiver-filtered; not every attacker or damage path is identified. Other
nonplayer damage may be affected. The final menu, migration and restoration
were checked with host stubs/captured fixtures and simulated executables.
On 2026-12-07 the developer reported a successful Windows build and
installation of the final 13-function installerfix and confirmed the heart
action was absent from the PS5 menu. This does not confirm each individual
cheat again or migration from every older version on real hardware.
No time guarantee.

No game files, generated game code, binaries, ROMs or save files included.
GPL-3.0: see LICENSE. Upstream: Longshot Oberon.
