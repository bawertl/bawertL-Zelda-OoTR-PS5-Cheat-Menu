# bawertL Zelda ELF Probe V0.1.1 — process discovery experiment

**Diagnostic only. Not a cheat menu. No ELF binary is included in this source package.**

## Changes from V0.1.0
The real PS5 13.60 test ran successfully from Payload Manager without an observed game crash. The log reported 90 successful app-info queries, zero matches for PPSA93339, and a 474479069-byte SELF-like eboot at `/data/homebrew/PPSA93339/eboot.bin`. The file alone does not establish a running process identity.

V0.1.1 polls process metadata approximately once per second for up to about 120 seconds (query time may affect timing). It logs an initial process list, new/changed/disappeared processes, status approximately every 10 seconds, and a final summary. Logs are flushed after each line. PID plus reported start time identifies an observation; multiple matching terms on one record do not cause repeated selection. The probe itself is excluded from match counts. Each observation contains reported command, title, app ID/type, parent PID, executable path where available, and query errors. It uses `KERN_PROC_PATHNAME` from the pinned SDK; its runtime availability on PS5 is unverified. Empty or unavailable paths are not inferred from installed files.

Flags: 0x1 exact title PPSA93339; 0x2 exact executable path `/data/homebrew/PPSA93339/eboot.bin`; 0x4 PPSA93339 directory component (or command hint); 0x8 case-insensitive Zelda, Hookshot, Longshot, Oberon, OoTR or Ocarina; 0x10 eboot.bin basename. Flags combine on one process record. Only exact path/title are strong clues, not proof of identity. The first match is never automatically selected. No process is activated, even if a strong clue is unique. VM mapping query is intentionally deferred in this version until process identity is established. No memory contents read or written, no code injection, no cheats, no save or eboot writes. Only intentional file write is a new unique diagnostic log in `/data/`. The log contains system process names and executable paths; share privately, not publicly. No game files are included.

## Build
Create `elf-probe-v0.1.1` from `elf-probe-v0.1.0`, NOT main. Upload the update ZIP contents directly to that branch, preserving relative paths; all six files replace their V0.1.0 equivalents. In the web UI, upload `elf_probe` from repository root and the workflow file inside `.github/workflows` if hidden folders cannot be dragged. Commit to the test branch. Workflow starts on push to that branch. Download `bawertL_Zelda_ELF_Probe_V0.1.1_TEST` after green build and verify SHA256.txt. Uses official SDK v0.42, verified release asset digest as in successful V0.1.0 workflow. No branch or release is created by this source package. Local host matching tests pass; PS5 compile/link and runtime not yet verified for V0.1.1.

## Test on PS5 (Payload Manager, no external sender)
1. Keep the existing working patched Zelda V0.3.0 and save backups. Close Zelda first, keep existing jailbreak setup unchanged.
2. Start `bawertL_Zelda_ELF_Probe_V0.1.1.elf` via Payload Manager from USB. Immediately leave Payload Manager and launch Zelda normally, load save. If the manager blocks navigation until completion, report that rather than force closing it.
3. Keep Zelda running for at least 2 minutes after sending the payload, preferably a little longer (about 130 seconds). Keep old menu closed, cheats off. No new menu or notification expected.
4. Fetch the newest `/data/bawertL_Zelda_ELF_Probe_XXXXXX` file via FTP and send privately. Check first line v0.1.1 and whether END observation is present. If partial/missing, send what exists and report whether game or manager remained running; termination on app switch is not yet ruled out.
5. Do not change or restore eboot.bin for this test. If needed, separately repeat starting game first and switching to Payload Manager. No PC payload sender required.

SDK sources: https://github.com/ps5-payload-dev/sdk/tree/v0.42/samples/ps (John Törnblom 2023, GPL-3.0-or-later); https://github.com/ps5-payload-dev/sdk/blob/v0.42/include/freebsd/sys/sysctl.h ; https://github.com/ps5-payload-dev/sdk/blob/v0.42/include/freebsd/sys/user.h ; https://github.com/ps5-payload-dev/sdk/releases/tag/v0.42 . Original V0.3.0 game patch source unchanged. GPL-3.0-only (root LICENSE). No public release authorized.
