# Plan: Raspberry Pi (native Linux) host, target manifests, bootable image

Created 2026-11-21. Status: not started. This file is the index and the rules; the phases are separate files (the
50 KB / 1,000 line working-file limit applies).

| File | Phase | What it covers |
|---|---|---|
| `2026-11-21-pi-targets-01-phase0-verify-first.md` | P0 | Discovery tasks V1-V12. Each ends in a recorded decision; later phases cite them. |
| `2026-11-21-pi-targets-02-phaseA-targets-manifests.md` | A | Vocabulary, `targets/` manifests, generator, support table, boundary check. |
| `2026-11-21-pi-targets-03-phaseB-esp32-port-seams.md` | B | Behaviour-preserving refactor of the ESP32 platform layer so a second platform can implement the same ports. |
| `2026-11-21-pi-targets-04-phaseC-linux-host.md` | C | The `native` platform: Linux host executable (LVGL on DRM/KMS, headless and SDL backends, evdev input, plain-folder storage, WAMR plugins). |
| `2026-11-21-pi-targets-05-phaseD-machine-transports.md` | D | USB serial, header UART, HTTP and V2 WebSocket for the Linux host; fake Smoothieboard. |
| `2026-11-21-pi-targets-06-phaseE-verification.md` | E | Contract tests per port, end-to-end hardware-free tests, size and regression gates. |
| `2026-11-21-pi-targets-07-phaseF-pi-image.md` | F | Flashable Raspberry Pi image that boots into Smoothie Control. |
| `2026-11-21-pi-targets-08-phaseG-desktop-switch-and-deferred.md` | G, H | Exit to desktop and back; deferred work with start conditions; hardware acceptance checklist. |

## 0. Where the user's eight steps are

| User step | Phase files and tasks |
|---|---|
| 1 Glossary and manifests, generator, no viewport in the manifest | A1-A6, A8-A9 (vocabulary: section 2 here) |
| 2 Dependency-direction check | A7, E5 |
| 3 Capability registry | V6, A3, A5 |
| 4 Linux host (renderer seam, LVGL DRM/KMS, evdev, plain folders, WAMR, presets, aarch64) | V1-V5, B0-B12, C0-C11 |
| 5 Machine transports (USB serial, header UART, HTTP/WebSocket, one line per `ok`) | V7-V9, D1-D7 |
| 6 Contract tests per port, Pi hardware checks | E1-E6, G5 |
| 7 Pi image, boot service, read-only root, exit to desktop | V10-V12, F1-F8, G1-G4 |
| 8 Deferred | section H in the last phase file |

Findings file (created by the first Phase 0 task): `docs/plan/2026-11-21-pi-targets-findings.md`.
Phase B (the ESP32 port seams) is a larger refactor than the earlier recap said; it is the biggest risk and is gated by section 8.
Task IDs A1.., B0.., C0.., D1.., E1.., F1.., G1.. are phase tasks; facts and decisions are written FACT-n and DEC-n.

## 1. Goal

1. Run the existing Smoothie Control UI natively on a Raspberry Pi (official 7" Touch Display, Touch Display 2, other
   DRM/KMS displays), with the same C++ engine, machine service and plugin host that the ESP32 firmware uses.
2. Talk to a Smoothieboard over USB serial, over the Pi header UART, over HTTP and over the V2 WebSocket.
3. Ship a flashable image that boots straight into Smoothie Control, with a documented way to exit into a window
   manager and come back, defaulting to Smoothie Control at boot.
4. Organize targets (esp32-s3 boards, browser, electron, Pi) with a manifest per target, a generated support table and
   a mechanical dependency-direction check, so adding the next target is a manifest plus an adapter, not a search.

Non-goals: ESP32-C6 anything (project rule 2026-11-07: do not touch, do not add); Marlin/GRBL adapters; OTA, Wi-Fi
setup screens and macOS/Windows packaging (listed in phase G/H as deferred, with start conditions); new UI screens
beyond one "exit to desktop" action and one boot-mode setting; moving existing directories.

