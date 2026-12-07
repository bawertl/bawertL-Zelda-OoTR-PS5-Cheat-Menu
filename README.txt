bawertL Zelda OoTR Cheat Menu V0.2.6 | PS5
16 functions + Easy Mode + DE/EN - Public Beta

REQUIREMENTS
- Windows, Longshot Oberon 3.0.0 + matching bugfix, existing successful build.
- No previous BGH cheat release is required. Install directly on a compatible,
  unmodified and successfully built Longshot Oberon project, or update an
  exact supported V0.2.1, V0.2.2, V0.2.3, V0.2.4 or V0.2.5 installation. Existing release
  backups remain supported. Unsupported or incomplete modifications are refused.
- OoT game version 1.1.1, supported build ID
  E0F3CCFAF50065AE4EA01EB5AEB13B1A45DA3348, title PPSA93339.
- Own game file and the matching local Windows compiler tools/build cache.

INSTALLATION
1. Close the game. Back up the working console eboot.bin and your save.
2. Extract this ZIP. Keep src/ together with the three CMD files.
3. Double-click INSTALL.cmd. The prompt shows C:\GAMES\longshot as a fixed
   default, not an automatically detected folder. Press Enter if it is correct.
   Otherwise enter the full path to your own Longshot folder, for example
   D:\Games\longshot, and press Enter. You can copy the folder path from
   the Windows Explorer address bar. Press J (yes) at Proceed? [J/N].
4. The script checks sources, saves the previous local executable and modified
   files, and uses the existing Longshot title builder. It does NOT run the
   game-code generator. First installation applies the necessary basic, dive
   and combat hooks in one transaction. Existing complete V0.2.3 combat code
   is left unchanged. No older cheat installers or intermediate builds are run.
   If the cache preflight reports unexpected stale files, stop and inspect
   the output; do not delete the cache or run build.cmd to bypass the check.
5. Only after the FINAL message:
   BUILD-PRUEFUNG OK: V0.2.6, 16 functions + Easy Mode + DE/EN. Test present.
   transfer dist\PPSA93339\eboot.bin from your selected Longshot folder via FTP to
   /data/homebrew/PPSA93339/eboot.bin. Do not copy other game files.
6. Restart the PS5, enable the homebrew environment and start the game.
7. L3+R3 opens the cheat menu. D-pad navigates all four directions.
   X toggles actions; X opens jump/damage value editing; left/right adjusts;
   X confirms. Circle closes the menu. Teleportation has its own 31 destinations.

LANGUAGE / SPRACHE
English is the default. D-pad Up from the first cheat row reaches the header
selector; Left/Right selects DE or EN, X confirms, Down returns to cheats.
Menu labels, status text and 31 travel destinations have translations. The preference
is stored in /data/homebrew/PPSA93339/bgh_language.txt, independent of game
saves and Longshot options. A failed write is shown while the selector is
focused; the change remains active for the current session.

FEATURES (16 + Easy Mode)
Infinite Rupees; Super Jump; Infinite Health; Infinite Magic; No Fall Damage;
Infinite Diving; Increased Dive Depth (20); Infinite Bombs; Infinite Arrows;
Maximum Wallet; Teleportation; One Hit Kill; Damage Multiplier (1-10x);
Switch Age (Alter wechseln); Infinite Slingshot Ammo (Deku Seeds);
100 Gold Skulltula Tokens.
The experimental maximum-health-capacity action is removed from the active
menu and runtime. Infinite Health is retained. Historical templates in src/
are used to verify and migrate earlier versions; do not run them directly.

AGE SWITCH
Back up your game save separately before testing. In normal gameplay, open
the menu, select Alter wechseln in the bottom action bar and press X. The menu
closes; the game attempts to reload the current map in the other age, or
Market if there is no corresponding destination. The action changes the live
Sequence_IsChildhood flag and requests the native map transition. If the
request is refused, it attempts to restore the previous flag. A successful
request is not confirmation of arrival, inventory or save persistence.
Do not use during story events, loading or dungeon progression. Test in
Hyrule Field after the normal age-change story unlock. Do not overwrite your
working save until both ages and normal gameplay have been verified.

VERIFY.cmd: Repeat the static local verification; no compilation.
RESTORE.cmd: Restore the previously backed up local files and eboot.bin;
             restore your separately saved console eboot.bin manually.
             It preserves older BGH backups and does not roll back save data.
If a build stops, keep the backup and report the full final error. Running
INSTALL.cmd again resumes a fully applied source update. If sources differ,
use RESTORE.cmd before retrying. Do not transfer a failed or partial build.

EASY MODE / INVENTORY
The three separate bottom buttons are Easy Mode, Alter wechseln and Teleportation.
Easy Mode enables Infinite Rupees, Infinite Magic, No Fall Damage, Infinite
Diving, Increased Dive Depth, Infinite Bombs, Infinite Arrows and Infinite
Slingshot Ammo; it queues Maximum Wallet and a fill to 100 Gold Skulltula
Tokens. Close the menu to execute the inventory actions in gameplay.
Press X again while Easy Mode is on to disable the eight switches; permanent
inventory changes already applied are not undone. Other cheats are unaffected.
The ON indicator refers to the switches, not confirmation of wallet or tokens.
Individual actions remain available. Slingshot refill uses Item_DekuSeed for
child Link; it does not unlock the slingshot. The token action requests the
missing amount up to 100; it does not set individual collection or quest flags.
If the count is not confirmed, inspect your inventory before retrying.
Back up your save before trying these actions.

TEST STATUS
V0.2.4 was installed and the developer reported successful age switching on PS5.
V0.2.5 passed local source installation, rollback, navigation, inventory stub
and drawing tests. The developer reports successful installation and use
on PS5. A real first installation on an unmodified Oberon build remains
unverified. Combat modifiers may also affect other damage to nonplayer actors.
V0.2.6 passed host-side installer/rollback, bilingual drawing, navigation and
preference storage tests. The developer confirmed V0.2.6 and both languages
on PS5. Persistence across a game/console restart is not yet confirmed.
Known cosmetic observation: the English PS5 photo shows Freischalten on
Maximum Wallet; supplied source and host drawing test show Unlock.
The V0.2.5 game-thread runtime is unchanged. The installer keeps its
original Test present success message.
No build-time guarantee.

No game files, generated game code, binaries, ROMs or save files included.
GPL-3.0: see LICENSE. Upstream: Longshot Oberon.
