<p align="center">
  <img src="logo.png" alt="bawertL Zelda OoTR Cheat Menu" width="100%">
</p>

<h1 align="center">bawertL Zelda OoTR Cheat Menu</h1>
<p align="center">Custom native PS5 in-game cheat menu<br>Zelda Ocarina of Time Remake | Longshot Oberon</p>
<p align="center">
  <img src="https://img.shields.io/badge/Platform-PS5-003791?style=for-the-badge" alt="PS5">
  <img src="https://img.shields.io/badge/Version-V0.2.2-green?style=for-the-badge" alt="V0.2.2">
  <img src="https://img.shields.io/badge/License-GPL--3.0-blue?style=for-the-badge" alt="GPL-3.0">
  <img src="https://img.shields.io/badge/Status-Experimental_Beta-orange?style=for-the-badge" alt="Experimental beta">
</p>

<p align="center">
  <a href="https://ko-fi.com/bawertl"><strong>☕ Buy me a Coffee</strong></a>
</p>

> **V0.2.2 Public Beta — Apple Design & Diving Update.** The developer reports that the new design and both diving functions work on a standard PS5 (firmware 13.60). The final V0.2.2 build also starts and displays all seven options correctly on PS5, as confirmed by the developer on December 6, 2026. A complete clean standalone installer test is still pending. Infinite Magic remains unverified in-game.

## ⚔️ Features

| Cheat | Options | Test status |
|---|---|---|
| Infinite Rupees | ON / OFF | Confirmed in V0.1.0 |
| Super Jump | OFF / 1x–5x | Confirmed in V0.2.0 |
| Infinite Health | ON / OFF | Confirmed health refill in V0.2.0 |
| Infinite Magic | ON / OFF | Effect not yet verified |
| No Fall Damage | ON / OFF | Confirmed in V0.2.0 |
| Infinite Diving | ON / OFF | Confirmed by developer in V0.2.2 development build |
| Increased Dive Depth (20) | ON / OFF | Confirmed by developer in V0.2.2 development build |

Jump values scale the upward displacement, not a guaranteed exact jump height. Menu text is currently German. Cheats start disabled. Flight, infinite ammunition and movement speed were removed from V0.2.1 due to stability problems.

The increased depth option raises a positive initial depth limit below 20 to 20; it is not unlimited depth. Enable before a dive. Disable before the next dive to return to the original limit. There is no separate infinite oxygen or drowning-damage option.

## 📸 In-Game Preview

<p align="center">
  <img src="cheat-menu-ingame.jpg" alt="Real PS5 photo of the final V0.2.2 menu with all seven cheats active" width="85%">
</p>

*Actual final V0.2.2 build running on a standard PS5. All seven options are active (Super Jump 3x); the photo confirms the final menu display, not the individual effect of every cheat.*

The native overlay follows [bawertL Apple Design Skill](https://github.com/bawertl/Apple-Design-Skill): translucent material, spring animations, immediate controller feedback, animated switches and an active-cheat counter. Optional reduced motion: `BGH_REDUCED_MOTION=1` in `longshot_env.txt`.

## 🎮 DualSense Controls

| Button | Action |
|---|---|
| L3 + R3 | Open / close cheat menu |
| D-pad Up / Down | Select cheat |
| D-pad Left / Right | Change value |
| Cross (X) | Toggle |
| Circle | Close menu |
| R3 + D-pad Up | Toggle rupees (legacy shortcut) |
| R3 + D-pad Down | Toggle jump (legacy shortcut) |

The game continues in the background while the cheat menu is open.

## 🖥️ Compatibility

- Standard PlayStation 5, firmware 13.60 (development test setup).
- Longshot Oberon 3.0.0 with matching bugfix.
- Title ID: `PPSA93339`.
- Game build 1.1.1, build ID `E0F3CCFAF50065AE4EA01EB5AEB13B1A45DA3348`.
- Standalone Windows installer requires an already successfully built, unmodified Oberon installation with local build cache and Windows tools. No earlier cheat version required.

Other console models, firmware and game/source builds have not been verified.

## 📦 Installation

1. Obtain the source package from this repository or [Releases](../../releases). Use your own legitimate game and compatible Oberon build.
2. Extract the package. Run `BGH_Cheats_Install.cmd` for a clean build, `BGH_Design_Install.cmd` for the matching V0.2.1 installation, or `BGH_Release_Install.cmd` for the exact V0.2.2 test build installed via the design installer. Press Enter at the default path `C:\GAMES\longshot`, then J to confirm.
3. The installer checks source versions and patch anchors, backs up affected local files and rebuilds the executable. Do not interrupt the build. Press a key at the upstream builder's final prompt if requested.
4. Wait for `BUILD-PRUEFUNG OK`. If needed, rerun the static verification via the corresponding Verify CMD. Do not transfer an unverified or failed build.
5. Back up saves and the working PS5 executable separately. Close the game and transfer only the verified `dist/PPSA93339/eboot.bin` to `/data/homebrew/PPSA93339/` using FTP.
6. Start the game and open the menu using L3 + R3. If startup fails after replacement, restart the console fully and reactivate the homebrew environment before retrying.

For rollback use the Restore CMD corresponding to the installer, then manually restore your separately saved PS5 executable. For other modified versions, restore first or use a clean build. See [README.txt](README.txt) for details.

**No ROMs, NUP files, prebuilt executables or generated game code are distributed.** The executable is built locally from your own game installation.

## 📋 Development history

- V0.1.0 — initial working rupee and jump cheats.
- V0.2.0 — native in-game menu and additional experimental cheats.
- V0.2.1 — five retained cheats; standalone source installer, version checks and local backup/restore.

- V0.2.2 — Apple-inspired native interface, infinite diving and increased dive depth (20).

## 🇩🇪 Deutsch

V0.2.2 kombiniert das neue Apple-Design mit sieben unabhängig schaltbaren Cheats. Beide Tauchfunktionen wurden vom Entwickler auf seiner PS5 als funktionierend bestätigt. Auch der finale Build mit bereinigten Menütexten und der Versionskennung V0.2.2 startet und zeigt alle sieben Optionen korrekt an; die Spiellogik ist unverändert. Der vollständige Test des Installers auf einer sauberen Windows-Installation steht noch aus. Installations- und Wiederherstellungshinweise: [README.txt](README.txt).

## 👑 Developer & credits

- **bawertL** — project and PS5 testing.
- [Longshot Oberon](https://github.com/rimidalv333/longshot-oberon) — upstream port.
- [Apple Design Skill](https://github.com/bawertl/Apple-Design-Skill) — interface design principles.
- [Wayfarer](https://github.com/MelianLuthien/Wayfarer) — cheat implementation reference.

## 📜 License

Project code: GNU General Public License v3.0 ([LICENSE](LICENSE)). Upstream components retain their applicable licenses and notices. Unofficial fan-made project, not affiliated with Nintendo, Sony or the upstream developers.


## 💙 Support Development

If you enjoy using the bawertL Zelda OoTR Cheat Menu and would like to support future development, you can leave a small voluntary donation.

**All support is optional. This project remains free for everyone.**

<p align="center">
  <a href="https://ko-fi.com/bawertl">
    <img src="https://img.shields.io/badge/Buy_me_a_coffee-Ko--fi-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white">
  </a>
</p>

Thank you for supporting my work!