Anti-goals (the work has failed even if it compiles): the ESP32 firmware changes behaviour, grows more than the
budget in section 8, or a host test regresses; the Linux host forks the engine or special-cases a host inside
`native/core`; the manifest carries display size or shape; any unverified hardware behaviour is reported as verified.

## 2. Vocabulary (use these words exactly; the repo currently overloads "target")

- **Platform**: how the engine runs and paints. Values: `esp32-idf` (native C++ in ESP-IDF, LVGL paints), `web`
  (engine as Wasm, DOM paints), `native` (native C++ on Linux, LVGL paints). Electron is the `web` platform inside a
  shell; the Pi is the `native` platform.
- **Device**: hardware-specific support only: display controller driver, touch controller, GPIO/pin map, partition
  table. A device has NO display size or shape. (The viewport comes from the display at run time on every platform;
  on ESP32 today it comes from the board profile, `composition.cpp:655`, which is device data, not target data.)
- **Distribution**: the shipped artifact: ESP32 firmware image, web bundle, Electron app (AppImage/deb now, dmg/exe
  later), Pi `.img`.
- **Target**: one named platform + device + distribution combination, defined by exactly one manifest in `targets/`.
- **Viewport key**: what `firmware/tools/list_targets.py` and the compiled-screens plan call a "target"
  (`round-360`, `rect-800x480`, function `target_key`). Documentation and new code say "viewport key". Existing code
  and the other agent's in-progress plan are NOT renamed by this work (see rule R9).

## 3. Verified facts (2026-11-21; re-verify before relying on a line number, other agents edit these files)

Repository (all paths relative to `/home/arthur/dev/smoothieware/smoothie-control`):

- FACT-1. One engine: `native/core` compiled natively for ESP32 and to Wasm for browser/desktop (`documentation/engine.md`).
  The engine outputs a `RenderFrame`; hosts only paint. `MeasurementPort` is the only host service the engine calls.
- FACT-2. `native/machine` (`sc_machine`) and `firmware/components/sc_plugins` are portable C++17. `sc_machine/README.md`:
  "No ESP-IDF, UART, HTTP, WebSocket, display or filesystem driver is imported here." V1 over HTTP/WebSocket is
  unsupported; V2 HTTP-origin config opens WebSocket `/command` (machine_config.cpp:28-30). A V1 board is therefore
  reachable only by serial in the current code.
- FACT-3. `sc_plugins` needs `WAMR_ROOT` pinned to WAMR 2.4.4 and a platform port; interpreter only, no AOT/JIT, no WASI
  (`firmware/components/sc_plugins/CMakeLists.txt`).
- FACT-4. `firmware/main/composition.cpp` is 3,052 lines and holds `class Application` (members in
  `firmware/main/composition.hpp:71-121`: `Board, Diagnostics, Volume, Settings, Network, AssetCache, Renderer, Power,
  Inputs, Audio, FirmwareUpdate, WifiStartupRetry`, `std::unique_ptr<Transport>`). 120 lines of it match
  ESP/FreeRTOS/`CONFIG_` patterns. Direct ESP calls are dominated by four families: `esp_timer_get_time` (20),
  `xTaskGetCurrentTaskHandle` (10), `heap_caps_*` (18), `vTaskDelay` (4); plus single uses of `esp_restart`,
  `esp_reset_reason`, `esp_ota_*`, `esp_app_get_description`, `esp_vfs_fat_info`, `xTaskNotifyGive`,
  `xTaskGetStackHighWaterMark`. About 60 `CONFIG_SC_*` uses (`BOARD_EMULATED` 11, `USB_COMPOSITE` 9, `DEBUG_USB` 4,
  `S3_USB_LOCAL_ONLY` 4, size/limit constants, `DIAG_*`).
