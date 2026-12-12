# V0.1.7 – Spielanbindung: geprüfter Stand (11.12.2026)

**Keine Cheat-Ausführung in dieser Version.** Die Funktionsvorschau enthält echte Bezeichnungen aus dem bisherigen V0.3.0-Projekt, aber keine funktionsfähigen Spielaktionen. Das Menü versendet ausschließlich das bestehende lokale Ereignis beim Öffnen, niemals Cheat-Befehle. Eine Auswahl wird als gesperrt angezeigt; sie ändert keinen Spielwert.

## Tatsächlich eingesehene Grundlage

- Unmittelbare Basis: `bawertL_Zelda_ELF_Probe_V0.1.6_Komplettprojekt.zip` (SHA-256 `45f7dd13ac72102e8ccaa2f3f968e45407203b4921190619389e64ec1b070d17`); Stefan bestätigt eine einzelne ELF, Anzeige und Bedienung auf PS5 FW 13.60.
- Originale V0.3.0-Quellen im `src/`-Verzeichnis des vollständigen Projekts. Die nachfolgenden Dateien sind Vorlagen, die der Installer zu einer integrierten Spielversion zusammensetzt; nicht jede ältere Funktion ist unverändert Teil der finalen Version. `BGH_V030.py`, insbesondere `release_plan`, `plan`, `manifest` und `validate_sources`, und die aufgerufene Vorgängerkette dokumentieren diese Abhängigkeit.
- `src/bgh_v030_menu.inc`, Zeilen 166–176, 190–207, 209–251, 253 ff.: Namen, Originalgruppierung (acht Spieler- und acht Inventar/Kampfeinträge), 31 Teleportziele, vier Uhrzeiten, Shop und Okarina-Elemente. `src/bgh_v027d4_catalog.h`: 19 Shop-Artikel. Die neue englische Vorschau übernimmt deren Reihenfolge und Bezeichnungen; sie weicht bewusst in der Navigation ab (eigene Okarina- und Shop-Karten statt der sechs einzelnen Melodien auf der Hauptseite). Easy Mode ist zusätzlich zum bisherigen Zählschema der 21 Funktionen eine Sammelfunktion.

## Quellcodebefunde und fehlende Voraussetzungen

| Funktionsbereich | Vorlage / Nachweis | Noch nicht im ELF-Kontext verfügbar |
|---|---|---|
| Infinite Health / No Fall Damage | `bgh_cheats_ps5.h`, `bgh_heal`, `bgh_skip_fall`, Zeilen 177–189; `BGH_V023C.py` erzeugt zugehörige Spiel-Hooks | Identität und Lebensdauer des aktuellen Player-Objekts, authentischer Aufrufkontext; keine verifizierte externe Schreibroute |
| Infinite Rupees / Infinite Magic | `bgh_cheats_ps5.h`, `bgh_refill` (120–131), `bgh_data_get`, `bgh_magic` (190–211) | Native Guest-Funktionen, `Ctx`, aktueller GameData-Kontext, sichere Ausführung im Spielthread. Kein belegter einzelner stabiler RAM-Wert |
| Infinite Diving / Dive Depth | `bgh_cheats_ps5.h`, `bgh_dive_player`, `bgh_dive_limits`, `bgh_dive_depth` (214–232) | Live-Spieler- und Registerkontext, validierter Aufrufpunkt |
| Super Jump | `bgh_cheats_ps5.h`, `bgh_move` (148 ff.) | Bewegungszustand und sichere interne Positionsänderung |
| Super Speed / Noclip & Fly | `BGH_V027D2.py` (40–66), `bgh_v027d3_flight.h`, `bgh_v027d4_input.h` | Native Bewegungs-Hooks und aktuell gültiger Player-/Inputkontext |
| Bombs, Arrows, Slingshot, Wallet, Tokens | `bgh_v023b_actions.h`, `BGH_V025.py`, `bgh_v025_items.h` | Native Pouch-Abfragen, Änderungen über Spielmethoden und Bestätigung des Ergebnisses |
| One Hit Kill / Damage Multiplier | `bgh_v023c_combat.h`, `bgh23_combat_commit`; `BGH_V023C_Hooks.py` | Originaler Schadens-Transaktionskontext, richtige Empfängeridentität |
| Time Control | `bgh_v027_time.h`, `bgh27_set_time` (5–14) | Validierter World-Kontext, native Funktion im richtigen Thread |
| Switch Age / Teleportation | `bgh_v024_age.h`, `bgh_v023b_actions.h`, `bgh23_step` (32–43) | Native Reise-/Reload-Logik, aktueller Spielzustand und Ergebniskontrolle |
| Easy Mode | `bgh_v025_controls.h` und spätere Änderungen in `BGH_V027.py` | Mehrere der obigen Funktionen, keine separate externe Umsetzung |
| Ocarina Songs / Epona | `bgh_v027d4_input.h`, `bgh28_song_input`, `bgh_zelda_input` | Native Eingabepipeline und tatsächlicher Note-Ready-Zustand; das externe Lesen des Controllers ist kein Eingabeersatz |
| Shop | `bgh_v027d4_shop.h`, `bgh30_shop_step` (16–39), `bgh_v027d4_catalog.h` | Native Inventar-API, gültiger Actor, begrenzte Mengen und verifizierte Bestandsänderung |

