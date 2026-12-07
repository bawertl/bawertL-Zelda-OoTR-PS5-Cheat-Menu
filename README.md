<p align="center"><img src="logo.png" alt="bawertL Zelda OoTR Cheat Menu" width="100%"></p>

# bawertL Zelda OoTR Cheat Menu — V0.2.3

Native in-game cheat menu for Longshot Oberon on PlayStation 5. **13 functions** in a two-column overlay, with incremental compilation from an existing supported local installation. German menu labels.

<p align="center">
  <img src="https://img.shields.io/badge/Platform-PS5-003791?style=for-the-badge" alt="PS5">
  <img src="https://img.shields.io/badge/Version-V0.2.3-green?style=for-the-badge" alt="V0.2.3">
  <img src="https://img.shields.io/badge/License-GPL--3.0-blue?style=for-the-badge" alt="GPL-3.0">
  <img src="https://img.shields.io/badge/Status-Public_Beta-orange?style=for-the-badge" alt="Public beta">
</p>
<p align="center"><a href="https://ko-fi.com/bawertl"><strong>☕ Buy me a Coffee</strong></a></p>
<p align="center"><a href="../../releases/tag/v0.2.3"><strong>Download V0.2.3 — Public Beta</strong></a></p>

> **V0.2.3 Public Beta — Combat, Teleportation & FastBuild Update.** The developer confirmed successful installation and the new 13-entry menu on PS5 on December 7, 2026. Individual effects were tested on the preceding V0.2.3 as documented below; infinite arrows remain unverified. An existing supported BGH installation is required.

## Features

| Function | Developer's PS5 test of the preceding V0.2.3 |
|---|---|
| Infinite Rupees | Confirmed |
| Super Jump (1–5×) | Confirmed at 3× |
| Infinite Health | Existing function; not retested in the last session |
| Infinite Magic | Not retested in the last session |
| No Fall Damage | Not retested in the last session |
| Infinite Diving | Not retested in the last session |
| Increased Dive Depth (20) | Not retested in the last session |
| Infinite Bombs | Confirmed |
| Infinite Arrows | Not yet tested (no bow available) |
| Maximum Wallet | Confirmed |
| Teleportation (31 destinations) | Travel to marketplace confirmed; not every destination tested |
| One Hit Kill | Confirmed on tested enemy |
| Damage Multiplier (1–10×) | Menu range confirmed; 2× and return to 1× confirmed on tested enemy |

The combat modifier excludes the player but is receiver-filtered: the actual attacker is not conclusively identified, and other damage to nonplayer actors may be affected. Not every enemy or damage source was tested.

The unsupported experimental maximum-health-capacity action was removed from the menu and active runtime; Infinite Health remains available. Historical source templates in `src/` are retained only for verifying and migrating older installs.

## Controls

L3 + R3 opens the cheat menu; the D-pad navigates four directions. X toggles/activates a function. Super Jump and Damage Multiplier use X to enter value editing, left/right to adjust, X to confirm. Circle closes the menu. Teleportation uses a separate destination page.

## Compatibility and installation

- PS5 firmware 13.60 was used for development testing.
- Longshot Oberon 3.0.0 + matching bugfix, game version 1.1.1, build ID `E0F3CCFAF50065AE4EA01EB5AEB13B1A45DA3348`, title `PPSA93339`.
- **This release updates a supported BGH V0.2.2 or V0.2.3 installation on a successfully built Windows Oberon project.** A clean, unmodified Oberon installation is not supported directly by this package. For first installation, obtain the [compatible previous V0.2.2 release](../../releases/tag/v0.2.2) and follow its instructions first. The clean-install route has not been independently confirmed. Other builds are unverified.

