# Pi targets, phase C: the `native` platform (Linux host executable)

Part of `docs/plan/2026-11-21-pi-targets-00-index.md` (rules apply). Depends on: B11 (Application compiles ESP-free), V3 (toolchain),
V4, V5, V10. Ownership: `native/linux/**` (new). Output: executable `smoothie-control-host` built for x86_64 (dev preset) and aarch64 (Pi preset).

Directory layout (all new):

```
native/linux/
  CMakeLists.txt  CMakePresets.json  README.md
  sdkconfig.h                      CONFIG_SC_* values for Linux (B10 table)
  third_party/lvgl.lock            url, version 9.2.2, sha256 (V5), license
  third_party/wamr.lock            WAMR 2.4.4 pin as used by firmware/components/sc_plugins
  main.cpp                         argument parsing, config load, Application start, signal handling
  composition_native.cpp           the native halves of the B10 private methods
  system/system_linux.cpp          sys:: API (B1) with std::chrono, std::thread, /proc, getauxval
  system/executor_linux.cpp        Executor on std::thread
  storage/settings_file.cpp        Settings in a directory of atomically written files
  storage/volume_dir.cpp           Volume over plain directories (no mount)
  display/paint_drm.cpp            PaintTarget+PresentPort over LVGL DRM
  display/paint_sdl.cpp            dev backend (window)
  display/paint_headless.cpp       dumps PNG/PPM, deterministic, for tests
  input/evdev_input.cpp            InputSource from /dev/input/event*
  input/fifo_input.cpp             InputSource from a FIFO for tests
  transport/serial_transport.cpp   termios
  transport/tcp_http.cpp           plain HTTP/1.1 client
  transport/ws_client.cpp          RFC 6455 client
  transport/transport_native.cpp   TransportPort composing the three
  audio/audio_alsa.cpp  audio/audio_null.cpp
  plugins/wamr_platform_linux.c    WAMR platform glue (or the upstream linux platform)
  config/host_config.cpp           /etc/smoothie-control/host.yaml parser
  debug/debug_socket.cpp           SCDBG1 framed protocol over a Unix/TCP socket
  tests/                           contract + integration tests (phase E)
  image/                           phase F
```

Build rules (R1): a CMake project that compiles the shared sources FROM THEIR EXISTING PATHS (`native/core/src`, `native/machine`,
`firmware/components/sc_machine/src`, `firmware/components/sc_plugins/src`, the ESP-free `sc_platform` `.cpp` files V1 lists, `firmware/main/composition.cpp`).
Flags identical to `native/core/CMakeLists.txt` for numerical parity: `-ffp-contract=off`, C++17 as the firmware uses. No network fetch at configure time:
third-party archives are downloaded by the job script by SHA-256 into the job scratch and passed as `-DLVGL_ROOT=` and `-DWAMR_ROOT=`.

## C0: Scaffold, presets and the first green build

Depends on: B11, V3. Files: `native/linux/CMakeLists.txt`, `CMakePresets.json` (presets `dev-x86_64`, `dev-asan`, `pi-aarch64`), `main.cpp` printing a version line, `README.md`
(what it is, build command), the `ni-build` job script `native/linux/build.sh` (arguments: `--preset`, `--out`; prints JSONL; downloads CMake/Ninja/LVGL/WAMR by SHA per V3/V5).
Steps: write them; the first target is `smoothie_control_host` linking only `native/core` and printing `engine_version`. Update the `native-linux-dev` manifest build command (A5).
Verify: `ni-build arm --root "$PWD" --include native,contracts,firmware/components --out "$OUT" -- bash native/linux/build.sh --preset dev-x86_64 --out "$OUT"` (take the exact `ni-build` form from
`documentation/engine.md`) exits 0; `"$OUT/smoothie-control-host" --version` prints one JSON line with `type: result`. Done when receipt id recorded.

## C1: System, executor, settings, volume adapters

