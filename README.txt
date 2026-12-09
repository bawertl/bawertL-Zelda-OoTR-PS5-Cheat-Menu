bawertL Zelda OoTR Cheat Menu V0.3.0 | PS5
Freedom & Adventure Update - PUBLIC BETA

REQUIREMENTS
- Windows, Longshot Oberon 3.0.0 + matching bugfix, existing successful build.
- No previous BGH cheat release is required. Install directly on a compatible,
  unmodified and successfully built Longshot Oberon project, or update an
  exact supported V0.2.1, V0.2.2, V0.2.3, V0.2.4, V0.2.5, V0.2.6, V0.2.7-dev1, V0.2.7-dev2 V0.2.7-dev3 or V0.2.7-dev4 installation. Keep the
  automatically created backup folder (required for direct dev2/dev3/dev4 migration).
  Unsupported or incomplete modifications are refused.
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
   BUILD-PRUEFUNG OK: V0.3.0, native shop + Epona + DE/EN.
   transfer dist\PPSA93339\eboot.bin from your selected Longshot folder via FTP to
   /data/homebrew/PPSA93339/eboot.bin. Do not copy other game files.
6. Restart the PS5, enable the homebrew environment and start the game.
7. L3+R3 opens the cheat menu. D-pad navigates all four directions.
   X opens the Player or Equipment & Combat category. X toggles actions or
   enters jump/damage/speed value editing; left/right adjusts, X confirms.
   Circle returns from a category or closes the home page. Teleportation has
   its own 31 destinations. Six song cards and a separate Epona horse icon are on the home page.

LANGUAGE / SPRACHE
English is the default. D-pad Up from the top home row reaches the header
selector; Left/Right selects DE or EN, X confirms, Down returns to cheats.
Menu labels, status text and 31 travel destinations have translations. The preference
is stored in /data/homebrew/PPSA93339/bgh_language.txt, independent of game
saves and Longshot options. A failed write is shown while the selector is
focused; the change remains active for the current session.

FEATURES (existing functions preserved; dev4 changes below)
Infinite Rupees; Super Jump; Infinite Health; Infinite Magic; No Fall Damage;
Infinite Diving; Increased Dive Depth (20); Infinite Bombs; Infinite Arrows;
Maximum Wallet; Teleportation; One Hit Kill; Damage Multiplier (1-10x);
Switch Age (Alter wechseln); Infinite Slingshot Ammo (Deku Seeds);
100 Gold Skulltula Tokens; Time Control.
The experimental maximum-health-capacity action is removed from the active
menu and runtime. Infinite Health is retained. Historical templates in src/
are used to verify and migrate earlier versions; do not run them directly.

AGE SWITCH
Back up your game save separately before testing. In normal gameplay, open
the menu, select Alter wechseln on the home page and press X. The menu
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
The home page has Player, Equipment & Combat, Time Control, Switch Age, Easy Mode and Teleportation, followed by six song cards and the separate horse icon.
Easy Mode enables Infinite Rupees, Infinite Magic, No Fall Damage, Infinite
Diving, Increased Dive Depth, Infinite Bombs, Infinite Arrows and Infinite
Slingshot Ammo; it queues Maximum Wallet and a fill to 100 Gold Skulltula
Tokens, and sets Damage Multiplier to 2x. Close the menu to execute the inventory actions in gameplay.
Press X again while Easy Mode is on to disable the eight switches and reset
Damage Multiplier to 1x; permanent inventory changes already applied are not
undone. Other cheats are unaffected. If a preset setting is manually changed,
Easy Mode shows OFF and the next press reapplies the preset. The ON indicator
refers to the switches and 2x multiplier, not confirmation of wallet or tokens.
Individual actions remain available. Slingshot refill uses Item_DekuSeed for
child Link; it does not unlock the slingshot. The token action requests the
missing amount up to 100; it does not set individual collection or quest flags.
If the count is not confirmed, inspect your inventory before retrying.
Back up your save before trying these actions.

TIME CONTROL (CONFIRMED ON DEV1)
Select Time Control on the home page, choose 06:00, 12:00, 18:00 or 00:00
and press X. The menu closes and dispatches a native world-time request on
the validated player thread. A sent request is not confirmation of a time
change. Use only in normal gameplay, preferably Hyrule Field, on a backup save.
FREEDOM & ADVENTURE FEATURES
- Super Speed: Player > Super Speed, X then left/right: 1x, 1.5x, 2x, 2.5x,
  3x. Uses the existing four upstream character-controller speed hooks.
  The installer refuses before any writes if these hooks are absent.
- Noclip & Fly Mode: Player > Noclip & Fly Mode, toggle with X and close menu.
  Left stick moves camera-relative; R2 rises, L2 descends (default mapping).
  Dev2 PS5 test: flight and some wall crossing worked; vertical position
  sometimes snapped back. This combined mode remains available.
  Start on a backup save in Hyrule Field, stay near ground, turn it off
  before story events or travel. No permanent collision flags are edited.
