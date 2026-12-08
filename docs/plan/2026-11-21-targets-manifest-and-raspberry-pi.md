# Plan: target manifests, and a native Linux host for Raspberry Pi (2026-11-21)

Status: plan only. Nothing in this file has been implemented, built or run. Every timing, memory and boot-time figure
is an estimate, not a measurement. Items marked VERIFY rest on recollection or incomplete sources and must be
checked before use.

## 1. Goal

1. Add Raspberry Pi as a first-class platform: a native C++ host (`native`) that runs the one shared engine, paints
   with LVGL straight onto the display (DRM/KMS, no browser, no compositor), talks to a Smoothieboard over USB serial,
   header UART, HTTP/WebSocket, and ships as a flashable image that boots directly into Smoothie Control.
2. Give the growing set of targets (esp32-s3, browser, electron, Raspberry Pi) one official vocabulary, one manifest
   per target, and mechanical checks, so adding a target is a documented, uniform act.

Non-goals: no change to the engine's behaviour; no new feature in the ESP32 firmware; nothing for the ESP32-C6
(unsupported since 2026-11-07); no directory moves of `firmware/`, `packages/` or `desktop/`; no over-the-air update
system (section 9); no Marlin/GRBL work; no machine actuation as part of testing.

Anti-goals (failure even if it "works"): a third painter with diverging behaviour; platform conditionals inside
`native/core`; display geometry baked into a target; a Pi image that corrupts on power loss.

## 2. Evidence from the repository (read 2026-11-20)

- One C++ engine, `native/core`. ESP32 compiles it natively; browser, desktop and editor load it as Wasm through
  `packages/core` (`documentation/engine.md`, `CLAUDE.md` architecture rule). The engine outputs a `RenderFrame` of
  rectangles; hosts only paint.
- Two painters exist: LVGL 9.2 on ESP32 (`firmware/components/sc_platform/display/render.cpp`, 877 lines;
  `renderer.hpp` includes `lvgl.h`, `esp_lcd_*` and FreeRTOS headers) and DOM elements in the browser
  (`packages/browser-platform/src/render/scene_renderer.ts`).
- `sc_machine` (`firmware/components/sc_machine`) is portable C++17: no ESP-IDF, UART, HTTP, WebSocket, display or
  filesystem driver. The contracts define `TransportConfig::Kind { serial, http, websocket }` with `baud_rate` and
  `port_id` (`contracts/native/include/smoothie_control/contracts.hpp:94`); `machine_config.cpp:63` validates serial.
- `sc_machine/README.md`: V2 over HTTP opens the WebSocket `/command`; "V1 HTTP/WebSocket and unknown-generation wire
  operations are unsupported". So serial is the only supported route for a V1 board.
- `sc_plugins` runs WAMR 2.4.4, interpreter only (`firmware/components/sc_plugins/CMakeLists.txt`), and "needs a
  platform port".
- ESP-specific code lives in `firmware/components/sc_platform` (display, input, storage, transport, audio, system) and
  the composition root `firmware/main/composition.cpp`. The ESP32 serial path is `transport.hpp` using
  `driver/uart.h`. The browser serial path is `packages/browser-platform/src/transport/serial_transport.ts` (Web
  Serial).
- The machine service and the plugin host exist twice: C++ (`sc_machine`, `sc_plugins`) and TypeScript
  (`packages/machine`, `packages/plugins`).
- The word "target" is already used for three things: the screen compiler's viewport key (`round-360`,
  `rect-800x480`; `firmware/tools/list_targets.py`, `tools/screen-compiler/targets.txt`, plan
  `2026-11-20-compiled-screens-plain-folders.md`), the ESP32 build route (`remote_validate.py target`), and the
  intended meaning (platform). `list_targets.py` derives its list by regex over `profiles.cpp`.
- Existing support for an 800x480 board (CrowPanel 5-inch, `sdkconfig.crowpanel-advance-50.defaults`) suggests the
  original 7" Pi display needs little or no new content. VERIFY the CrowPanel's actual panel size.
- Desktop is Electron around the web app (`desktop/`), reaching serial through Web Serial.

## 3. Hardware facts (web research 2026-11-20)