1. Download `bawertL_Zelda_OoTR_Cheat_Menu_V0.2.3_Public_Beta.zip` from the [V0.2.3 Releases page](../../releases/tag/v0.2.3). Extract it, keep `src/` next to the three CMD files, and back up your working console executable and save.
2. Run `INSTALL.cmd`. Enter the local Oberon path and confirm with J.
3. The installer verifies the prior sources, backs up affected local files and uses the existing title-only compiler/cache. It does not regenerate game code. On an existing complete V0.2.3 or Heartfix, the generated combat source is not modified.
4. Transfer only `dist/PPSA93339/eboot.bin` to `/data/homebrew/PPSA93339/eboot.bin` **after the final `BUILD-PRUEFUNG OK: V0.2.3, 13 functions. Release present.`** Restart the console and reactivate the homebrew environment.
5. Open the menu and verify the 13 entries. `VERIFY.cmd` checks the local output and `RESTORE.cmd` restores the previous backed-up local files. Back up saves separately; rollback does not revert game saves.

See [README.txt](README.txt) for detailed installation and error handling. The cache guard prevents unexpected large rebuilds; it cannot guarantee a particular duration. No generated game code, game files, binaries or ROMs are included.

## Local verification and release status

Seven installation/migration and restore scenarios were exercised with captured source fixtures and simulated executable/image files, including the preceding Heartfix and the complete 14-function build without its original manifest. An additional fixture test reconstructs the Heartfix from the captured original host sources and verifies installation without the Heartfix manifest, resumption, rollback and rejection of changed files or invalid manifests. The same source tests checked refusal of stale executables, forbidden removed-feature markers and changed installed files. The menu drawing and navigation were checked with native host-side stubs, including the 13 distinct labels, both multiplier editors and all 31 travel destinations. The previously successful FastBuild helper is unchanged byte-for-byte.

Run the included host-side menu drawing test with a C++17 compiler on Linux:

```sh
c++ -std=c++17 -O2 tests/menu_layout.cpp -o /tmp/bgh_menu_layout
/tmp/bgh_menu_layout
```

The fixture and host-stub tests are separate from hardware testing. On December 7, 2026, the developer reported a successful Windows build/installation of the final 13-function installerfix package and confirmed that the heart action was gone in the running PS5 menu. The preceding 14-function version supplied the individual effect tests above. This does not independently confirm every cheat, every destination, or migration from older versions on real hardware. Arrows remain unverified.

## Earlier in-game preview

![Actual earlier V0.2.2 menu](cheat-menu-ingame.jpg)

Real photo of the earlier V0.2.2 menu (seven entries), not a screenshot of the current 13-entry version.

## Development history

- V0.1.0 — initial rupee and jump cheats.
- V0.2.0 — native in-game menu and additional experimental cheats.
- V0.2.1 — five retained cheats, standalone source installer, version checks and local backup/restore.
- V0.2.2 — Apple-inspired design and two diving functions.
- V0.2.3 — 13 functions, two-column navigation, combat modifiers, ammunition, maximum wallet, 31 travel destinations, incremental FastBuild and simplified installer. The experimental maximum-heart action was removed before release.

## Deutsch

V0.2.3 enthält 13 Cheat-Funktionen, ein zweispaltiges Menü, 31 Teleportationsziele sowie One Hit Kill und einen Schadensmultiplikator von 1–10×. Die finale Installation und das Menü ohne die experimentelle Herzfunktion wurden vom Entwickler am 7. Dezember 2026 bestätigt. Unendlich Pfeile ist noch nicht praktisch geprüft. Dieses Paket ist ein Update für eine unterstützte BGH V0.2.2 oder V0.2.3, kein direkter Erstinstaller für ein unverändertes Oberon. Siehe [README.txt](README.txt) für die Installation.

## Credits and license

- **bawertL** — project and PS5 testing.
- [Longshot Oberon](https://github.com/rimidalv333/longshot-oberon) — upstream port.
- Original upstream/adapted components retain their license and attribution notices.
- GNU GPL v3.0 — [LICENSE](LICENSE). Unofficial fan project, not affiliated with Nintendo or Sony.

## 💙 Support Development

All support is optional. This project remains free for everyone.

<p align="center">
  <a href="https://ko-fi.com/bawertl">
    <img src="https://img.shields.io/badge/Buy_me_a_coffee-Ko--fi-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white" alt="Buy me a coffee">
  </a>
</p>
