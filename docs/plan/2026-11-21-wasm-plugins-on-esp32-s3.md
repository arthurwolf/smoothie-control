# Wasm plugins running on the ESP32-S3 (plan)

Date: 2026-11-21. Status: not started. Written after an audit of the repo (nothing was run).

## Starting state (evidence)
- WAMR 2.4.4 interpreter, ABI, four SDK languages (C, C++, Rust, AssemblyScript) and the browser Worker host are qualified only on Linux x86-64 and Chrome (`docs/implementation/04-wasm-plugins.md:95,109`).
- S3 firmware builds WAMR in: 512 KiB PSRAM arena, 12 KiB guest task (`firmware/main/composition.cpp:421,733-736`, `firmware/docs/integration.md:54`). Physical startup constructs the plugin service without crashing (`docs/implementation/02-esp32-platform.md:191`). No guest has ever been loaded or run on the S3 or in QEMU.
- Plugin starts return `package_unavailable` until compiled packs carry module digests (`docs/implementation/02-esp32-platform.md:80`): Phase 4 of `docs/plan/2026-11-20-compiled-screens-plain-folders.md:715`, Task 4.8 unchecked.
- `allow_untrusted=false`, `hard_interrupt_available=false`: no digest allowlist provisioned, no way to stop a looping guest.
- C6 is unsupported (do nothing for it). Machine actuation is out of scope.

## Tasks (work the earliest unchecked; check off only after verification)
- [x] 1. (2026-11-21 done) Read `docs/emulator-guide.md`, `docs/esp32-debug-interface.md`, and the plugin start path (grep `package_unavailable`, `PluginStart`, `allow_untrusted`). Record the exact load route and what Phase 4 must supply.
- [ ] 2. (2026-11-21 code written in `plugin_start`, `firmware/main/composition.cpp`; compile + test pending) Provide the module-digest route: either finish the Phase 4 pieces plugins need, or a debug-only, runtime-opt-in load path (module from SD or flash, digest allowlist entry). Never enabled in normal builds.
- [ ] 3. Build a tiny guest (C SDK: draws a scene, handles one touch/button event, logs) via ni-build, with its SHA256.
- [ ] 4. Run it in QEMU on ni-vm (host tests with the `--machine` console case for any new command): loads, draws, receives input, retires cleanly. Screenshot read back.
- [ ] 5. Reserve the round S3 (`ilium resource reserve`, slug `round-screen-usb`), update via `firmware/tools/rescue_client.py`, run the same guest on hardware: load, draw, input, retire, reload. Capture screenshot and console log. Release the board.
- [ ] 6. Measure on the S3: arena use, guest-task stack high-water mark, touch-to-redraw latency, 100 load/retire cycles, an oversized module (rejected cleanly), allocation failure.
- [ ] 7. Hang protection: design and implement a way to recover from a guest that never returns (instruction budget or watchdog kill plus arena reset), prove it on device with a looping guest, and keep the rescue watchdog behaviour intact.
- [ ] 8. Plugin sound and machine-service requests: verify the denial path on device (no machine actuation). Real actuation stays unverified.
- [ ] 9. Docs and changelog: update `docs/implementation/04-wasm-plugins.md` and `docs/ui-manual/pages/plugins.md` limits, add `[Unreleased]` entries (or `changelog.d/` fragment if it exists), and the firmware size comparison against mainstream required by the project CLAUDE.md.

## Definition of done
A guest module built from the SDK is loaded by digest on the physical round ESP32-S3, draws a scene, handles touch input, retires and reloads cleanly; a looping guest is recovered without a manual reset; measurements from task 6 are recorded; every stage is marked verified or "unverified: reason"; host suites, target build and QEMU run pass; docs, changelog and size report are updated. Work stays on the branch rules in the global CLAUDE.md; no push or merge without the user's go.

## Notes
- 2026-11-21 Task 1 findings. Load route: core `PluginStart` -> `Application::plugin_start` (composition.cpp) -> `PluginLoad` -> `read_plugin` reads the module from the interface folder, hashes it and sets `trusted` only if `configuration_.trusted_plugins["<package_id>/<plugin_id>"] == sha256` and `allow_cooperative_trusted_plugins` is true (settings parsed in `firmware/components/sc_platform/system/configuration.cpp:101-136`) -> `plugins_` service -> WAMR (`allow_cooperative_trusted` set at composition.cpp:765). The only blocker was an unconditional `package_unavailable` refusal left by the removed revision pipeline; the old code needed a file inventory (digest, length) that plain folders lack.
- Task 2 decision: no Phase 4 dependency. `plugin_start` now resolves the plugin from the loaded interface's `PackageMetadata.plugins` (id, wasm_path, permissions, limits) and pins nothing before the read; trust is the allowlist digest of the bytes actually read. No debug-only path was needed.
- Guest build: `sdk/test/compile-guests.sh` (wasi-sdk 27 on ni-vm, whole-job only, needs `NI_BUILD_REMOTE_JOB`) builds `sdk/c/test/guest.c` to `.qualification/guests/c.wasm`. A smaller purpose-built guest is still needed for task 3.