- Separate horizontal Noclip removed from active menu and runtime at user request.
- Six fixed utility songs: press X on a home-page icon. Epona is now the
  unboxed horse glyph at lower right (D-pad Down from bottom-right card).
  Menu closes, sends D-pad Left, waits for live button-note context and
  500 ms of readiness, then sends each note with its own press/release. Normal ocarina mapping only, no quest flags
  or learned-song unlocks. Manual input, timeout, lesson context or lost
  readiness cancels. "Song input sent" does not confirm the game effect.
  Try a learned song during normal gameplay without holding other buttons.
  The six icons are monochrome masks derived from the developer's supplied
  photo IMG_1193.jpeg, not extracted original game textures.
- Scarecrow's Song replaces Epona's old card. It is an eight-note melody
  individually learned by the player. To configure, create a plain ASCII
  bgh_scarecrow.txt in /data/homebrew/PPSA93339/ with exactly your learned
  eight notes, using L=L1, R=R1, A=Circle, Y=Square, X=Triangle (default
  controls). Spaces and newlines are optional. If missing or invalid the
  action reports this without opening the Ocarina. The monochrome scarecrow
  graphic is a project-drawn placeholder, not a verified Nintendo icon.
  No game save data or story unlock is changed.
- Maximum Hearts: NOT included. Old persistent MaxLife/Life write failed on
  hardware and was not reintroduced. No permanent 20-heart action in V0.3.0.


FREE SHOP
- Home footer: Shop icon and label left; instructions and status centered;
  existing Epona glyph with Epona label right. Down from the lower left or
  middle song card opens access to Shop; X opens its own page.
- 19 items: three shields, two tunics, two boots, seven consumables and
  five weapons. Small original vector illustrations, bilingual names.
- Up/down selects, left/right adjusts consumables from 1 to 10 (default 5),
  X requests free grant, Circle goes back. X closes the overlay so the
  existing validated player update can execute the native pouch call.
- Unique gear already owned is not granted again. One request at a time;
  compare pouch count and observe delayed updates for up to 2 seconds.
  No automatic retries or raw inventory/save writes. Capacity and game
  restrictions may prevent grants. A partial or unconfirmed grant is
  explicitly reported. Check inventory, usability and save persistence.
- Bottle contents, empty bottles, potions and fairies excluded: bottle slot
  storage is different from the generic pouch API. Quest items excluded.
- Dev4 hardware test: developer reports the shop works, including normal Deku
  Nuts. Not every article individually documented. Business Scrub Seeds
  (merchant-summoning seeds) are separate and NOT included: internal actor
  name is not verified.

TEST STATUS
V0.2.4 was installed and the developer reported successful age switching on PS5.
V0.2.5 passed local source installation, rollback, navigation, inventory stub
and drawing tests. The developer reports successful installation and use
on PS5. A real first installation on an unmodified Oberon build remains
unverified. Combat modifiers may also affect other damage to nonplayer actors.
V0.2.6 passed host-side installer/rollback, bilingual drawing, navigation and
preference storage tests. The developer confirmed V0.2.6 and both languages
on PS5. Persistence across a game/console restart is not yet confirmed.
Dev1 hardware test on 2026-12-09: English/German switch worked; Maximum
Wallet still displayed Freischalten in English. Easy Mode enabled 2x and
returned to 1x when switched off. Time Control worked instantly, no loading
screen. The cause of the language mismatch was then identified in upstream
vk_ui.h: text_mid/text_mid_centre call i18n::tr again. Dev2 uses raw AddText
and direct measurements for every BGH label, independent of upstream language.
Dev2 PS5 test: new menu, Easy Mode on/off, 1-3x speed and English Wallet
Unlock confirmed. Combined flight/noclip worked with vertical snapback.
Ocarina opened automatically; first note was apparently lost.
Dev3 passed 13 synthetic installer/rollback scenarios and C/C++ stub tests
for navigation, bilingual layout, fixed/custom input sequences, readiness
delay, both movement input modes, and a mock host C syntax check.
Dev3 PS5 test: learned fixed melodies and Epona now work correctly; both languages work. Separate Noclip was rejected; combined flight retained. Scarecrow reports missing/invalid config.
Dev4 PS5 test: shop reported working, including normal Deku Nuts; shields,
tunics, boots and swords explicitly confirmed by group. V0.3.0 retains dev4
gameplay logic and changes version/installer/docs. 15 local synthetic install
and rollback scenarios, including direct dev4 migration, passed. Menu,
navigation, song and simulated shop tests passed. Final release build itself
requires a PS5 smoke test. Fresh Windows standalone installation on actual
hardware remains unverified.

No game files, generated game code, binaries, ROMs or save files included.
GPL-3.0: see LICENSE. Upstream: Longshot Oberon.
