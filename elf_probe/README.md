# bawertL Zelda ELF Probe V0.1.0 — separate developer experiment

**Not a working cheat menu. No ELF binary is included in this source package.**
Existing V0.3.0 and all original source files are unchanged. The aim is eventually a session-only payload for users who already have a compatible Zelda PS5 installation, without Windows build or replacement of their game executable.

## Build (developer only)
Suggested branch: `elf-probe-v0.1.0`, based on public `main` / `v0.3.0`. No branch, upload, run or release has been created. Upload the contents of the GitHub update ZIP directly to that separate branch, preserving paths. Do not upload to main. The workflow is configured to run when the new files are pushed to this branch. GitHub Actions must be enabled. Download the artifact `bawertL_Zelda_ELF_Probe_V0.1.0_TEST` only after a successful build, and check its SHA256.txt. An Actions result is not a hardware test. Alternatively build with `make -C elf_probe` and `PS5_PAYLOAD_SDK` pointing to the SDK v0.42 installation on Linux.

SDK is pinned to official v0.42 (release description adds 13.60 support). The release API reported SHA-256 `8cfbc7cd5811e719eb4f0c47eea668d3dc7b40bc8ab11c4a5031d40c23ec02da`; the workflow checks it before extraction. No SDK files included in this archive. The actual SDK download was blocked by the local environment, so no PS5 compile/link or binary verification has been performed. Host helper tests (12 assertions) and C syntax with mocked OS declarations passed; these do not prove ABI compatibility.

## Console test — only after the actual build succeeds
1. Keep V0.3.0 and working eboot/save backups. Do not replace any game file. Ideally use the original unmodified compatible Oberon build for a later baseline; no need to change your existing installation to test process identification.
2. Start Zelda normally on the PS5, then send the probe ELF to the already active compatible ELF loader (usual port 9021, use your existing sender). Do not alter the jailbreak configuration.
3. The probe exits after querying running title metadata and inspecting the header of `/data/homebrew/PPSA93339/eboot.bin`. It queries VM map metadata only for a unique matching title, after checking the title and app ID again. No process memory content is read or written. No hooks, overlay, cheats or save changes are performed. The only intentional file write is a new uniquely named diagnostic log under `/data/bawertL_Zelda_ELF_Probe_XXXXXX` if permitted; output also goes to stdout. Return code 0 only means one title match, not that any cheat works. If no target or multiple targets, no VM map query is attempted. VM map access may be refused. Do not use on any other game.
4. Return the log or sender output; note whether the game was the existing V0.3.0 patched build or a clean base. If the file path is absent, do not move game files; report the observation. No menu or toast is expected.

## Why a new integration is required
Actual V0.3.0 installer imports dev4 planning code, modifies host/bgh_cheats_ps5.h, host/nn_hid.c, Vulkan menu source/include and generated code hooks, and invokes FastBuild. `bgh_v027d4_shop.h` needs the live `Ctx` and validated player-thread operations. Ocarina depends on game input state, UI on Vulkan/ImGui. The guest addresses in the C sources are not directly host addresses. Oberon v3.0.0 host/hos_main.c reserves a guest window at A64_HOST_BASE and exposes hos_guest_base(); the exact numeric constant from the corresponding lifted build is not verified here. A title match or an eboot header cannot establish the guest base, function offsets, build ID or safe game-thread integration. No offsets guessed. Need actual clean target's build identity and mappings, then validated integration and basic feature test before porting UI and advanced actions. No permanent patching of eboot intended. Do not copy offsets from GTA or another firmware/build.

Sources (read during development):
- https://github.com/ps5-payload-dev/sdk/tree/v0.42/samples/ps (process enumeration sample; John Törnblom 2023, GPL-3.0-or-later; adapted declaration and query)
- https://github.com/ps5-payload-dev/sdk/blob/v0.42/include/freebsd/sys/user.h (variable VM record)
- https://github.com/ps5-payload-dev/sdk/releases/tag/v0.42
- https://github.com/rimidalv333/longshot-oberon/blob/v3.0.0/host/hos_main.c
- https://github.com/rimidalv333/longshot-oberon/blob/v3.0.0/host/hos_mem.c
- local original V0.3.0 ZIP, SHA-256 1d2e2a31140972051fd99fe2e8c1ca6bdd7a7c4df20de774e5c01623fcd71682

No game files, game binaries, saves, or generated game code distributed. GPL-3.0-only (see root LICENSE). No public release authorized.