- FACT-5. The coupling is mostly through the platform class headers, not through `composition.cpp`: `renderer.hpp`
  includes `lvgl.h`, `esp_lcd_*`, `freertos/*`; `transport.hpp` has `uart_port_t`, `esp_http_client_handle_t`,
  `esp_websocket_client_handle_t`, `QueueHandle_t` members; `storage.hpp` has `nvs_handle_t` (`Settings`) and
  `sdmmc_card_t*` (`Volume`); `input.hpp` has `i2c_master_dev_handle_t`, `esp_adc`, `freertos/queue.h`;
  `executor.hpp` has `TaskHandle_t`, `SemaphoreHandle_t`; `configuration.hpp` includes `<sdkconfig.h>`.
  Of 94 files in `firmware/components/sc_platform/include/sc_platform/`, roughly 60 contain no ESP/FreeRTOS/`CONFIG_`
  token (including `content_files.hpp`, `interface_catalogue.hpp`, `mtp_responder.hpp`, `screen_edit.hpp`,
  `settings_store.hpp`, `text_layout.hpp`, `entry_model.hpp`, `endpoint.hpp`, `button_gesture.hpp`, `online.hpp`);
  37 of 55 `.cpp` files under `sc_platform` contain at least one. The portable ones already compile on x86 in
  `firmware/tests/host/run.sh` against fake headers in `firmware/tests/host/include` (about 25 fake ESP headers) and
  `*_fakes` folders.
- FACT-6. The renderer paints through LVGL 9.2.2 (`firmware/components/sc_platform/idf_component.yml:3`:
  `lvgl/lvgl: "==9.2.2"`). `render.cpp` (877 lines) is LVGL drawing; `panel.cpp`, `present.cpp`, `raster.cpp`,
  `sh8601.cpp`, `axs15231b.c` are panel/flush/RGB565 specifics (`raster.cpp` converts decoded images to
  `RGB565` / `RGB565A8`).
- FACT-7. LVGL v9.2.2 has Linux drivers (fetched 2026-11-21): `src/drivers/display/drm/lv_linux_drm.{c,h}`
  (`lv_linux_drm_create()`, `lv_linux_drm_set_file(disp, file, connector_id)`; pixel format fixed at compile time by
  `LV_COLOR_DEPTH`: 32 selects `DRM_FORMAT_XRGB8888`, 16 selects `DRM_FORMAT_RGB565`, nothing else; needs libdrm
  headers `xf86drm.h`, `xf86drmMode.h`, `drm_fourcc.h`; needs dumb-buffer capability and atomic modesetting),
  `src/drivers/evdev/lv_evdev.{c,h}` (pointer and keypad only), `src/drivers/display/fb/`, `src/drivers/sdl/`,
  `src/drivers/wayland/`. Config switches `LV_USE_LINUX_DRM`, `LV_USE_EVDEV`, `LV_USE_LINUX_FBDEV`, `LV_USE_SDL`,
  `LV_USE_WAYLAND` default 0. The DRM driver has no EGL option and no rotation property support.
- FACT-8. Input does not go through LVGL indev: `Inputs` (input.hpp) delivers the engine's own `InputEvent` through an
  `InputSink` (touch via I2C controller with `TouchCalibration`, buttons with `ButtonConfig`, `EncoderConfig`,
  `JoystickConfig`). The Linux host therefore needs its own evdev reader (touch absolute axes, key buttons, relative
  encoder), not `lv_evdev`.
- FACT-9. Runtime capabilities already exist as `std::map<std::string,bool>` in `RuntimeConfig`
  (`composition.cpp:661`: keys `display`, `input_back`, `touch`, `audio`, `storage`), `MachineProfile.capabilities`,
  `PluginConfig.capability_policy` (keys include `scene`, `navigation`), `PackageMetadata.required_capabilities`.
  The browser `CapabilityInventory` (`packages/browser-platform/src/platform/capability_inventory.ts`) describes
  browser APIs only. There is no single host-capability contract.
- FACT-10. `serial_electrically_confirmed` (`HostConfiguration`, `configuration.hpp`) is passed to `Transport`
  (`composition.cpp:730-732`); the ESP UART path refuses to open unless it is true and pins and baud (>= 1200) are set
  (`transport.cpp:107`). `machine_config.cpp:63` requires an explicit baud in 1..4,000,000 for serial profiles.
