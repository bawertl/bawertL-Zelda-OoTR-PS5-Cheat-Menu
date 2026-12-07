<p align="center">
  <img src="logo.png" width="100%" alt="bawertL Zelda OoTR Cheat Menu">
</p>

# bawertL Zelda OoTR Cheat Menu

Native PS5 in-game cheat menu for Zelda Ocarina of Time Remake running on Longshot Oberon.

<p align="center">
  <img src="https://img.shields.io/badge/Platform-PS5-003791?style=for-the-badge" alt="PS5">
  <img src="https://img.shields.io/badge/Version-V0.2.6-green?style=for-the-badge" alt="V0.2.6">
  <img src="https://img.shields.io/badge/License-GPL--3.0-blue?style=for-the-badge" alt="GPL-3.0">
  <img src="https://img.shields.io/badge/Status-Public_Beta-orange?style=for-the-badge" alt="Public Beta">
</p>

<p align="center">
  <a href="../../releases/latest"><strong>⬇ Download Latest Release</strong></a>
</p>

<p align="center">
  <a href="https://ko-fi.com/bawertl"><strong>☕ Buy me a Coffee</strong></a>
</p>

## ⚔️ Features

V0.2.6 includes 16 cheat functions, Easy Mode and a bilingual interface:

| Cheat | Options |
|---|---|
| Infinite Health | ON / OFF |
| Infinite Rupees | ON / OFF |
| Super Jump | 1–5× |
| Infinite Magic | ON / OFF |
| No Fall Damage | ON / OFF |
| Infinite Diving | ON / OFF |
| Increased Dive Depth | 20 |
| Infinite Bombs | ON / OFF |
| Infinite Arrows | ON / OFF |
| Infinite Slingshot Ammo | ON / OFF (Deku Seeds) |
| 100 Gold Skulltula Tokens | Fill to 100 |
| Maximum Wallet | Activate |
| One Hit Kill | ON / OFF |
| Damage Multiplier | 1–10× |
| Teleportation | 31 destinations |
| Switch Age | Child ↔ Adult |

## ✨ What's New in V0.2.6

- German / English language selector with both flags always visible in the main menu
- English by default; language changes immediately and is saved separately
- 16 cheat functions in a reorganized two-column menu; Infinite Health first
- Separate bottom action bar: Easy Mode, Switch Age and Teleportation
- Easy Mode activates eight switches and queues two inventory actions
- Infinite Slingshot Ammo and 100 Gold Skulltula Tokens
- Switch Age: retained one-shot action with map reload
- Four-direction DualSense navigation
- One Hit Kill and adjustable Damage Multiplier
- Dedicated teleportation menu with 31 destinations
- Improved ammunition refill logic and Maximum Wallet
- FastBuild incremental compilation
- One installer for a first installation or supported update
- Automatic backup, verification and restoration

## 🎮 Controls

| Button | Action |
|---|---|
| L3 + R3 | Open / close cheat menu |
| D-pad | Navigate in all four directions |
| X | Toggle / activate / enter value editing |
| Left / Right | Change value while editing |
| X | Confirm value |
| Circle | Close menu |

## 📸 In-Game Preview

**English — V0.2.6 (Easy Mode enabled)**

![English V0.2.6 menu on PS5](cheat-menu-v026-en.jpg)

**Deutsch — V0.2.6**

![German V0.2.6 menu on PS5](cheat-menu-v026-de.jpg)

Actual photos of the developer's running PS5 menu, perspective-corrected, sharpened and compressed for readability. No menu labels or content have been altered.

