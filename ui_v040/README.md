# V0.4.0 – Original Interface Edition (natives UI-Modul)

Eigenständiges C++17-Menümodell und Renderbefehle. Kein PS5-Overlay-Backend, kein Spielzugriff, kein PS5-ELF-Build. Nicht als Ersatz des bisherigen Komplettprojekts verwenden.

Referenz: V0.3.0, src/bgh_v030_menu.inc, aus dem bereitgestellten V0.2.4.1-Archiv; frühere UI-Ausgabe V0.4.0 für die zweisprachigen Listen und vorhandenen Lied-/Pferdmasken. Geometrie Hauptpanel 1080 × 604, 16 Ziele, 6 Kategorien, 6 Songs, 2 Sprachen, Shop, Epona. Hauptkategoriesymbole anhand der Originalgeometrie gezeichnet. Shop-Symbol vereinfacht; Untermenüs verwenden ein gemeinsames Listenlayout. Sprachspeicherung über vom eigenständigen UI-Aufrufer gewählten privaten Dateipfad; kein automatischer Aufruf oder PS5-Persistenztest. Easy Mode bleibt AUS und alle Spielaktionen LOCKED. Der Zähler zeigt 0 aktiv. Keine vorgetäuschte Spielverbindung.

## Host-Prüfung
`bash ui_v040/run_tests.sh` (aus Repository-Root) oder `bash run_tests.sh` (aus ui_v040). Benötigt einen C++17-Compiler. Optional `CXX=clang++ bash ui_v040/run_tests.sh`.

`menu.hpp` enthält Zustandsmodell, Rechtecke, Übersetzungen und öffentliche UI-Schnittstelle. `menu.cpp` erzeugt Renderbefehle ohne plattformspezifischen Renderer. `assets/` enthält 14 PNG-Symbole, `tests/` testet die geometrische Übereinstimmung und Zustandsübergänge. Ein tatsächlicher grafischer Renderer und Controller-Anbindung sind nicht enthalten. Die Tests prüfen keine sichtbare PS5-Ausgabe.

## GitHub
Optional getrennt in Branch `ui-v0.4.0` aus `main` ablegen. Ordner `ui_v040/` additiv hochladen. Bestehende Dateien und Workflows nicht überschreiben. Diese Ausgabe enthält bewusst keinen Workflow zum Erstellen einer PS5-Payload. GitHub- und PS5-Build nicht durchgeführt. Kein Transfer auf die PS5.
