# V0.4.4 – Interactive UI (standalone)
Separate UI-only source package based on the V0.4.3 artwork and the previous navigation prototype. All paths are relative to the repository root. No existing payload files are replaced.

The native SDL2 preview accepts D-pad, A/Cross, B/Circle and keyboard arrows, Enter, Escape. Selection opens a local preview panel only; it performs no game actions. The browser preview is also included. The GitHub workflow builds a **Linux ELF**, not a PS5 ELF. No PS5 controller or hardware compatibility is claimed. This package does not connect to the existing overlay or any external process.

Run on Linux: install libsdl2-dev and libsdl2-image-dev, then `make` in this directory and run `./menu-preview` from the same directory. `make test` checks the navigation graph.