The visual style is based on my own [Apple Design Skill](https://github.com/bawertl/Apple-Design-Skill).

## ⚡ Standalone Installer & FastBuild

**No previous BGH cheat release is required.** The standalone installer revision supports a direct first installation on a compatible, successfully built, unmodified Longshot Oberon project, or an update from exact supported BGH V0.2.1, V0.2.2, V0.2.3, V0.2.4 or V0.2.5 sources. It installs the final cheat sources in one transaction and uses the existing local build cache. It does not run older installers or intermediate compilations. The V0.2.5 game-thread runtime, all 16 cheat functions, Easy Mode and FastBuild are retained unchanged.

The original Longshot Oberon build, compatible Windows tools and your own game files are still required. A first installation can take longer than an update. The cache guard refuses unexpected stale source files rather than silently starting an unrelated large rebuild.

## 🖥️ Compatibility

- PlayStation 5; development firmware 13.60
- Longshot Oberon 3.0.0 + matching bugfix
- Game version 1.1.1, supported build ID `E0F3CCFAF50065AE4EA01EB5AEB13B1A45DA3348`
- Title ID: `PPSA93339`
- Windows installation with a successful local Oberon build

## 📦 Installation

1. Download the latest standalone release ZIP and extract it. Keep `src/` next to the CMD files.
2. Back up your working console executable and save data.
3. Double-click `INSTALL.cmd`. The installer displays `Existing Oberon folder [C:\GAMES\longshot] - press ENTER:`.
   - If your Longshot folder is `C:\GAMES\longshot`, press Enter.
   - Otherwise, type or paste the full path to your own Longshot folder (for example `D:\Games\longshot`) and press Enter. You can copy it from the Windows Explorer address bar. The displayed default is not an automatically detected path.
4. Press J (yes) at `Proceed? [J/N]`. The installer detects a supported first installation or update.
5. Wait for the final message `BUILD-PRUEFUNG OK: V0.2.6, 16 functions + Easy Mode + DE/EN. Test present.` Do not transfer a failed or partial build.
6. Close the game and transfer only `dist/PPSA93339/eboot.bin` from your selected Longshot folder to `/data/homebrew/PPSA93339/eboot.bin` via FTP.
7. Restart the PS5, enable the homebrew environment and launch the game. Press L3 + R3 to open the cheat menu.

Included tools: `INSTALL.cmd` (install/update), `VERIFY.cmd` (verify local build) and `RESTORE.cmd` (restore previous local files). See [README.txt](README.txt) for detailed installation notes.

The developer confirmed V0.2.6 runs on PS5 and switches between German and English, as shown above. Local installer, rollback, bilingual menu and language file tests passed. Language persistence across a console/game restart and real first installation on unmodified Oberon remain unverified. Known cosmetic observation: the English PS5 photo shows the Maximum Wallet button as “Freischalten”, although the supplied source and host rendering test use “Unlock”. No functional change was made for this release. Combat modifiers may also affect other damage to nonplayer actors. The installer retains its original “Test present” success message.

## Language / Sprache

English is the default. In the main cheat menu, press D-pad Up from the top row to reach the language selector beside the active cheat counter. Both DE and EN are visible; use Left/Right to move focus and X to confirm the language. Press Down to return to the cheats. The menu includes translations for labels, status text, controls and all 31 travel destinations. The selection is stored in `/data/homebrew/PPSA93339/bgh_language.txt` on PS5, separately from saves and Longshot options. A write failure is shown in the menu; the language still changes for the current session. No restart is required to switch languages.

## Easy Mode

Press X on the separate Easy Mode button to enable Infinite Rupees, Infinite Magic, No Fall Damage, Infinite Diving, Increased Dive Depth, Infinite Bombs, Infinite Arrows and Infinite Slingshot Ammo, and queue Maximum Wallet and the Gold Skulltula Token action. Press X again while enabled to turn those eight switches off. Inventory changes already applied remain in the save. Individual cheats remain selectable. Infinite Health, Super Jump, One Hit Kill, Damage Multiplier, Switch Age and Teleportation are not part of this preset. Close the menu to let the game-thread inventory requests execute; the ON indicator refers to the preset switches, not confirmed inventory changes.

Slingshot ammo uses the existing pouch refill mechanism for Item_DekuSeed (child Link); it does not unlock the slingshot. With a recognized slingshot and zero ammo, it requests ten seeds initially. The token action requests only the missing quantity up to 100 using Item_Token_Gold, not 100 additional tokens each time. It does not mark individual Skulltula locations as collected or guarantee quest/reward flags. If the game does not immediately confirm the count, inspect your inventory before retrying. Back up your game save before testing.

## Switch Age

Back up your save separately. Select **Alter wechseln** and press X in normal gameplay, preferably Hyrule Field after the normal age-change story unlock. The menu closes and requests a map reload in the other age (Market fallback if the current map has no match). It does not deliberately grant quest items or advance story flags. If the map request is refused, it attempts to restore the previous age flag. The developer has confirmed age switching with a map reload. Back up your save before use; long-term save persistence and every map transition have not been independently verified.

No original game files, ROMs, generated game code or prebuilt game executables are included.

## 📋 Development History

- **V0.1.0** — initial rupee and jump cheats
- **V0.2.0** — native in-game cheat menu
- **V0.2.1** — first public beta
- **V0.2.2** — Apple-style design and diving update
- **V0.2.3** — combat, teleportation and FastBuild update with 13 functions
- **V0.2.3 Standalone** — installer revision for first-time installation and supported updates
- **V0.2.4 Test** — age switch (developer PS5 test)
- **V0.2.5** — Easy Mode, slingshot ammo, Skulltula count and reorganized menu
- **V0.2.6** — DE/EN language selector and persistent language preference

## 👑 Developer & Credits

- **bawertL** — development and PS5 testing
- [Longshot Oberon](https://github.com/rimidalv333/longshot-oberon) — upstream project

## 📜 License

GNU General Public License v3.0 ([LICENSE](LICENSE)). Upstream components retain their applicable licenses and notices. Unofficial fan-made project. Not affiliated with Nintendo or Sony.

## 💙 Support Development

This project remains completely free.

If you enjoy my work and want to support future development, you can leave a small voluntary donation:

[![Buy me a Coffee](https://img.shields.io/badge/Buy_me_a_coffee-Ko--fi-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/bawertl)

Thank you for supporting my work.