Die belegte Controller-Erkennung in SceShellUI und das PUI-Menü beweisen keine Ausführung von Spielfunktionen in Longshot. Die originale V0.3.0 nutzt einen anderen Ausführungskontext. `bgh_zelda_step` (234 ff.) überprüft Player-Typ, Komponenten, Ressource, Ereignisse und aktiven Spielzustand, bevor Aktionen laufen. Diese Voraussetzungen fehlen der externen ELF. Ein VM-Mapping ist außerdem keine Bestätigung der enthaltenen Daten oder einer eindeutigen Spiel-Build-Signatur.

## Entscheidung

Eine tatsächliche erste Cheat-Funktion ist noch nicht sicher portierbar. Die Analyse bevorzugt zunächst eine nachweisbare, begrenzte Anbindung an einen bestätigten Longshot-Build mit einem eindeutigen aktiven Spielkontext; erst danach kann ein einzelner begrenzter Effekt getestet werden. Kandidat Infinite Health: vorhandene interne Vorlage ist klein und prüft bereits Player-Identität, aktuelle und maximale Gesundheit. Das ist eine Priorisierung, kein bestätigtes externes Verfahren. Es wird kein Offset geraten, kein roher Wert blind gesucht oder geändert und keine Eingabe in das Spiel eingespeist. Kein Versprechen, dass alle 21 ohne Änderung der eboot.bin erreichbar sind.

Alle Spielfunktionen bleiben bis zu einem belastbaren Implementierungsnachweis gesperrt. Die ursprüngliche V0.3.0 bleibt vollständig erhalten; die Vorschau aktiviert sie nicht und verändert keine Spielstände. Die Testkombination bleibt RIGHT + R3, um sie vom installierten L3 + R3-Menü zu unterscheiden.

## V0.1.8 addendum — still no gameplay backend
The supplied V0.1.7 hardware log `24gbXn` has `VM END records=15324 valid=1 clue_records=3 base=1 image=1 data=1` at the last VM scan (101 s). The image and data clue regions have protection 0x3. These are VM metadata, not content, offsets, guest-build identity or proof of a safe write route. Gemini's independent review correctly identifies the missing exact guest-build identity, externally validated access and thread-safe active game context. V0.1.8 adds a lifecycle gate, not these proofs. No read/write of game bytes, no external guest calls, no native game command transport, no unlocked entry. Only after stability and a separately verified runtime identity can the gameplay backend be evaluated. Original V0.3.0 source is unchanged.

## V0.1.9 addendum — page stability only
The V0.1.8 real ShellUI trace establishes a PUI detach failure at the Teleportation page boundary, not a guest execution error. V0.1.9 replaces normal detach/reorder with lazy stable page groups and guards against overlapping controller starts. No guest build/access proof has been added. All actions remain LOCKED; V0.3.0 is unchanged. Hardware stability and resource use must be confirmed before further backend work.

## V0.2.0 addendum — First read-only game integration attempt
V0.1.9's actual hardware test and logs establish the page-cache fix and lifecycle behavior for the tested scope. The previous mapping-only probe is extended to attempt bounded SDK read-only GameData and event-state candidate checks; see `game_read_probe.h` and README. The expected guest build ID is not yet verified in the target. Native calls depend on the internal `Ctx`, game-thread state and host function lookup; a readable GameData bool is not evidence that native teleport or the health update can run externally. No new game write route, remote execution, or game command transport exists. Every cheat remains LOCKED. This version cannot perform a teleport or health refill. The next decision depends on real read results and an independently supported active game context, not on simulated success. Stable integrated V0.3.0 is unchanged.

## V0.2.1 addendum — First active refill tests
Real V0.2.0 adult Link read evidence allows testing a bounded copyin route against independently documented 1.1.1 structural profile and validated current game state. `game_write_probe.h` adds fixed live magic, current health and existing bomb stock refills. No native call backend, no arbitrary write API; structural profile is not full build-ID proof. `REFILL READBACK OK` is data readback only, not an in-game result. Speed and teleport are still locked for the reasons in the original review. See README for exact layout references, experimental limits and test protocol. V0.3.0 remains untouched.

## V0.2.2 addendum — player identity correction
The actual V0.2.1 log efkG4Z reports five identical player_identity refusals, attempted=0, 52 copyout calls and 564 requested bytes each. No write path was reached. Gemini's independent review pointed out the mixed object-role assumptions and synthetic fixture weakness; aggregate counts cannot uniquely identify which player branch failed. The exact pinned sloperina sources identify the five direct global paths as entity paths and provide an additional equipment-owner path. The correction validates both entity and wrapper roles bidirectionally and rejects conflicting verified players. It uses the independently documented Life component path (components+0x2b8) with original owner/type/parameter checks, adds the original magic busy check, and exposes path-specific and typed-field diagnostic reasons. All three refill tests are still experimental, not confirmed in game; no extra cheats unlocked, no native call route. V0.3.0 unchanged. See README for evidence, remaining risks and test protocol.

## V0.2.3 addendum — SDK write result diagnosis
V0.2.2 real hardware: Magic player identity and live value validated, 240 -> 180 detected; attempted callback returned -1, all tests disabled; no proven write. Health/Bombs individually untested. SDK v0.43 exact sources mdbg.h, mdbg.c, kernel_procio.c and syscall.c reviewed. No permission change or alternate backend implemented. New logs separate guard and SDK, preserve advisory errno, describe the prewrite VM region and perform one read-only post-error check after target revalidation and fresh VM snapshot. Retain all original game gates and fail closed. No PS5 fix or hardware success claimed.