- FACT-11. `sc_machine` matches acknowledgements `ok` / `ok ...` (`response_assembler.cpp:27`) and runs one active
  operation at a time (`CommandArbiter`, `command_arbiter.cpp`). Whether the commands of one operation are sent one
  line per `ok` is NOT established (V8).
- FACT-12. Content: the compiled-screens plan (`docs/plan/2026-11-20-compiled-screens-plain-folders.md`) defines plain
  folders `data/screens/src/<folder>/`, packs per viewport key at `data/screens/compiled/<viewport-key>/...`
  (assumption A2, section 3.1), `target_key(const Viewport&)` in `native/core`. Phases 1, 3 and 7 are implemented and
  unverified/uncommitted per its log; Phase 4 (device loads packs, compile on miss) is not done. Until Phase 4 the
  runtime decodes YAML.
- FACT-13. Debug/test channel: the ESP firmware has a framed debug protocol (`debug_protocol.hpp`, `debug.cpp`) and
  `firmware/tools/debug_client.py` already accepts `tcp:HOST:PORT` (used for QEMU UART1). A Linux host can expose the
  same protocol on a loopback TCP port or Unix socket and reuse the client for screenshots and input injection.
- FACT-14. Build host: `ni-vm` is x86_64, Ubuntu 26.04, 46 cores. `ni-build arm` is the whole-job shell route used for
  Emscripten and host suites (`documentation/engine.md`). No aarch64 cross compiler, `cmake` or `ninja` was found on
  the non-interactive `PATH` of ni-vm on 2026-11-21 (V3 re-checks).
- FACT-15. Test entry points: `python3 firmware/tools/remote_validate.py {host|target|qemu|emulate|network} --task-dir
  ABS_MARKED_SCRATCH_DIR [--suite NAME] [--confirmed-board-profile ID]`; `python3
  native/core/qualification/run_remote.py --out OUT [--sanitize] [--check-types] [--check-native]`; `bun test
  packages/core/src/test`; `bun run test:browser`. Confirmed ESP32-S3 board profile ids: `waveshare-original-touch-185`,
  `elecrow-crowpanel-advance-50`, `waveshare-349-bar`, `waveshare-241-amoled`.