Implement the B1/B2/B3 ports for Linux.
- `sys::` per B1 (heap stats from `mallinfo2`; `reset_reason()` returns `"power-on"` or the systemd `INVOCATION_ID` presence-based `"service-restart"`; `restart()` calls `exit(75)` so systemd restarts the unit).
- `Executor`: `std::thread` per executor, priority ignored (log once), stack size ignored, honours the 32-slot bound and all cancel/shutdown semantics (B3 contract list).
- `Settings`: directory `/var/lib/smoothie-control/settings/`, one file per key (hex-encoded key name), `secrets` in a `0600` subdirectory; `write` = write temp + `fsync` + `rename` + `fsync` dir; `erase_if_equal`/`replace_if_equal` run on one internal worker mutex.
- `Volume`: no mount; `with_root(write, work)` calls `work(content_root)`; `state()` is `ready` or `failed` (directory missing); `volume_serial` returns a stable id from the directory's filesystem UUID (`statx`), falling back to a stored random id; unmount is a no-op that still honours `busy_probe`.
Verify: `native/linux/tests/storage_contract.test.cpp` (E1 shares the same contract file with the ESP-free host fakes) passes under ASan+UBSan: partial-write crash simulation (kill between temp write and rename leaves the old value), compare-and-replace races (two threads), 1 MiB value, key with `/`.

## C2: LVGL on Linux: PaintTarget implementations

Depends on: B7/B8, V5. Steps:
1. `paint_headless.cpp`: LVGL with `lv_display_create`, one full-frame buffer in the format from config (default XRGB8888), `flush_cb` copies into a frame store, `capture_png(path)` using the already vendored PNG writer if any (`rg -l "png" firmware/components/sc_platform`), otherwise write binary PPM (no new dependency). Deterministic: no timers, frame advanced by explicit `tick(ms)`.
2. `paint_drm.cpp`: `lv_linux_drm_create()`, `lv_linux_drm_set_file(disp, path, connector_id)`; device path and connector id from config; `LV_COLOR_DEPTH=32`; render mode DIRECT or PARTIAL as the driver supports (read the pinned `lv_linux_drm.c` first). Viewport = `drmModeGetConnector` preferred mode width/height at open; re-read on hotplug/mode change (udev not required: re-check on `EINVAL`/page-flip errors and every 2 s when no connector). Rotation: apply as an engine viewport rotation if the engine supports it, else in the paint path with a rotate-on-flush (decide after reading `native/core` for an orientation field; record in findings).
3. `paint_sdl.cpp`: `LV_USE_SDL` window of the configured size, for development only; compiled only when `-DSC_ENABLE_SDL=ON`.
4. Config file `lv_conf` equivalents are set by compile definitions (`LV_CONF_INCLUDE_SIMPLE` is not needed; supply `native/linux/lv_conf.h`) enabling: `LV_USE_LINUX_DRM`, `LV_USE_SDL` (option), no fbdev, no wayland, `LV_COLOR_DEPTH 32`, the same fonts/image decoders the firmware enables (V5 step 1), same custom allocator behaviour not required (use `malloc`).
Verify: L2 test `display_headless.test.cpp`: render the `RenderFrame` fixtures used by `native/core/qualification` at `round-360` and `rect-800x480` and `rect-720x1280`, compare 5 sampled pixels per fixture with golden values recorded from the B8 depth test; DRM code builds (link against libdrm per V3); DRM cannot be run in CI, so it is L3-unverified until the G5 physical run (record "unverified: no DRM device").

## C3: Pixel format and scaling policy

Decision recap DEC-3: 32-bit. Write `native/linux/display/README.md` fragment (internal) with the rule: the paint path asks the `PaintTarget` for its format; assets compact into it. If V5 showed the 16-bit path must be kept on Linux for bandwidth, a later task adds `rgb565` support to `paint_drm.cpp` with a compile option; do not add it now.

## C4: Host configuration and `BoardDescription`

