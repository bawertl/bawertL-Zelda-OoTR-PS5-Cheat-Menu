# V0.4.2 – Grundgerüst

Eigenständiges natives UI-Quellmodul, abgeleitet aus Astras V0.4.1 (ui_v041). Kein PS5-ELF, kein Patch für das laufende externe Overlay.

## Layout
1080 × 604, 6 Hauptkacheln (2 × 3), 6 Liedkacheln (3 × 2), DE/EN oben rechts, bestätigter Aktivitätszähler, Shop links und Epona rechts unten. Anthrazit, abgerundete Kacheln und blauer Fokus. Pfeile nur für Spieler, Ausrüstung & Kampf, Zeitsteuerung und Teleportation. Alterswechsel, Easy Mode, sechs Lieder, Shop und Epona sind direkte UI-Auswahlziele ohne Untermenü; sie melden nicht verfügbar und verändern keine Spielzustände. Die frühere Shop-Liste bleibt als unveränderte Katalogstruktur im Quellcode, ist aber nicht über die Hauptseite erreichbar. Sprache kann lokal umgeschaltet und gespeichert werden.

Der Zähler zählt nur übergebene bestätigte IDs; ohne Backend sind keine bestätigt. Keine Behauptung, dass auf der Konsole null Cheats aktiv sind.

## Prüfung
`bash run_tests.sh` (C++17); `python3 generate_menu_assets.py` (Python/Pillow/DejaVuSans, keine Fonts mitgeliefert). PNGs in generated/ sind tatsächliche gerasterte Draw-Ausgaben; home_de_2.png und home_en_2.png zeigen den ersten Fokus.

## Abgrenzung
Keine Änderung an grafik-v0.4.1, keine PS5-Renderer-Anbindung, keine physischen Controller- oder Hardwaretests, kein ELF-Build. Nicht elf_probe/menu_assets.h ersetzen: dessen bestehende acht Auswahlfelder entsprechen nicht diesem Layout. Kein direktes Repository-Root-Update.