- FACT-16. Raspberry Pi displays (sources in the chat that produced this plan): Touch Display 2 (7") is 720x1280 portrait,
  DSI, 5-point capacitive touch (reported Goodix GT911), powered from the GPIO header; the original 7" display is
  800x480 DSI and on a Pi 5 needs a 22-to-15-way cable. Which kernel touch driver a current Pi 5 loads was not
  confirmed (V10).
- FACT-17. `rpi-image-gen` (https://github.com/raspberrypi/rpi-image-gen, BSD-3-Clause, "under active development"):
  YAML config and layers, shell customize hooks (`customize90-name`), examples `webkiosk` (A/B layout, systemd kiosk
  service), `slim`, `ota`, `signed_ota`, `splash-screen`, `custom_layers`; build `./rpi-image-gen build -S
  <assets dir> -c <config.yaml>`; "does not require root privileges" but the build "needs CAP_SYS_ADMIN or
  equivalent"; cross-building on amd64 Debian/Ubuntu is "not officially supported" but "works well" with
  `binfmt-support qemu-user-static`; needs >= 2 GB RAM tmpfs and >= 4 GB disk; "all features are available only on
  RPi4 or later". Read-only root, separate data partition and Zero 2 support were NOT found (V11).
- FACT-18. Smoothieware serial facts (https://smoothieware.org/uart): the hardware UART is 3.3 V TTL, tolerates at most
  5 V on inputs, has no flow control ("ping-pong": one G-code line per `ok`); baud is set in the board config (115200
  and 250000 appear in docs); the auxiliary UART command console is described as V2. The physical header pinout of the
  V1/V2 debug UART was NOT found (V9).

Not verified anywhere in this plan (stay "unverified" in every report until a task proves them): any Raspberry Pi
hardware behaviour (display bring-up, touch, UART, boot time, power), `rpi-image-gen` on ni-vm, aarch64 cross
compilation, ESP32 size/behaviour after Phase B, WAMR AOT, any boot-time number.

## 4. Decisions (made autonomously per the autonomy contract; change them only by editing this table with a reason)

| ID | Decision | Reason | Gate that can reverse it |
|---|---|---|---|
| DEC-1 | Port the ESP32 platform layer behind explicit ports, per class, with ESP-free public headers (abstract interface for coarse services, private implementation for value-like/hot classes); the Linux host compiles the SAME `Application` (`firmware/main/composition.cpp`) with Linux adapters. | One orchestrator, no 3,000-line fork; ESP coupling is concentrated in class headers (FACT-4, FACT-5). | V1 result and the Phase B stop rule (section 8). Fallback M3: a separate Linux `Application` reusing the ~60 portable headers. |
| DEC-2 | `CONFIG_SC_*` macros keep working on Linux through a hand-written `native/linux/sdkconfig.h`; no `#if` rewrite in `composition.cpp`. | `sdkconfig.h` is already the mechanism; zero ESP change. | V1. |
| DEC-3 | The Linux build runs LVGL with `LV_COLOR_DEPTH=32` (XRGB8888). Code that assumes RGB565 is made depth-aware in Phase B (renderer split), not by hard-coding 32. | XRGB8888 is the universally available KMS format; RGB565 plane support on Pi is unverified (FACT-7). | V5 and physical check. |
| DEC-4 | Own evdev reader producing `InputEvent`; `lv_evdev` is not used. | FACT-8. | none |
| DEC-5 | WAMR interpreter-only on Linux first (parity with ESP32); AOT is deferred. | Parity and size; AOT is an optimisation. | H-list |
| DEC-6 | Machine transports on Linux are written in the Linux host (termios serial, plain TCP HTTP/1.1 client, own RFC 6455 WebSocket client, no TLS, no new third-party dependency); the shared event semantics come from a transport contract extracted in V7. | The V2 board speaks plain `ws://`; no dependency to vendor. | V7 |
| DEC-7 | Content on Linux: same folder layout as the SD card, rooted at `/var/lib/smoothie-control/content`; YAML decode until Phase 4 of the compiled-screens plan lands, then the pack ladder with the runtime viewport key. | FACT-12. | none |
| DEC-8 | Viewport on Linux is read from the display (DRM mode size, optional configured rotation) at start-up and on mode change; shape `rect` unless configured `round`. No geometry in manifests. | User requirement. | none |
| DEC-9 | Image tool: `rpi-image-gen`; read-only root + writable data partition; boot default is Smoothie Control; exit uses systemd `Conflicts=` between `smoothie-control.service` and `desktop.service`. | FACT-17, standard systemd pattern. | V11/V12 |
| DEC-10 | Supported Pi models in scope: Pi 4, Pi 5 (first-class); Pi Zero 2 W best effort and unverified. | FACT-17: "all features ... RPi4 or later". | none |
| DEC-11 | Targets: `targets/<id>.yaml` + JSON Schema + generator `tools/targets/targets.py`; capabilities are a closed registry; manifests state static support only. Runtime detection stays in code. No new runtime capability contract in this plan. | FACT-9; avoids a contract change across TS and C++. | A3 |
| DEC-12 | Service user `smoothie` (no login), groups `video render input dialout`; data `/var/lib/smoothie-control`, config `/etc/smoothie-control/host.yaml`, runtime `/run/smoothie-control`. | Least privilege for an appliance. | none |

## 5. Phase graph and parallelism

```
P0 (V1..V12) ──┬─> A (manifests, boundary check)           independent of B/C; can start immediately
               ├─> B (ESP32 port seams) ──> C (Linux host) ──> D (transports) ──> E (tests/gates) ──> F (image) ──> G
               └─> D3-D5 library work (serial/TCP/WS classes + fake Smoothie) may start after task B4 defines TransportPort
H (deferred) starts only on its listed condition.
```

Assign disjoint file ownership when running agents in parallel: A owns `targets/`, `tools/targets/`,
`documentation/targets.md`; B owns edits under `firmware/components/sc_platform/**` and `firmware/main/**`;
C and D own `native/linux/**`; F owns `native/linux/image/**`.

## 6. Hardware-free verification ladder (no Raspberry Pi is in the Ilium resource list)

| Level | What | Where it runs | Proves |
|---|---|---|---|
| L0 | Schema, manifest, boundary and generated-doc checks (Python) | local, no compiler | structure rules |
| L1 | Sanitized unit/contract tests (ASan+UBSan) | `ni-build arm` job on ni-vm | adapter logic, parsers, transports against doubles |
| L2 | Headless end-to-end: Linux host binary + headless presenter (PNG/PPM dump) + FIFO-fed evdev events + fake Smoothieboard (pty and WS) + debug socket | one `ni-build arm` job script | app boots, screens render non-blank at several viewports, input navigates, serial and WS round trips |
| L3 | aarch64 build artifact runs under `qemu-user` (only if V3/V11 show binfmt is available) | ni-vm or image host | aarch64-specific build/ABI problems |
| L4 | Image audit: file list, unit files (`systemd-analyze verify` in a qemu-user chroot or by static lint), partition table, read-only mounts, service ordering | image build host | image content, not hardware boot |
| L5 | Physical: flash, display, touch, serial, boot time, exit/return | user-only | everything hardware. Reported "unverified" until done |

Every report states the highest level reached per task. A physical claim at L0-L4 is a failure of the report.

## 7. User-only steps (batched; ask once, at the end of the phase that needs them, with selectable answers)

1. Provide a Raspberry Pi (4 or 5), an official display (Touch Display 2 and/or the original 7"), the right DSI cable,
   an SD card and power; add it to the Ilium resource list if it is to be shared.
2. Flash the image (Raspberry Pi Imager, "Use custom") and run the L5 checklist (phase G file).
3. Wire the header UART to a Smoothieboard (pin list in phase D) once V9 gives the board-side pinout.
4. Authorize any `sudo`/package install on ni-vm that phase 0 shows is needed (aarch64 sysroot, cmake, ninja, qemu).
5. Authorize branch, commit, push and merge (rule R3).

## 8. Gates, budgets, stop rules

- Behaviour-preserving gate for every Phase B task: all of (a) `remote_validate.py host --suite all` passes (32 suites
  at last log, `docs/plan/2026-11-20-compiled-screens-plain-folders.md` log), (b) a firmware `target` build passes for
  every confirmed board profile (FACT-15) and `qemu`/`emulate` boots the emulated board to the first frame, (c) flash and
  internal-RAM totals before and after are recorded (receipt size output).
- Size budget (assumption, adjust with a reason): Phase B in total may add at most 8 KiB flash and 1 KiB internal RAM
  on any confirmed board; virtual dispatch is allowed only on cold paths (not per pixel, not per input sample).
- Stop rule: if after tasks B1-B4 the budget is exceeded, or more than two existing host suites need their
  expectations changed, stop Phase B, record the measurements in the status log and switch to decision DEC-1's fallback
  (separate Linux `Application`, documented by a new plan file). Do not push through.
- Wasm: no change to `native/core` or `native/wasm` is planned. If one becomes necessary, rebuild through ni-build and
  commit regenerated `packages/core/generated/engine.*` per `CLAUDE.md`.

## 9. Rules block for every implementer (copy into each task prompt)

- R1. Compilation, build scripts, linking and tests run only on ni-vm through `ni-build` (`ni-build arm --root "$PWD"
  --include <dirs> --out "$OUT" -- bash <script>`, see `documentation/engine.md`). Read
  `~/.claude/docs/ni-build-rules.md` and `~/.claude/docs/scratch-disks.md` first. Scratch under
  `/media/arthur/build/smoothie-control-<task>/` (mark it as the guide says; verify the disk is mounted). Never run a
  local compiler. Python and shell tooling that does not compile may run locally.
- R2. Other agents edit the same files. Read right before editing; edit around their hunks; never revert, stash, reset
  or overwrite them. A failure in code you did not write: fix the minimal breakage if clearly a bug, or verify on an
  isolated `git archive` of HEAD; report.
- R3. No state-changing or remote Git in the main checkout (`/home/arthur/dev/smoothieware/smoothie-control`): no
  commit, branch, stage, stash, push, fetch. Leave changes in the working tree. If the user authorizes a branch or
  worktree, work there freely. Do not create worktrees on your own.
- R4. Every user-visible change adds an `[Unreleased]` entry (Added/Changed/Fixed) to `CHANGELOG.md` in the same
  change (this repo has no `changelog.d/`).
- R5. Public documentation goes in `documentation/` (committed with the project) and is linked from `README.md`
  following `~/.claude/docs/readme-file-guide.md`. Internal notes stay in `docs/`.
- R6. Every new console command works with `--machine` (compact `OK key=value` / `ERR code`): implement it in
  `ShellText::execute_machine` and add a case to the `--machine` block of `firmware/tests/host/sd_shell.test.cpp`.
- R7. Scripts you write take defined flags and print JSONL on stdout (one object per line with `type`, output paths as
  fields).
- R8. ESP32-C6: do not touch (no files deleted, nothing added, nothing verified).
- R9. Do not edit `firmware/tools/list_targets.py`, `tools/screen-compiler/**`, or the compiled-screens plan
  (another agent's uncommitted work). Reference them; coordinate the "viewport key" rename by adding a note to this
  plan's status log only.
- R10. No directory moves. New code goes in new directories (`targets/`, `tools/targets/`, `native/linux/`); shared
  sources are compiled from their existing paths.
- R11. Do not use flows that need physical hardware without custody: S3/C6 boards are shared; this plan does not need
  them (host tests and QEMU only). If a task seems to, stop and re-read the task.
- R12. Never lower a gate: a failing test, size gate or check is fixed at the cause. If a gate cannot run, repair the
  route; if it still cannot, run the nearest check, mark the stage "unverified: reason" and continue.
- R13. Long jobs (>= 3 minutes) inside an Ilium pane use an `ilium progress` monitor; read
  `~/.claude/docs/goal-monitor-details.md` and `~/.claude/docs/progress-probes.md` first. Do not poll.
- R14. Task template used in the phase files: Depends on / Files / Verified context / Steps / Verify (command and expected
  result) / Done when / If it fails. A task is done only when its Verify passes and its status line in section 11 is
  updated. Work exactly one task at a time per agent; check off only after verification. Every task also ends with the default "If it fails": read the full error, fix the cause, rerun; never lower a gate; if the cause is outside the task (another phase's code), fix the minimal part, log it, continue; if the route is unavailable, repair it or mark "unverified: reason".
- R15. Add the first checklist line of this plan to `docs/TODO.md` (pointer to this index) when starting; keep the
  checklist in section 10 as the working list (`docs/TODO.md` over 50 KB must not be read whole; use `rg -n`).

## 10. Checklist (check off only after the task's Verify passed; record the receipt id in section 11)

- [ ] P0: V1 V2 V3 V4 V5 V6 V7 V8 V9 V10 V11 V12
- [ ] A: A1 A2 A3 A4 A5 A6 A7 A8 A9
- [ ] B: B0 B1 B2 B3 B4 B5 B6 B7 B8 B9 B10 B11 B12
- [ ] C: C0 C1 C2 C3 C4 C5 C6 C7 C8 C9 C10 C11
- [ ] D: D1 D2 D3 D4 D5 D6 D7
- [ ] E: E1 E2 E3 E4 E5 E6
- [ ] F: F1 F2 F3 F4 F5 F6 F7 F8
- [ ] G: G1 G2 G3 G4 G5; H items: start conditions only

## 11. Status log (append one line per finished or blocked task: date, task id, level reached (L0-L5), receipt ids, deviations)

(empty)