File `/etc/smoothie-control/host.yaml` (flags override: `--config PATH`). Keys (all optional, defaults in parentheses; unknown keys are an error with a JSON line, exit code 2):
`display.backend` (`drm`|`sdl`|`headless`; `drm`), `display.drm_device` (`/dev/dri/card0`), `display.connector` (first connected), `display.rotation` (`0|90|180|270`; 0), `display.shape` (`rect`|`round`; `rect`), `display.round_layout` (`chord`),
`display.format` (`xrgb8888`), `input.touch_device` (auto: first with `ABS_MT_POSITION_X` or `ABS_X`), `input.touch_rotation_follows_display` (true), `input.buttons` (list of `{device, code, action}` using the existing `ButtonConfig` actions),
`input.encoders` (list `{device, rel_axis, button_code}`), `content.root` (`/var/lib/smoothie-control/content`), `settings.root` (`/var/lib/smoothie-control/settings`), `machine.serial_electrically_confirmed` (false),
`machine.default_profile` (none), `debug.socket` (`/run/smoothie-control/debug.sock`; empty disables), `audio.backend` (`null`|`alsa`; `null`), `log.level`.
The parser reuses an existing small YAML reader if the repo has one for `config.yaml` (look in `firmware/components/sc_platform/` for the host-config decode used for the SD `config.yaml` and reuse it; do not add a YAML library). Mapping onto `HostConfiguration` (the struct in `configuration.hpp`) is a function `HostConfiguration from_native(const NativeConfig&)`.
Capabilities provided to the engine (`composition.cpp:661` keys): `display` true, `touch` if a touch device was found, `input_back` if a button maps to back, `audio` if backend is not null, `storage` true.
Verify: `host_config.test.cpp` (unknown key rejected, defaults, each key parsed, rotation invalid rejected).

## C5: evdev and FIFO input

