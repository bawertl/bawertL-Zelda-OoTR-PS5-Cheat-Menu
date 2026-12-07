<p align="center">
  <img src="logo.png" width="100%" alt="bawertL Zelda OoTR Cheat Menu">
</p>

# bawertL Zelda OoTR Cheat Menu

Native PS5 in-game cheat menu for Zelda Ocarina of Time Remake running on Longshot Oberon.

<p align="center">
  <img src="https://img.shields.io/badge/Platform-PS5-003791?style=for-the-badge" alt="PS5">
  <img src="https://img.shields.io/badge/Version-V0.2.3-green?style=for-the-badge" alt="V0.2.3">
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

V0.2.3 includes 13 integrated cheat functions:

| Cheat | Options |
|---|---|
| Infinite Rupees | ON / OFF |
| Super Jump | 1–5× |
| Infinite Health | ON / OFF |
| Infinite Magic | ON / OFF |
| No Fall Damage | ON / OFF |
| Infinite Diving | ON / OFF |
| Increased Dive Depth | 20 |
| Infinite Bombs | ON / OFF |
| Infinite Arrows | ON / OFF |
| Maximum Wallet | Activate |
| One Hit Kill | ON / OFF |
| Damage Multiplier | 1–10× |
| Teleportation | 31 destinations |

## ✨ What's New in V0.2.3

- 13 cheat functions in a modern two-column menu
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

![bawertL Zelda OoTR Cheat Menu V0.2.3 on PS5](cheat-menu-ingame.jpg)

Actual in-game photo of the V0.2.3 two-column cheat menu running on PS5.

The visual style is based on my own [Apple Design Skill](https://github.com/bawertl/Apple-Design-Skill).

## ⚡ Standalone Installer & FastBuild

**No previous BGH cheat release is required.** The standalone installer revision supports a direct first installation on a compatible, successfully built, unmodified Longshot Oberon project, or an update from exact supported BGH V0.2.1, V0.2.2 or V0.2.3 sources. It installs the final cheat sources in one transaction and uses the existing local build cache. It does not run older installers or intermediate compilations. The runtime and menu remain unchanged from the tested V0.2.3.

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
5. Wait for the final message `BUILD-PRUEFUNG OK: V0.2.3, 13 functions. Release present.` Do not transfer a failed or partial build.
6. Close the game and transfer only `dist/PPSA93339/eboot.bin` from your selected Longshot folder to `/data/homebrew/PPSA93339/eboot.bin` via FTP.
7. Restart the PS5, enable the homebrew environment and launch the game. Press L3 + R3 to open the cheat menu.

Included tools: `INSTALL.cmd` (install/update), `VERIFY.cmd` (verify local build) and `RESTORE.cmd` (restore previous local files). See [README.txt](README.txt) for detailed installation notes.

The V0.2.3 runtime was built and launched successfully on PS5. The standalone installer revision passed local source, backup and restore fixture tests; a real Windows first installation on unmodified Oberon still requires validation. Infinite Arrows has not yet been individually verified in-game. Combat modifiers may also affect other damage to nonplayer actors.

No original game files, ROMs, generated game code or prebuilt game executables are included.

## 📋 Development History

- **V0.1.0** — initial rupee and jump cheats
- **V0.2.0** — native in-game cheat menu
- **V0.2.1** — first public beta
- **V0.2.2** — Apple-style design and diving update
- **V0.2.3** — combat, teleportation and FastBuild update with 13 functions
- **V0.2.3 Standalone** — installer revision for first-time installation and supported updates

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