- Raspberry Pi Touch Display 2 (7"): 720x1280 portrait, DSI, 5-point capacitive touch, powered from the GPIO header
  (https://raspberrypi.com/documentation/accessories/touch-display-2.html). Touch controller reported as Goodix GT911
  (Microchip docs; VERIFY on a real unit).
- Original 7" Touch Display: 800x480, DSI. Pi 5 needs a 22-way to 15-way cable
  (https://www.raspberrypi.com/documentation/accessories/display.html). Which kernel touch driver a current Pi 5
  loads is UNCONFIRMED: check `dmesg`.
- Pi Zero uses a different DSI connector and needs an adapter (reported by Adafruit). VERIFY.
- Smoothieboard UART: 3.3 V TTL, 5 V tolerant inputs, no flow control (send one line, wait for `ok`)
  (https://smoothieware.org/uart). Physical header pinout for V1 and V2: NOT FOUND, VERIFY from board docs. The
  auxiliary UART command console is documented as V2-only: VERIFY what V1 offers.
- Image tooling: `rpi-image-gen`, Raspberry Pi's official generator, BSD-3-Clause, with kiosk examples, actively
  developed (https://www.raspberrypi.com/news/introducing-rpi-image-gen-build-highly-customised-raspberry-pi-software-images/,
  https://www.github.com/raspberrypi/rpi-image-gen). Raspberry Pi OS has moved to labwc as its Wayland compositor
  (https://www.tomshardware.com/uk/raspberry-pi/how-to-unlock-the-new-labwc-wayland-compositor-in-raspberry-pi-os).

## 4. Vocabulary (decision, to be written into `documentation/` as the glossary)

| Term | Meaning | Values |
|---|---|---|
| Platform | How the engine runs and paints | `esp32-idf`, `web`, `native` |
| Device | Hardware-specific support only: display driver, input hardware, pins, partition table. Never a size or shape. | ESP32 board profiles; `pi-dsi`, `pi-hdmi`; `any` for browser/electron |
| Distribution | The shipped artifact | ESP32 image; web bundle; Electron AppImage/deb (later dmg/exe); Pi `.img` |
| Target | One named platform + device + distribution, defined by one manifest | `esp32-s3-waveshare-185`, `browser`, `electron-linux`, `pi` |
| Viewport key | Layout shape of a compiled screen pack (today's `round-360`, `rect-WxH`) | Runtime property, not a target |

Decisions:
- Viewport size and shape are read at run time on every platform (DRM mode on Pi, window size in browser and
  Electron, panel profile on ESP32). Manifests carry no display geometry and never constrain it.
- Electron is the `web` platform inside a shell. macOS and Windows are future distributions, not platforms.
- The Pi image is the `native` platform plus a distribution recipe.
- The screen compiler's "target" is renamed "viewport key" in docs and tooling. `docs/plan/2026-11-20-*` has
  uncommitted edits by another agent, so the rename is coordinated, not applied blindly here.

## 5. Target manifests

Location: `targets/<id>.yaml` (new top-level folder), plus `targets/schema.json`, plus generator
`tools/targets/targets.py` (Python, same convention as `firmware/tools/list_targets.py`; stdout JSONL with a `type`
field per the agent-command rule).

Fields:

```yaml
id: pi                          # unique, kebab-case
title: Raspberry Pi (DSI or HDMI display)
platform: native                # esp32-idf | web | native
device: pi-dsi                  # device profile id or "any"
distribution: pi-image          # artifact kind
capabilities:                   # what the platform can do; shared vocabulary, see section 6
  serial_usb: true
  serial_uart: true
  http: true
  websocket: true
  plugins: wamr
  audio: optional
  storage: posix-folders
  inputs: [touch, evdev-encoder, evdev-buttons]
build:
  route: ni-build               # how it is compiled
  preset: linux-aarch64-pi      # CMake preset, where applicable
  artifact: pi.img
qualification:                  # honest status, one entry per claim, never a bare "ok"
  engine_parity: unverified
  hardware: unverified
```

Rules: no `width`/`height`/`shape`/`round` anywhere; unknown keys are errors; every `qualification` value is one of
`unverified`, `host-tested`, `hardware-tested` with a pointer to the receipt or doc.

Generator outputs: (a) validation of every manifest against the schema, (b) the build matrix, (c)
`documentation/targets.md`, a platform x capability x qualification table, regenerated and checked for staleness
with a `--check` mode like `components:check`, (d) ESP32 board list used by `list_targets.py` later. Step 1 keeps
`profiles.cpp` as the ESP32 board source and only records ESP32 boards in manifests; moving the board source of
truth into manifests is a separate, optional follow-up.

## 6. Capability contract

Today `packages/browser-platform/src/platform/capability_inventory.ts` and C++ `sc_machine/src/capabilities.cpp`
describe capabilities separately. Define one host-capability schema under `contracts/schema/` and generate
TypeScript and C++ views, mirroring `contracts/components/build.ts`. Manifests reference the same vocabulary.
Runtime code and content query capabilities (for example "serial unavailable") instead of platform macros.

## 7. Dependency rule check

New check script (Python or bun, run in the qualification suite): fails when anything under `native/core`,
`native/machine`, `native/plugins` or `contracts/` includes a platform header (`esp_`, `freertos/`, `lvgl.h`,
`driver/`, DRM/evdev/termios headers), or tests a platform macro (`ESP_PLATFORM`, `CONFIG_SC_*`, `__linux__`).
Each platform owns exactly one adapter folder and one composition root. Existing violations found by the first run
are listed and either fixed or recorded with an expiry, never silently allow-listed.

## 8. Linux host (`native` platform)

Layout (new): `native/host-linux/` for the host program, or `platforms/native/` if the manifest work settles on
that; decide when step 1 lands. Contents: composition root, display backends, input, storage, transport, audio.

### 8.1 Renderer seam
- Split `renderer.hpp` so LVGL painting logic is independent of `esp_lcd_*`, FreeRTOS and `sdkconfig.h`.
  ESP32 keeps an adapter supplying the panel flush and task primitives; Linux supplies a DRM/KMS flush. The painting
  code (`render.cpp`, `raster.cpp`, `draw_extensions.cpp`) must produce identical frames for identical
  `RenderFrame`s on both platforms.
- Gate: ESP32 build and existing display host tests (`firmware/tests/host/display.test.cpp` and neighbours) pass
  unchanged; byte-compare frames from the ESP32 emulator route before and after the split.
- Backends: DRM/KMS (production), SDL window (development on workstations and a later route to macOS/Windows). VERIFY
  which LVGL 9.2 Linux drivers (DRM, evdev, SDL, Wayland) are available and mature in the pinned version.
- Pi 4/5 draws in software at these resolutions; measure frame time at 720x1280 before deciding on GPU paths.
- Rotation: the Touch Display 2 is portrait natively. The engine adapts layouts to the viewport, so portrait is a
  viewport value. Whether to rotate at presentation (KMS plane rotation or LVGL software rotation) is a user-facing
  setting decided after measuring.

### 8.2 Input
- Touch through evdev. Encoders and buttons through kernel overlays that present them as evdev devices
  (`rotary-encoder`, `gpio-key`); VERIFY names and options on current Raspberry Pi OS kernels. This avoids bespoke
  GPIO code. Map events into the engine's existing input contract exactly as the ESP32 input adapter does.

### 8.3 Storage
- A `Volume` implementation over a plain directory (content root), mirroring the SD-relative path rules. The
  ESP32-specific compiled-screen cache, MTP and interface-flash paths are not ported; revisit if the compiled
  screens plan makes the cache a shared engine feature.

### 8.4 Plugins
- WAMR port for Linux/aarch64. Decide AOT versus interpreter (the ESP32 policy is interpreter only). AOT needs a
  signed or trusted compile step; record the decision and the capability policy in the ABI doc.

### 8.5 Machine transports
Add Linux implementations of the existing transport port (the same role as `transport.hpp` on ESP32):
- USB serial: open with `termios`, raw mode, configured baud (ignored by CDC-ACM but kept), exclusive lock, `poll`
  based reads and writes, stable path via `/dev/serial/by-id/*`, never a bare `ttyACM` number, reconnect after
  unplug and re-enumeration, `dialout` group (or udev rule) in the image.
- Header UART: 3.3 V, TX/RX crossed, common ground, no flow control. Image configuration frees the UART from the
  login console and enables it (Pi boot config; device name differs between Pi models; VERIFY for Pi 4, Pi 5 and
  Zero 2). Must honour one-line-then-`ok` pacing: verify in `sc_machine` that its command arbiter does this for
  serial, and add a test if not.
- HTTP and V2 WebSocket (`/command`): a small client (libcurl or a minimal socket implementation); decide by
  binary-size and dependency review in the image.
- Machine authorization and capability rules are unchanged: panel machine commands stay behind existing
  authorization; no machine actuation in automated tests (use the Smoothieware emulator or recorded transcripts such
  as `firmware/tests/network-transcript.test.py`).

## 9. Distribution: the Pi image

Tool: `rpi-image-gen` on a Debian Trixie base. Fallback: Buildroot (smaller and faster, more maintenance). Revisit
only if measured boot time or size is unacceptable.

Image contents:
- Kernel, firmware and DSI/touch drivers from the Raspberry Pi kernel; device-tree overlays for the supported
  displays and for header UART; no desktop in the default boot path.
- `/usr/bin/smoothie-control` (aarch64, built through ni-build) and default content.
- `smoothie-control.service` (boot default) with restart policy; runs as a dedicated user in `video`, `render`,
  `input`, `dialout` groups (VERIFY exact groups needed for DRM master without a seat manager, or use libseat).
- `desktop.service` (labwc), `Conflicts=` with `smoothie-control.service`, started only on request.
- Read-only root filesystem (overlay or squashfs) with a separate writable partition for settings and content, so a
  power cut cannot corrupt the system. Acceptance: pull power 20 times during writes, image still boots and content
  partition passes a filesystem check.
- Quiet boot (no kernel console on the panel) and a splash.
- Imager-compatible output (`.img`, flashable with Raspberry Pi Imager "Use custom").

Exit-to-desktop design:
- The UI action "Exit to desktop" asks systemd to start `desktop.service` (narrow polkit or sudoers rule limited to
  that unit), which stops Smoothie Control and releases the display. The desktop gets a "Return to Smoothie Control"
  launcher that starts the main service. A setting chooses the boot default. Smoothie Control also supports a
  windowed mode under a compositor for development.

Build route: image assembly needs root, loop devices and mounts. Rules require compilation to run as whole jobs on
ni-vm through ni-build. Step 7 starts by testing whether ni-vm can assemble an image; if not, extend ni-build for
that job type (the rules say to extend it, not to fall back locally).

Deferred: over-the-air updates (A/B partitions, a tool such as RAUC, signing). Reflashing is the update path for the
first release.

## 10. Ordered steps with gates

Each step is a separate change set. Gate = what must pass before the next step starts. All compilation through
ni-build per `~/.claude/docs/ni-build-rules.md`.

1. Glossary, `targets/` schema, manifests for `esp32-s3` boards and `browser` and `electron-linux`, generator,
   `documentation/targets.md`, `--check` mode, `CHANGELOG.md` entry. Gate: generator validates and `--check` is
   clean; `list_targets.py` output unchanged.
2. Dependency rule check. Gate: runs in qualification; known violations resolved or listed with expiry.
3. Host capability contract and generated TS/C++ views. Gate: `components:check`-style staleness check; existing
   `bun test packages/browser-platform/src/test` and native qualification (`native/core/qualification/run.sh`) pass.
4. Renderer seam, then the Linux host skeleton on x86_64 with an SDL backend (development) and a recorded
   `RenderFrame` replay. Gate: ESP32 firmware builds; frame comparison unchanged; native host renders the
   demo interface and matches the engine's parity fixtures.
5. Linux transports: USB serial, then header UART, then HTTP/WebSocket, with the shared contract tests and
   transcript replay. Gate: contract tests pass on ESP32-host-test, browser and native adapters; sanitizer-enabled
   native run clean.
6. DRM/KMS backend, evdev input, aarch64 build on ni-build. Gate: runs on a real Pi with the original 7" display
   and Touch Display 2: renders, touch and encoder work, frame time recorded, no machine actuation.
7. Image build with the read-only root, services, exit-to-desktop and power-cut test. Gate: flash with Imager, boot
   straight into the UI, exit to desktop and back, 20 power-cut cycles clean, boot time measured and recorded.
8. Support-table update (`documentation/targets.md`) with measured results; size report for firmware changes only if
   ESP32 code was touched (project rule: measure flash/RAM at the end versus mainstream with identical settings).

Later, separately decided: over-the-air updates; Electron on macOS and Windows (new distributions of `web`);
compiling `sc_machine` to Wasm to remove the duplicate TypeScript machine service and plugin host (cost: Wasm size
and an async boundary for Web Serial; benefit: one implementation, consistent with the one-engine rule).

## 11. Verification and test cases

- Engine parity: same fixtures through the native Linux host, ESP32 host tests and Wasm; any difference is a bug in
  the new adapter, not the engine.
- Viewports: round and rectangular, 360x360, 800x480, 720x1280 and 1280x720, plus an unusual size, on the SDL
  backend and on real Pi displays.
- Transports: empty read, partial line, oversized line, unplug mid-command, re-enumeration to a different `ttyACM`
  number, port already open elsewhere, permission denied, UART without the Smoothieboard attached, wrong baud,
  rapid reconnect, no hidden retry of uncertain commands.
- Image: first boot, boot with no display attached, boot with no board attached, read-only root enforced, content
  partition full, power cut during write, switch to desktop and back repeatedly.
- Hardware use follows the shared-resource rules in `CLAUDE.md` (`ilium resource reserve`); the Pi boards are new
  resources and need registering first.
- Report limits honestly: host success does not prove Pi or Smoothieboard behaviour.

## 12. Risks and open questions

- LVGL Linux driver maturity in the pinned 9.2 line (see 8.1). Mitigation: spike an SDL-only build first.
- The renderer seam touches a hot, hardware-qualified path; a regression on ESP32 is the largest risk. Mitigation:
  frame comparison gate.
- ni-vm may not be able to assemble disk images (see 9).
- DRM master permissions without a login session, and clean display handover between services. VERIFY.
- Smoothieboard V1 UART pinout and console behaviour: unresolved (section 3).
- Original 7" touch driver on Pi 5: unresolved (section 3).
- Boot-time and memory targets are not set; set them after the first measurement, not before.
- Assumption (user may overrule): the target manifest folder is top-level `targets/`, and the Linux host lives under
  `native/host-linux/`.
- Assumption: Python for the generator, matching `firmware/tools/`.

## 13. Documentation and changelog duties

Glossary and targets table under `documentation/`; this plan stays under `docs/plan/` (internal, git-ignored). Every
user-visible change adds an `[Unreleased]` entry to `CHANGELOG.md` in the same change. `CLAUDE.md` gets a short
pointer to the glossary once step 1 lands.

## 14. Progress log

- 2026-11-21 step 1 done: `targets/` (nine manifests), `tools/targets/targets.py`, `documentation/targets.md`, 8 tooling tests.
  Decision: manifest values are `supported`/`unsupported` (YAML reads `yes`/`no` as booleans). The generator also fails
  when a board in `profiles.cpp` has no manifest. Assumed Python for tooling, matching `firmware/tools/`.
- 2026-11-21 step 2 done: `tools/targets/check_dependencies.py`. First run found one violation, the debug-only profiling
  hook in `native/core/src/internal.hpp` (ESP_PLATFORM, sdkconfig.h, CONFIG_SC_DEBUG_TRACE); allow-listed until
  2026-12-31 and to be replaced by a neutral definition in step 4. Tests run through
  `firmware/tests/host/run.sh targets`.
- 2026-11-21 step 3 done: vocabulary `contracts/capabilities/host-capabilities.json`; `tools/targets/capabilities.py`
  generates `targets/schema.json`, the TypeScript view and the C++ header. C++ test passed through ni-build (job
  b0363989627c4b9586b825b57b53535c), bun test 2 pass (run locally: test execution, not compilation). The browser's
  existing `CapabilityInventory` records run-time observations and is deliberately not merged with this declared
  vocabulary. Assumed: declared capability and run-time observation stay separate contracts.
- Scratch left behind (removal was refused by the safety check, listed for the user): /media/arthur/tmp/tmp3g9zt14w,
  /media/arthur/tmp/tmpgbzc84n6, /media/arthur/tmp/tmphuop3c66 (empty-ish test folders) and
  /media/arthur/build/smoothie-targets-step3 (158 KB test binary).
- Note: docs/TODO.md is over the 50 KB working-file limit (about 51 KB) and is written by other agents; its writers
  should split it per `~/.claude/docs/working-file-split.md`.

### 14.1 Step 4 findings and revised design (2026-11-21)

Evidence (read, not assumed):
- `firmware/components/sc_platform/include/sc_platform/base.hpp`, included by almost every `sc_platform` header, pulls in
  `esp_err.h`, `esp_timer.h`, `esp_heap_caps.h` and `freertos/*` (`DmaBuffer` uses `heap_caps_malloc`). So splitting only
  `renderer.hpp` would not free a Linux build; the whole `sc_platform` layer is ESP-shaped.
- `Renderer` is one class spread over `display/*.cpp`; its platform-facing members (`esp_lcd_panel_*`, DMA buffers,
  `SemaphoreHandle_t`, `TaskHandle_t`, scan-out counters) are implemented in `display/panel.cpp`. `render.cpp` itself
  contains no ESP API calls.
- The host tests already compile `panel.cpp`, `present.cpp`, `editor.cpp`, `dialog.cpp`, `entry_model.cpp` and
  `system/allocation.cpp` on x86 against fake ESP-IDF headers (`firmware/tests/host/include/`, 705 lines) and a fake
  `lvgl.h` (90 lines).
- Real LVGL 9.2.2 (pinned in `sc_platform/idf_component.yml`) is not in the repository; ni-vm has it at
  `/data/smoothie-control-esp32-validation-deps-20261013/managed-components-cache/service_d92d8f1e/lvgl__lvgl_9.2.2_096c69af`.
  ESP LVGL settings to reproduce: RGB565, LodePNG, TJpgDec, one software draw unit, Montserrat 12-32, most widgets off
  (`firmware/sdkconfig.defaults`, `sdkconfig.esp32s3.defaults`).
- ni-vm (read-only inspection): g++ 15.2.0, no cmake, no aarch64 cross compiler, no SDL2 or libdrm development files;
  kernel headers `linux/input.h` and `drm/drm_mode.h` exist; passwordless sudo works. Only the `arm` (bare-metal Arm GNU
  12.3) route exists in `ni-build` for C++; native `g++` is used from inside it (as `native/core/qualification/run.sh` does).

Decisions (assumed, user may overrule):
1. Compatibility layer instead of a refactor of ESP code. The Linux host compiles the existing `sc_platform` display
   sources unchanged against a small real-behaviour compatibility layer for the ESP-IDF APIs they use
   (`native/host-linux/compat/`: `esp_err`, `esp_heap_caps` -> aligned malloc, `esp_timer`, `esp_log`, FreeRTOS
   semaphores/tasks on std threads, opaque `esp_lcd_*` handles, a `sdkconfig.h` with the Linux values), and replaces only
   the panel implementation (`panel.cpp`) with a Linux one. Because no ESP source changes, the step 4 gate "ESP32 unchanged,
   frames byte-identical" holds by construction; it is still re-checked with the existing host tests. Rejected: splitting
   `Renderer` and `base.hpp` now (large change to a hardware-qualified path, no benefit until a second consumer needs it);
   a separate Linux painter (third painter, diverges). Revisit the cleaner split only if the compat layer grows beyond about
   ten APIs.
2. Backends in order: headless frame dump (raw RGB565 and PNG, deterministic, builds and runs on ni-vm), then DRM/KMS
   through kernel dumb-buffer ioctls (`drm/drm_mode.h`; no libdrm dependency, smaller image), evdev through
   `linux/input.h`. The SDL development backend is dropped from the first milestone because ni-vm has no SDL development
   files and a window cannot be checked on ni-vm; the dump backend replaces it for tests.
3. aarch64: no cross compiler exists on ni-vm. Step 6 extends ni-build with a pinned aarch64-linux-gnu toolchain
   (tarball + sha256 under `/data/ni-build-service/support/`, as the Arm route does). Downloading it needs the
   `~/.claude/docs/ip-reputation.md` read first; passwordless sudo on ni-vm is not needed and is not used.
4. LVGL for the Linux host is compiled from the ni-vm cache path above inside the remote job (read-only reference), with
   an `lv_conf.h` generated to mirror the ESP settings.

### 14.2 Step 4 compile spike result (2026-11-21)
Command: `ni-build arm --root "$PWD" --include firmware/components --include firmware/tests/host/include --include contracts/native --include native/core/include --include native/host-linux --out /media/arthur/build/smoothie-targets-step4 -- bash native/host-linux/spike.sh` (receipt 23cf032988f749d593c4927c3ab84547, exit 0, remote cleanup verified).
- Real LVGL 9.2.2: 215 of 215 C files compile in 289 s (32 parallel jobs), `-O1`.
- `render`, `raster`, `assets`, `present`, `draw_extensions`, `dialog`, `editor`, `entry_model`, `sd_fonts` (sc_platform/display) pass `g++ -fsyntax-only` against the fake ESP-IDF headers: the compat-layer approach is viable without touching ESP sources.
- Open: LVGL printed "Possible failure to include lv_conf.h"; confirm `lv_conf.h` is picked up (likely needs `-DLV_CONF_PATH` or include order) before trusting the font/draw settings. Not yet linked or run; the next step is a headless harness that links, renders the demo interface and dumps frames.
- Resolved (14.2 open item): the lv_conf note is LVGL's guard `!defined(LV_CONF_H)` in `lv_conf_internal.h:62`; my file used a different include-guard name, so the config was included but flagged. `native/host-linux/lv_conf.h` now uses `LV_CONF_H`. The 426 "errors" counted earlier were that note (it contains the word "errors"), not compile errors.

### 14.3 Compat-layer finding (2026-11-21)
The existing ESP32 host tests (`firmware/tests/host/display.test.cpp`) run the display code against a fake `lvgl.h` (`display_double`) and a fake `esp_lcd_*` (`panel_double`), so they never paint real pixels. The fakes are test doubles holding global counters, not a behaviour layer. Consequence: byte-level frame parity needs a new compat layer over REAL LVGL (real `esp_heap_caps`, `esp_timer`, FreeRTOS on std threads, an `esp_lcd_*` that hands the flushed RGB565 buffer to a dump sink), driven through `Renderer::initialize` + `present`. That is a new work item (about 10 small headers plus a harness), not a reuse of the fakes. Not started.

### 14.4 Step 4: headless Linux host renders with the unchanged ESP32 renderer (2026-11-21)
Design finding: `panel.cpp` already has an emulation path (`BoardProfile::emulated`, used by the QEMU board): no panel IO is created, `flush()` hands each strip to `debug_flush()` and completes at once. So the Linux host needs NO change to ESP code: it compiles `render`, `raster`, `assets`, `present`, `draw_extensions`, `dialog`, `editor`, `entry_model`, `sd_fonts`, `panel` and `system/allocation` as they are, against real LVGL 9.2.2 and the existing fake ESP-IDF headers, and supplies only: `debug_flush/complete/fail_frame/present/record/stage` (frame sink), `Board`/`SdSelect`/`Volume` stubs, `sha256_hex` (OpenSSL) and an unused AXS15231B symbol. Files: `native/host-linux/src/frame_dump.cpp`, `native/host-linux/build.sh`, `native/host-linux/lv_conf.h`.
Gate result: `ni-build arm ... --out /media/arthur/build/smoothie-targets-step4c -- bash native/host-linux/build.sh` -> job d93a6ea9cf5f4456ac1f0e27486582b4 passed: LVGL 205 objects compiled, harness linked with `-fsanitize=address,undefined`, run exit 0, 45 flushes / 45 completions, ASan/UBSan clean. Frame 360x360 RGB565 (259200 bytes): blue rounded container plus Montserrat text, 29 distinct colours, viewed as PNG.
ESP32 source files changed by this step: none (so no flash/RAM comparison needed for step 4).
Lessons: `ni-build --out` must exist and its destination files must not (use a fresh folder per run); launch `ni-build` with `setsid -f`, not `&`.
Not yet done in step 4: parity of frames against the engine fixtures (needs the engine's RenderFrame output for the demo interface fed to the harness), folder-backed storage, WAMR port, SDL window (dropped, see 14.1). Git: no branch exists yet; commits are deferred (main checkout needs explicit authorization).

### 14.5 Baseline: native qualification of the shared engine (2026-11-21)
Command: `python3 native/core/qualification/run_remote.py --out /media/arthur/build/smoothie-control-qualification-pi-baseline` (ni-build job 9a7ea43c1e4446e88566a1e7cbc181f3, run on the shared dirty workspace including another agent's uncommitted gesture-contract edits).
- Native C++ on ni-vm x86_64: every suite passed (conformance 262, transactions 40, component parity fixtures 676, scene cache 38, screen packs 10, screen compiler 136 demo packs, allocation-failure injection, and the others), 0 failed.
- Bun: 1562 pass, 1 fail ("preserves trigger schema through component schema regeneration"); the generated-contract check reports `packages/plugins/src/abi/abi.ts` stale. Both coincide with uncommitted edits by another agent to `contracts/types/gestures.yaml`, `contracts/schema/gesture-settings.schema.json`, `contracts/schema/screen.schema.json`, `contracts/native/include/smoothie_control/gestures.hpp`. Assumed not caused by this work (my contract changes are only the host-capability files); unverified until that agent's edits land. Re-run the baseline at the end of the goal.
- Consequence for the Linux host: the engine is plain portable C++ already passing on x86_64 Linux, so "parity with engine fixtures" is satisfied by linking the same `native/core` sources into the Linux host and re-running these suites for the Linux build configuration; the painter parity is covered by the harness in 14.4.

### 14.6 Step 4: engine frames painted on Linux (2026-11-21)
`native/host-linux/src/frame_dump.cpp` gained `--fixtures OUTDIR file.json...`: it reads the engine-produced RenderFrame (`steps[0].expected.frame`) of each component fixture in `contracts/fixtures/components/`, builds a RenderFrame (kind, bounds, clip, style, text, value, enabled), paints it on a fresh renderer sized to the fixture's viewport and writes a PNG plus an FNV-1a pixel hash (JSONL).
Gate run: `ni-build arm ... --out /media/arthur/build/smoothie-targets-step4e -- bash native/host-linux/build.sh` -> job 8fa71f9ffa29419bae9c4098a76eeda9: LVGL 205 objects, harness (with `native/core/src/*.cpp`) built with ASan+UBSan, exit 0; 25 fixtures (every 28th of 675: canvas, 23 component kinds in blueprint-dark round 466, wrap, svg) all `ok`, none skipped or failed; 1 to 59 distinct colours each. Viewed `kind-stat` and `kind-extruder_control`: themed round layout, text, borders and buttons correct.
Known limits (not parity yet):
- Hashes are recorded for regression (`host-output/fixtures.jsonl`) but are not compared to ESP32 output: there is no ESP32 pixel capture of these frames yet. Parity today = same unchanged painter source + same engine source; hash comparison against the QEMU board is a follow-up if wanted (the QEMU build uses the same emulated path).
- Images render as placeholders (no storage attached) and some labels clip ("Hoten") because the fixtures were laid out with the qualification test measurement port (8 px per character), not the real LVGL fonts. A full-fidelity demo render needs the engine driven live with this renderer as its `MeasurementPort` (Renderer already implements it).
- Mapped fields only: draw primitives, list items, assets, svg are not yet decoded from JSON.
Lesson: `build.sh` now exits non-zero on build or fixture failure (earlier it reported "passed" with a failed compile).
Remaining in step 4: folder storage, WAMR port, live engine-driven demo render (replaces the fixture-JSON bridge).

### 14.7 Step 5 VERIFY: header UART pacing already holds in sc_machine (2026-11-21)
Evidence by reading `firmware/components/sc_machine/src/machine_service.cpp:112-125`: `pump()` returns when the active operation already has a wire key (`if(!op||op->wire_key)return;`), allocates one wire key per command, emits one `WriteBytes` effect, and `ResponseAssembler` (`protocol/response_assembler.cpp:27`, `ack = "ok" | "ok " | "ok\t"`) completes the command before the next one is pumped. So the service is already one-line-in-flight, wait-for-`ok`; a UART header needs no change in `sc_machine`. Not yet exercised by a test over a real or pseudo serial line; step 5 adds one (pseudo-terminal transcript replay). Header pinout and V1 console behaviour stay `unverified: needs a Smoothieboard`.

### 14.8 Step 5: Linux serial transport (2026-11-21)
New: `native/host-linux/transport/serial_transport.{hpp,cpp}` (POSIX termios; same `OpenTransport`/`WriteBytes`/`CloseTransport` in and `TransportOpened/Data/WriteCompleted/Closed/Error` out as the ESP32 `Transport`; the host loop calls `poll()`), and `native/host-linux/tests/serial_transport_test.cpp` with `run_transports.sh`.
Behaviour: by-id symlinks resolved with `realpath`; open non-blocking, raw 8N1, no flow control (3.3 V UART header, Smoothie paces by `ok`), baud 9600..921600; exclusive open (`TIOCEXCL` + `flock`; a second open reports `transport_busy`, delivery `not_sent`); write bounded by `write_timeout_ms` with `partially_sent` accounting; read bounded by `max_receive_work_per_turn`; unplug (EIO/POLLHUP) reports `transport_closed` then `TransportClosed`; a missing device reports retryable `transport_unavailable` and a later `open` succeeds (reconnect is the service's retry, the transport holds no state).
Gate: `ni-build arm --root "$PWD" --include contracts/native --include native/host-linux --out /media/arthur/build/smoothie-targets-step5c -- bash native/host-linux/tests/run_transports.sh` -> passed, ASan+UBSan, 22 checks over a pseudo-terminal (open/write/read through a by-id style symlink, second open refused then allowed after release, missing device then reconnect, removal, bad baud and no-port write rejected unsent, oversize write rejected before any byte leaves).
Two defects found by the test and fixed: kernel returns EBUSY from `open()` itself once `TIOCEXCL` is set (mapped to `transport_busy`); the exclusive flag outlives close while the other pty end lives (`TIOCNXCL` on close).
Unverified (needs hardware): real USB CDC by-id naming of a Smoothieboard, header UART pinout, and 115200 behaviour of a physical board.

### 14.9 Step 5: Linux HTTP and V2 WebSocket transport (2026-11-21)
New: `native/host-linux/transport/network_transport.{hpp,cpp}` (plain TCP, no libraries; own SHA-1/base64 for the RFC 6455 handshake) and `tests/network_transport_test.cpp` (loopback server thread). `run_transports.sh` now builds and runs both transport tests.
Behaviour: HTTP one connection per request, no redirects, `Connection: close`, Content-Length and chunked bodies, header/path injection and size limits mirroring the ESP32 `Transport::http`; WebSocket handshake verifies status 101 and `Sec-WebSocket-Accept`, sends masked text frames, reassembles fragments into whole messages, answers ping, ignores control frames for the protocol, enforces `max_receive_bytes`; https/wss report `transport_unsupported` (TLS is not in the Linux host; the Smoothieboard is plain http on a LAN).
Gate: job `ni-build ... --out /media/arthur/build/smoothie-targets-step5e -- bash native/host-linux/tests/run_transports.sh` passed, ASan+UBSan, serial 22 checks, network 29 checks (RFC 6455 accept vector, URL rules, both body encodings and path prefix, injection/oversize/refused connection, handshake + roundtrip + fragments + ping + close, bad accept key, wss, oversize write).
Unverified: a real Smoothieboard HTTP/WebSocket endpoint.

### 14.10 Step 5 gate passed: machine service over the Linux serial transport (2026-11-21)
`native/host-linux/tests/machine_replay_test.cpp` drives the real `PortableMachineService` (v1 serial profile) through `SerialTransport` against a pseudo-terminal acting as the Smoothieboard header UART. The fake board fails if a second line arrives before it answered the first: `pipelined == 0`, four lines seen in order (`M105`, `M105`, `$G`, `get status`), temperature queries complete ok, the status query reports `malformed_response` only because the fake board has no `get status` reply (expected). So one-line-in-flight, wait-for-`ok` holds end to end (also see 14.7).
Defects found by the replay and fixed: the service writes under a per-command key that shares only the session id with the connection key, so `SerialTransport::write/close` compare `session_id` (as the ESP32 transport does); console commands are privileged and retire the channel (`console_channel_retired`), so the replay uses query intents.
Gate: `ni-build arm ... --out /media/arthur/build/smoothie-targets-step5o -- bash native/host-linux/tests/run_transports.sh` exit 0: serial 22, network 29, replay 17 checks, ASan+UBSan clean.
Not done in step 5: a separate canned transcript file replay (the replay is live against a scripted board), TLS. Unverified: real Smoothieboard.

### 14.11 Step 6: DRM/KMS output, evdev input, aarch64 cross-build (2026-11-21)
New: `native/host-linux/display/drm_display.{hpp,cpp}` (DRM dumb buffers through kernel ioctls, no libdrm: GETRESOURCES, GETCONNECTOR, CREATE_DUMB, ADDFB2, MAP_DUMB, SETCRTC; preferred mode, XRGB8888 scanout; RGB565 converted with channel replication), `input/evdev_input.{hpp,cpp}` (single-touch ABS_X/Y and multitouch slot 0 to pointer down/move/up, ranges via EVIOCGABS, scaled and clamped), `mbedtls/sha256.h` (self-contained SHA-256 behind the mbedTLS API; the aarch64 sysroot has no OpenSSL; FIPS vectors tested), `build_aarch64.sh`.
Gate x86_64: `native/host-linux/tests/run_display_input.sh` on ni-vm, ASan+UBSan, 19 checks (mode choice, pixel conversion exactness, rect blit, touch translation incl. second finger ignored and clamping, absent devices fail cleanly, SHA-256 vectors).
Gate aarch64: `ni-build arm ... -- bash native/host-linux/build_aarch64.sh` exit 0 with the Arm GNU 11.3.rel1 toolchain (copied on ni-vm to `/data/smoothie-control-pi-cache/`, source: an existing install in another project's folder; no download needed): LVGL + ESP32 renderer + engine harness `frame_dump`, and the serial, network and display/input tests all link as `ELF 64-bit LSB executable, ARM aarch64`. No qemu-user on ni-vm, so the aarch64 binaries were NOT executed: unverified (needs a real Pi or qemu-user).
Unverified (hardware): actual scanout on a vc4/v3d KMS device, DRM master hand-over from a compositor, touch controller axes of the Pi 7-inch display (Goodix, 800x480), the display rotation.
Note: the toolchain is a local ni-vm install, not a manifest-pinned download; step 7/8 should record version and path in `documentation/targets.md`.

### 14.12 Step 4 gate: live engine-driven render of the demo interface (2026-11-21)
`native/host-linux/src/frame_dump.cpp --run DIR ENTRY OUTDIR W H [--theme FILE] [--tap X,Y]...`: the real engine (`create_runtime`, effects loop) runs over an interface folder, the ESP32 `Renderer` is the `MeasurementPort` and the painter, `ReadContent` is answered from the folder, referenced assets are read, hashed (own SHA-256) and ingested into `AssetCache` like the ESP32 composition does, pointer taps are fed as `CoreInput`.
Gate (ni-vm job, x86_64, ASan+UBSan, real LVGL 9.2.2): `demos/3d-printer/home.yaml` at 800x480 with `themes/material-dark.yaml` -> 30 nodes, 187 colours, 0 failed reads, 0 missing assets; a tap on the Print button navigated to "Print from media" (16 nodes, 93 colours, 2 reads, 0 missing assets). Frames inspected visually: layout, theme, text and PNG icons correct. 25 component fixtures still paint (fixture mode) after replacing OpenSSL SHA-256 by the self-contained header.
Defects found by the live run and fixed in the harness: an asset cache limit of 1024 bytes (stand-in from fixture mode) made every icon look oversized.
Substitutions and limits: SDL window backend replaced by the headless frame-dump backend (ni-vm has no SDL development files; no window can be observed there); no byte-level comparison against ESP32/QEMU frames yet (parity is by shared source: same renderer, same engine, same LVGL version, fixtures paint); WAMR Linux platform port not done yet.

### 14.13 Live DRM/touch loop (2026-11-21)
`frame_dump --run ... --drm /dev/dri/cardN --touch /dev/input/eventN` forwards each painted strip to `DrmDisplay`, feeds `EvdevInput` pointer events to the engine and ticks at about 60 Hz until SIGTERM. Gate: compiles in the ni-vm ASan build, 25 fixtures and the demo render still pass (job step6j). Unverified: running it needs a DRM device (no Pi or display here); manual test: on a Pi, `frame_dump --run <interface> home.yaml "" 0 0 --drm /dev/dri/card0 --touch /dev/input/event0`, expect the home screen and taps navigating.

### 14.14 Step 7: Pi image (2026-11-21)
Decision (assumed: rpi-image-gen needs root, loop devices and network inside the job): rootless assembly in `distribution/pi-image/build_image.sh`, run as an ni-build job on ni-vm. Base Raspberry Pi OS Lite arm64 2026-10-06 (cached on ni-vm, sha256 483db18a...), rootfs extracted with debugfs under fakeroot, overlay (units, fstab, sudoers, env) applied, ext4 rebuilt with `mkfs.ext4 -d`, boot FAT edited with mtools (Ubuntu package unpacked to `/data/smoothie-control-pi-cache/mtools-root`), MBR with bootfs, rootfs (read-only) and scdata partitions.
Gate: job passes: fsck clean on rootfs and scdata, `cmdline.txt` one line with `ro quiet`, no first-boot resize. Image `/data/smoothie-control-pi-cache/images/smoothie-control-pi.img.xz`, 687,361,480 bytes, sha256 68ddd702dbac215d5046bc49fe8dc0071b232a28b07d76d7c1d745300993a4c5. It stays on ni-vm because ni-build refuses to return files that large; fetch it for flashing.
Not done / unverified: boot on a Pi, DRM master permissions (VERIFY groups: video, render, input), serial group on the header UART, power-cut test, boot time, the in-UI "Exit to desktop" action (script exists), rpi-image-gen recipe (deliberately replaced). Binary is `frame_dump --run` packaged as `smoothie-control`: it has no machine transport wiring yet, so it shows the UI only. Follow-ups for others: rename "target" to "viewport key" in `docs/plan/2026-11-20-compiled-screens-plain-folders.md` (not edited, owner's file); `docs/TODO.md` is over 50 KB.

### 14.15 Pi emulation in QEMU (2026-11-22)
Decision (assumed: the user wants to click the real image, not a re-hosted binary): `distribution/pi-qemu/run.sh` boots the Pi image's rootfs under `qemu-system-aarch64 -M virt -cpu cortex-a72` with a Debian kernel plus a small busybox initramfs (`build_bundle.sh`), virtio-gpu (DRM), virtio tablet (evdev) and a GTK window. Disk is snapshot by default, `--persist` keeps changes. Kernel, initramfs and image are fetched once from ni-vm `/data/smoothie-control-pi-cache` into `~/.cache/smoothie-control-qemu` (rebuild with `build_image.sh` and `build_bundle.sh` via ni-build if the reaper removed it).
Gate: `run.sh --test OUT` on ni-vm (TCG, no KVM): service up at about 120 s, Print click at 471,296 reached the engine, screenshot changed to "Print from media". Exit 0.
Bugs found by the emulator: the DRM backend never sent DIRTYFB (blank virtio-gpu scanout); EVIOCGABS returns zero ranges for missing axes, so ABS_MT was chosen wrongly and clicks landed at 799,479; per-frame PNG logging in live mode slowed the guest.
Unverified: the GTK window itself (mouse grab, zoom) on the user's desktop, real Pi hardware, DSI panel, Pi kernel, power-cut behaviour.

### 14.16 Full SD tree and settings services on Linux (2026-11-22)
Finding (user report): in the emulated Pi, Settings > "Choose interface" and "Special presses" did nothing. Cause: the image carried only `demos/3d-printer` as `/data/interface`; those buttons navigate to `shared/...` screens that live in `examples/shared-screens`, and the Linux host had no settings services at all (no interface list, no `set_setting` handling). Earlier assumption "the demo is the whole product" was wrong; the real layout is in `documentation/interface-installation.md`.
Decision: the image stages the complete SD tree with the project's `firmware/tools/build_sd_content.py` into `/data/sd`; the host gets `--sd SDROOT STATEDIR` mode (`native/host-linux/src/sd_host.cpp`) that reuses `ContentFiles`, `InterfaceCatalogue`, `SettingsStore` and the theme resolution, publishes the `settings` root (registry, `interfaces`) as `HostRootChanged`, persists `config.yaml` and the remembered interface in `/data/state`, and restarts the runtime in-process on `interface.select`.
Result (2026-11-22): the image carries all 12 interfaces plus the shared library (staged tree, fonts from the pinned LVGL sources) and starts on the 3D printer demonstration (`/data/state/interface` seeded as `v2:sd:demo`). Verified: native SD-mode test (Settings, Choose interface lists the interfaces, tapping CNC persists `v2:sd:cnc`) and the headless QEMU click-through (Settings, Choose interface, Back, Special presses, each step changes the screen, `run.sh --test` with `SC_QEMU_TEST_SCENARIO=settings`, rc 0). Gap: Special presses opens but shows "Gesture preferences unavailable" because the emulated Pi has no physical button profile; making it editable needs a keyboard-to-button mapping and a `settings.gestures` view in `SdHost`. Not ported: plugins (WAMR), machine transport, dialog/sound effects. Observed, not mine: the Wi-Fi helper logs "sudo: a password is required" every five seconds under QEMU (other agent's `pi_network` work in progress).

### 14.17 Keyboard, wheel and chooser fix on Linux (2026-11-22)

`native/host-linux/input/keyboard_input.{hpp,cpp}` (evdev scan with hot-plug, US/French layouts) and `control_mapper.hpp` (pure key to engine input mapping, unit-tested in `tests/display_input_test.cpp`) feed the live loop in `frame_dump.cpp`; the host sets the `cross` control scheme while a keyboard is present. `TouchTranslator` now reports wheel (`REL_WHEEL`, `BTN_GEAR_UP/DOWN` as the QEMU tablet sends it) and right-click. Back once uses engine history, else presses the screen's "Back" button, because the 3D printer demo navigates with `replace`. Scripted host tests accept `--key`, `--text`, `--wheel`, `--menu`. Assumption: Delete is "back once" and Backspace is back only outside text fields.

Verified 2026-11-28: `tests/run_display_input.sh` on ni-vm (43 checks passed). QEMU, image built 2026-11-22 21:57, booted locally: `settings` scenario passed (the chooser lists the interfaces; Special presses opens but shows "Gesture preferences unavailable"); `keyboard` steps passed, the wheel step scrolled but fell under the old 1% threshold (lowered to 0.1% for wheel, not re-run); a two-boot run picked CNC and CNC was still the start screen after reboot. Not verified: the GTK window, real Pi hardware and a real USB keyboard.