`InputSource` (B5). `evdev_input.cpp`: open `/dev/input/event*` read-only non-blocking, `epoll` loop in one thread. Touch: use `EVIOCGABS` ranges to normalize to the viewport; support single-touch (`ABS_X/Y`, `BTN_TOUCH`) and multitouch type B (`ABS_MT_SLOT`, `ABS_MT_TRACKING_ID`, `ABS_MT_POSITION_*`; track slot 0 only unless the engine's `InputEvent` carries multi-touch: check `native/core/include`). Apply display rotation to coordinates when `touch_rotation_follows_display`. Keys -> `ButtonConfig` actions; `EV_REL` -> encoder steps with the configured detent divisor; joysticks via `EV_ABS` axes with the existing dead-zone logic (reuse the ESP-free helper in `input.hpp`/`button_gesture.hpp`, do not reimplement gestures). Hotplug: re-scan `/dev/input` every 2 s. `fifo_input.cpp`: reads lines `touch DOWN|MOVE|UP x y`, `key CODE DOWN|UP`, `rel AXIS N` from a FIFO path (tests only; refuses to start when not `--test-input`).
Events enter through `InputSink` on the executor thread the engine expects (see how `Inputs` calls the sink on ESP; copy the threading rule).
Verify: `input_contract.test.cpp` with uinput-less simulation: the parser/normalizer functions take raw `input_event` structs; assert coordinates for rotation 0/90/180/270 on a 800x480 and a 720x1280 viewport, slot handling, encoder detent math, gesture timing through the shared helper. Real evdev is L5 (G5 row 3).

## C6: Content root and screens

Per V4 decision: `ContentFiles` rooted at `content.root` using the existing `make_content_files`-equivalent for plain directories (`Volume` from C1 provides roots). On first start, if the content root is empty, seed it by copying the embedded defaults the firmware embeds (find them: `rg -l "builtin_content" firmware/components/sc_platform`): the same builtin interface the ESP uses, so a fresh Pi shows a UI. Do not copy user data over existing files. Viewport key: when compiled packs are enabled (V4), use `target_key(Viewport)` from the engine with the DRM-reported size.
Verify: first-start test: empty temp content root -> process starts headless -> a screenshot of the home screen is non-blank (more than 3 distinct colors) and the content root now contains the seeded files; second start does not rewrite them (mtime equal).

## C7: Plugins (WAMR on Linux)

Depends on: V1 symbol list. Steps: build `sc_plugins` with `WAMR_ROOT` (lock file, SHA pinned) using WAMR's Linux platform (`product-mini/platforms/linux` sources or the library CMake with `WAMR_BUILD_PLATFORM=linux`), interpreter only (`WAMR_BUILD_INTERP=1`, fast interpreter if the firmware uses it: read `firmware/components/sc_plugins/CMakeLists.txt` and mirror its flags exactly), no AOT, no JIT, no libc-wasi (parity, FACT-3). Plugin storage from the content root like on ESP. The memory limits come from `PluginConfig`, not from the platform.
Verify: the existing plugin conformance tests (`rg -l "sc_plugins" firmware/tests firmware/components/sc_plugins`) compile and pass on x86_64 under ASan with the Linux platform; one E2E: load the sample plugin used by those tests and call its exported function through `Application`.

## C8: Debug socket and screenshots

Implement `SCDBG1` framed protocol over a Unix stream socket (`debug.socket`) and `tcp:127.0.0.1:PORT` (`--debug-tcp PORT`, loopback only). Reuse `debug_protocol.hpp` (ESP-free? V1) for framing and `DebugProtocol` commands; implement the commands the debug client needs for: `info`, `screenshot`, `input` (inject), `trace`, per `docs/esp32-debug-interface.md`. Console commands must work with `--machine` (R6): add cases in `ShellText::execute_machine` and `firmware/tests/host/sd_shell.test.cpp` only if new commands are introduced (they should not be; reuse).
Verify: `python3 firmware/tools/debug_client.py --port unix:...`/`tcp:127.0.0.1:PORT` (check the client's accepted forms with `--help`) returns `info` JSON with `boot_mode`-like fields and a screenshot file that decodes. If the client does not support Unix sockets, use `tcp:`.

## C9: Process model, signals, exit codes

`main.cpp`: parse flags (`--config`, `--version`, `--headless`, `--test-input PATH`, `--debug-tcp PORT`, `--log-json`), start `Application`, run until `SIGTERM`/`SIGINT` (graceful stop with a 5 s watchdog then `_exit(1)`), `SIGHUP` reloads nothing (documented). Exit codes: 0 normal stop, 2 configuration error, 3 display unavailable, 4 content root unusable, 75 requested restart (so the unit uses `RestartForceExitStatus=75`), 76 requested switch to desktop (G2). Logging JSONL to stderr (journal picks it up) with level filter; no secrets.
Verify: scripted test: start headless, send SIGTERM, exit 0 within 5 s, no thread left (ASan leak check); bad config exit 2 with one `error` JSON line.

## C10: Machine adapter wiring

`transport_native.cpp` is D's output; here only wire `TransportPort` into the Application and confirm `serial_electrically_confirmed` flows from config (default false). With false, opening a serial/UART profile must fail with the same error code the ESP uses (`transport.cpp:107`). Cross-check by the E1 contract test.

## C11: Phase C closing checks

1. `ni-build` job runs: unit + contract tests (ASan+UBSan), headless E2E (boot, three viewports, navigate by FIFO input, screenshot, SIGTERM), aarch64 build of the executable.
2. `file` on the aarch64 binary; `readelf -d` lists NEEDED libs; record them: they become the image's package list (F2).
3. Size report: binary size stripped, per preset.
4. Update `native-linux-dev`/`pi4`/`pi5` manifests: `qualification.build` and `host_tests` statuses with receipt ids; `hardware` stays `unverified`.
5. `CHANGELOG.md` `[Unreleased]` Added: Linux host (headless/SDL/DRM) and ports.
Done when all receipts are in the status log and checklist items C0-C11 are checked.

## Addendum: C1 split and missing Verify/Done lines

C1 is executed as five separate tasks, each with its own contract test and receipt: C1a `sys::` (time, task id, heap, restart: test that `now_us` is monotonic and `restart()` exits 75 in a forked child),
C1b `Executor`, C1c `Settings`, C1d `Volume`, C1e `ContentFiles` root wiring. The Verify text of C1 applies to the matching part.
- C3 Verify: `rg -n "RGB565" native/linux` has no hits outside comments; the headless frame dump format field equals `xrgb8888`. Done when the paint README fragment exists and both hold.
- C10 Verify: contract test case "serial profile rejected while `machine.serial_electrically_confirmed` is false for a non-USB path, accepted for `/dev/ttyACM0` on the fake". Done when it passes.
- If a C task fails: read the full error, fix the cause (never lower the gate); if a ported header from phase B turns out to still pull an ESP type, add it to B0's allow-list problem list, fix it in the header (that is phase B work, note it in the status log), then continue.
