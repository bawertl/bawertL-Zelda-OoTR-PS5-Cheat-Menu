<p align="center">
  <img src="logo.png" alt="bawertL Zelda OoTR Cheat Menu" width="100%">
</p>

<h1 align="center">bawertL Zelda OoTR Cheat Menu</h1>
<p align="center">Custom native PS5 in-game cheat menu<br>Zelda Ocarina of Time Remake | Longshot Oberon</p>
<p align="center">
  <img src="https://img.shields.io/badge/Platform-PS5-003791?style=for-the-badge" alt="PS5">
  <img src="https://img.shields.io/badge/Version-V0.2.1-green?style=for-the-badge" alt="V0.2.1">
  <img src="https://img.shields.io/badge/License-GPL--3.0-blue?style=for-the-badge" alt="GPL-3.0">
  <img src="https://img.shields.io/badge/Status-Experimental_Beta-orange?style=for-the-badge" alt="Experimental beta">
</p>


<p align="center">
  <a href="https://ko-fi.com/bawertl">
    <strong>☕ Buy me a Coffee</strong>
  </a>
</p>


> **Experimental public beta candidate.** The V0.2.1 development menu has been confirmed to open and display correctly on PS5. The standalone installer has passed local patch, backup and restore tests; its complete Windows build and PS5 runtime validation are still pending. Infinite Magic is not yet verified in-game.

## ⚔️ Features

| Cheat | Options | Test status |
|---|---|---|
| Infinite Rupees | ON / OFF | Confirmed in V0.1.0 |
| Super Jump | OFF / 1x–5x | Confirmed in V0.2.0 |
| Infinite Health | ON / OFF | Confirmed health refill in V0.2.0 |
| Infinite Magic | ON / OFF | Effect not yet verified |
| No Fall Damage | ON / OFF | Confirmed in V0.2.0 |

Jump values scale the upward displacement, not a guaranteed exact jump height. Menu text is currently German. Cheats start disabled. Flight, infinite ammunition and movement speed were removed from V0.2.1 due to stability problems.

## 📸 In-Game Preview

Real in-game photo of V0.2.1 running on a standard PS5 (firmware 13.60) with Longshot Oberon.

<p align="center">
  <img src="cheat-menu-ingame.jpg" alt="Actual PS5 gameplay with the bawertL Zelda OoTR Cheat Menu V0.2.1 open" width="85%">
</p>

*V0.2.1 development build — all five retained cheats are visible. This photo confirms the menu display, not the functionality of every cheat or the standalone installer.*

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
2. Extract the package; run `BGH_Cheats_Install.cmd` and select your clean Oberon folder (default `C:\GAMES\longshot`). Confirm with J.
3. The installer checks source versions and patch anchors, backs up affected local files and rebuilds the executable. Do not interrupt the build. Press a key at the upstream builder's final prompt if requested.
4. Wait for `BUILD-PRUEFUNG OK`. If needed, rerun the static verification via `BGH_Cheats_Verify.cmd`. Do not transfer an unverified or failed build.
5. Back up saves and the working PS5 executable separately. Close the game and transfer only the verified `dist/PPSA93339/eboot.bin` to `/data/homebrew/PPSA93339/` using FTP.
6. Start the game and open the menu using L3 + R3.

For rollback, run `BGH_Cheats_Restore.cmd` to restore the locally backed-up inputs and original executable/image, and manually restore your separately saved PS5 executable. Existing experimental BGH installations must be restored using their respective installers or replaced by a clean build before installing this standalone package. See [README.txt](README.txt) for details.

**No ROMs, NUP files, prebuilt executables or generated game code are distributed.** The executable is built locally from your own game installation.

## 📋 Development history

- V0.1.0 — initial working rupee and jump cheats.
- V0.2.0 — native in-game menu and additional experimental cheats.
- V0.2.1 — five retained cheats; standalone source installer, version checks and local backup/restore.

## 🇩🇪 Deutsch

Speziell für Zelda Ocarina of Time Remake mit Longshot Oberon auf PS5 entwickeltes Ingame-Cheat-Menü. Öffnen und schließen mit **L3 + R3**. Die fünf Funktionen können unabhängig eingestellt werden. V0.2.1 benötigt keine vorherige Cheat-Version, jedoch eine unveränderte, bereits erfolgreich gebaute kompatible Oberon-Installation unter Windows. Der vollständige Build und PS5-Test des eigenständigen Installers stehen noch aus. Installations- und Wiederherstellungshinweise: [README.txt](README.txt).

## 👑 Developer & credits

- **bawertL** — project and PS5 testing.
- [Longshot Oberon](https://github.com/rimidalv333/longshot-oberon) — upstream port.
- [Wayfarer](https://github.com/MelianLuthien/Wayfarer) — cheat implementation reference.

## 📜 License

Project code: GNU General Public License v3.0 ([LICENSE](LICENSE)). Upstream components retain their applicable licenses and notices. Unofficial fan-made project, not affiliated with Nintendo, Sony or the upstream developers.



## 💙 Support Development

If you enjoy using the bawertL Zelda OoTR Cheat Menu
and would like to support future development,
you can leave a small voluntary donation.

**All support is optional. This project remains free for everyone.**

<p align="center">
  <a href="https://ko-fi.com/bawertl">
    <img src="https://img.shields.io/badge/Buy_me_a_coffee-Ko--fi-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white">
  </a>
</p>

Thank you for supporting my work!
