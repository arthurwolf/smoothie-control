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
