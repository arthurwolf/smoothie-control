# Pi targets, phase B: ESP32 port seams (behaviour-preserving refactor)

Part of `docs/plan/2026-11-21-pi-targets-00-index.md` (rules R1-R15, gates and stop rule in index section 8 apply to
EVERY task here). Depends on: V1 (per-class table), V2 (baselines), V5 (pixel-format list). Ownership:
`firmware/components/sc_platform/**`, `firmware/main/**`. Goal: after this phase every class that
`Application` (`firmware/main/composition.hpp`) holds has a public header free of ESP-IDF, FreeRTOS, LVGL and `CONFIG_`
tokens, so a second platform can implement it. ESP32 behaviour, flash and RAM stay within the index budget.

Mechanism per class (decision DEC-1; V1 may override per class, record it). THIS TABLE IS THE SINGLE SOURCE; the task texts below follow it:

| Class | Mechanism | Task | Linux counterpart (phase C) |
|---|---|---|---|
| system calls (time, task id, heap, delay, restart, log) | free functions `sys::` | B1 | `system/system_linux.cpp` |
| `Settings`, `Volume` | pimpl, concrete | B2 | `storage/settings_file.cpp`, `storage/volume_dir.cpp` |
| `Executor` | pimpl, concrete | B3 | `system/executor_linux.cpp` |
| `Transport` | abstract `TransportPort`; ESP class renamed `EspTransport` | B4 | `transport/transport_native.cpp` |
| `Inputs` | pimpl internally AND abstract `InputSource` port for the Application | B5 | `input/evdev_input.cpp` |
| `FirmwareUpdate`, `Power`, `Network`, `Audio` | abstract port each | B6 | stubs/ALSA |
| `Renderer` | pimpl (`RendererImpl`) plus `PaintTarget`/`PresentPort` ports | B7-B8 | `display/paint_*.cpp` |
| `Board` | `BoardDescription` (plain data) plus `BoardPort`; ESP `Board` stays concrete behind it | B9 | built from host config |

Dependency order inside the phase: `base.hpp` and `sd_select.hpp` first (B1 checks them; if either includes ESP or `board.hpp` types, port the
offending part there), then `Board` (B9) BEFORE B2 and B3 clear `storage.hpp`/`executor.hpp`, because `Volume` holds `Board&` and includes `board.hpp`
(storage.hpp:2,32). Execute in this order: B0, B1, B9, B2, B3, B4, B5, B6, B7, B8, B10, B11, B12. (Task numbers stay as named so references hold.)

- **Pimpl (value-like, concrete class kept)**: keep the class name and public methods; move ESP-typed members into
  `struct Impl` defined only in the ESP `.cpp`; hold `std::unique_ptr<Impl>`. Used where call sites construct the class
  by value and calls are hot or numerous: `Settings` (nvs handles), `Volume` (`sdmmc_card_t*`), `Executor`
  (`TaskHandle_t`, `SemaphoreHandle_t`), `Inputs`, `Board`.
- **Abstract port (coarse service, virtual)**: new pure-virtual interface in a new ESP-free header, the existing class
  becomes the ESP implementation. Used for services called at low rate: `Transport`, `Audio`, `FirmwareUpdate`, `Power`,
  `Network`, `Renderer` (frame-level, not per pixel).
- Hot paths (per frame, per pixel, per input sample, mutex-guarded queues) never gain a virtual call.
- Headers keep their include guard/`#pragma once`, namespace `smoothie_control::platform`, and names; callers change
  only where a type was ESP-specific.

Directory convention (new directories, nothing moved): ESP implementation files stay where they are. The Linux
implementations go in `native/linux/<area>/` (phase C). Shared, ESP-free logic stays in `sc_platform/include`.

Gate script (reuse for every task, named GATE in this file): run in this order, stop on first failure, record receipt
ids in the status log:
1. `python3 firmware/tools/remote_validate.py host --task-dir <scratch>/host-<task> --suite all`
2. `python3 firmware/tools/remote_validate.py target --task-dir <scratch>/target-<board> --confirmed-board-profile <id>` for the board(s) named in the task (first and last task: all four ids from index FACT-15)
3. `python3 firmware/tools/remote_validate.py emulate --task-dir <scratch>/emu` (read `docs/emulator-guide.md`; first frame and the existing scenario screenshots pass)
4. Size delta against the V2 baseline per board; note flash and internal RAM bytes (positive = more used).
5. `python3 -B tools/targets/targets.py boundaries` once phase A exists (informational here).

## B0: Guard rails before touching code

Depends on: V1, V2. Steps:
1. Add a host test `firmware/tests/host/public_headers_esp_free.test.cpp` (and a `run.sh` case, following how other
   `*.test.cpp` are registered, see the `g++` line pattern at `firmware/tests/host/run.sh:311`) that compiles a translation
   unit including each header from the "must be ESP-free" list below WITHOUT `firmware/tests/host/include` on the include
   path (so any `esp_*`, `freertos/*`, `nvs.h`, `sdmmc_cmd.h`, `driver/*`, `lvgl.h`, `sdkconfig.h` include fails the build) and
   with `-DSC_ESP_FREE_CHECK`. Start with the list EXPECTED TO FAIL for the classes not yet ported and keep an explicit
   allow-list in the test file; B1-B11 each remove entries; the list must be empty at the end of B11. List (headers in
   `firmware/components/sc_platform/include/sc_platform/`): `base.hpp, board.hpp, storage.hpp, executor.hpp, transport.hpp,
   input.hpp, renderer.hpp, audio.hpp, firmware_update.hpp, power.hpp, network.hpp, configuration.hpp, sd_select.hpp, diagnostic_configuration.hpp`
   (these names exist in that directory as of 2026-11-21; there is no `diagnostics.hpp`: find `Diagnostics` with `rg -n "class Diagnostics" firmware`; V1's table is authoritative for anything else).
2. Write the work order from V1 into the findings file as "Phase B order", sorted by (hot-path risk ascending, number
   of ESP types ascending).

Verify: the new test builds on ni-vm and FAILS exactly on the allow-listed headers; all other host suites unchanged.
Done when the allow-list equals V1's ported-class list.

## B1: `system.hpp` wrapper (time, task identity, heap, delay, restart, reset reason, log)

Depends on: B0. Files: create `firmware/components/sc_platform/include/sc_platform/system.hpp` (ESP-free) and
`firmware/components/sc_platform/system/system_esp.cpp`.

API (free functions in `smoothie_control::platform::sys`): `int64_t now_us()`; `uint64_t current_task_id()`;
`void sleep_ms(uint32_t)`; `struct HeapStats{size_t internal_free, internal_largest, external_free, external_largest, internal_total, external_total;}`
`HeapStats heap_stats()`; `[[noreturn]] void restart()`; `const char* reset_reason()`; `size_t stack_high_water()`;
`std::string app_description_json()` (version, project name, build id); `void log(int level, const char* tag, const char* text)`.
ESP implementation maps to `esp_timer_get_time`, `xTaskGetCurrentTaskHandle`, `vTaskDelay`, `heap_caps_*`, `esp_restart`,
`esp_reset_reason`, `uxTaskGetStackHighWaterMark`, `esp_app_get_description`, `ESP_LOG*`. Then replace the matching calls
in `composition.cpp`, `host_services.cpp`, `app_main.cpp`, `sd_firmware.cpp`, `content_background.cpp` (V1 step 2 lists
them). `esp_ota_*` and `esp_vfs_fat_info` belong to B6/B2.

Host fake: `firmware/tests/host/` already has fakes; add a trivial `system_host.cpp` under `firmware/tests/host/` so
suites that include the new header link.

Verify: GATE with board `waveshare-original-touch-185` only; `rg -n "esp_timer_get_time|xTaskGetCurrentTaskHandle|heap_caps_|vTaskDelay"
firmware/main` returns no hits except inside `system_esp.cpp`. Size delta must be within +0.5 KiB flash. Done when both hold.

## B2: `Settings` and `Volume` (storage.hpp)

Depends on: B1. Facts: `Settings` holds `nvs_handle_t ordinary_, secrets_` (storage.hpp:14); `Volume` holds `sdmmc_card_t* card_`
(line 34) and includes `<nvs.h>`, `<sdmmc_cmd.h>`.
Steps:
1. `Settings`: replace the two handles by `std::unique_ptr<Impl> impl_`; keep every public method and its serialized-worker
   comments; move `initialize/read/write/erase_if_equal/replace_if_equal/shutdown/~Settings` bodies unchanged into the ESP
   `.cpp` (find it: `rg -l "Settings::initialize" firmware`). Do NOT change semantics (compare-and-mutate stays one atomic
   step on the worker).
2. `Volume`: same for `card_`; the `friend` functions `interface_flash_mount/unmount` stay (declared in `storage.hpp`), they
   move to a header-private friend declaration only if they use `card_`; otherwise keep. Remove `#include <nvs.h>` and
   `<sdmmc_cmd.h>` from the header; add the ESP includes to the `.cpp` files that need them. The `with_root`/`with_readable_sd`
   family stays as is (std::function parameters are portable).
3. `FileInfo`, `StorageState`, `sha256_hex`, `make_content_files(Volume&)` stay in the header.
4. Update `firmware/tests/host/` fakes: the fake `nvs.h` and `sdmmc_cmd.h` are no longer needed by the header, but suites that
   exercise `Settings`/`Volume` (find with `rg -l "Settings|Volume" firmware/tests/host`) keep compiling.

Verify: GATE (boards `waveshare-original-touch-185` and `waveshare-349-bar`); `rg -n "nvs|sdmmc" firmware/components/sc_platform/include/sc_platform/storage.hpp`
returns nothing; entry removed from B0's allow-list. Done when green and size within +0.5 KiB/+64 B RAM per board.

## B3: `Executor`

Depends on: B1. Facts: `executor.hpp` holds `TaskHandle_t task_`, `SemaphoreHandle_t stopped_` and includes FreeRTOS headers; `BoundedQueue`
and `Operation` come from `base.hpp`.
Steps: pimpl the two handles; keep `Work` and the queue where they are if `BoundedQueue` is ESP-free (check `base.hpp`;
if not, port `base.hpp` first, listed separately by V1). Keep `entry(void*)` private static in the `.cpp`. Preserve the
stack-size and `external_stack` parameters and their comment. Linux adapter (phase C) implements `Executor` with
`std::thread` + condition variable; its contract tests (E1) assert: `submit` returns false when 32 are pending,
`run_sync` blocks until retired, `cancel` of a queued item prevents execution, `shutdown` joins, `finished()` flips.
Verify: GATE; header grep for `freertos` empty. Done when allow-list entry removed.

## B4: `Transport`

Depends on: B1, V7. Facts: `transport.hpp` has `uart_port_t`, `esp_http_client_handle_t`, `esp_websocket_client_handle_t`,
`QueueHandle_t` members; `transport.cpp` is 554 lines; the UART gate is `transport.cpp:107`.
Steps:
1. Define `class TransportPort` (pure virtual) in `include/sc_platform/transport_port.hpp` with exactly the public surface
   `Application` uses today (`rg -n "transport_->" firmware/main` and `transport.hpp`): `start`, `submit(std::shared_ptr<Operation>, ...effect...)`,
   `cancel(key)`, `shutdown()`, `events` callback, `limits()`. Do not invent methods.
2. Rename today's ESP class to `EspTransport : TransportPort` (file `transport/transport.cpp` unchanged except the class
   name and `override`). `Application` holds `std::unique_ptr<TransportPort>`; `composition.cpp:730-732` constructs `EspTransport`.
3. Move behaviour the Linux transports must share into an ESP-free `transport_common.hpp/.cpp`: limits checking, event
   ordering helpers (`opened_reported_`, `terminal_reported_`, one terminal event per key) taken from `transport.cpp` as V7 documents;
   `EspTransport` uses them too (refactor only when a test already covers it; otherwise copy the function, mark `// shared contract with native/linux`,
   and let E1's contract test pin both).
Verify: GATE; the existing transport host suite passes unchanged; header grep empty. Done when allow-list entry removed.

## B5: `Inputs`

Facts: `input.hpp` has `i2c_master_dev_handle_t`, ADC and FreeRTOS queue types; delivery is via `InputSink` to the engine's `InputEvent`
(index FACT-8). Steps: pimpl all ESP handles; keep `TouchCalibration`, `ButtonConfig`, `EncoderConfig`, `JoystickConfig`, `InputSink`
public and ESP-free (check they are). The touch-controller driver code (`cst816` etc.) stays in `.cpp`. The Linux `Inputs`
replacement (C5) is a different class implementing a smaller port `InputSource { start(InputSink&); stop(); }` defined
here in `input_port.hpp`; `Application` depends on the port. Per-sample paths stay non-virtual inside the ESP implementation.
Verify: GATE with boards that have touch and a bar board with encoder (`waveshare-349-bar`); the input host suites pass. Done when green.

## B6: `FirmwareUpdate`, `Power`, `Network`, `Audio`, `Diagnostics`

One sub-step per class, in this order, each its own commit-ready change with GATE (single board is enough for 3 of the 5):
- `FirmwareUpdate` -> abstract port `FirmwareUpdatePort` (`esp_ota_*` stay in the ESP class; Linux gets a stub returning
  `Status::unsupported` for every call; the UI path already checks a capability `update.firmware`, verify with V6 table).
- `Power` -> port; Linux: no-op, reports "mains" and unknown battery.
- `Network` -> port with exactly the methods `Application` calls (Wi-Fi join, status, address). Linux: reads `NetworkManager`/`ip`
  through `getifaddrs` for address only; Wi-Fi join returns unsupported (deferred, H list).
- `Audio` -> port; Linux: ALSA behind a build option, `NullAudio` default.
- `Diagnostics` -> keep concrete if ESP-free after B1; otherwise pimpl. Remove `CONFIG_SC_DIAG_*` uses by moving the choices into a
  `DiagnosticsConfig` struct filled in `app_main.cpp` on ESP.
Verify per class: header grep empty, host suites, GATE. Done when each allow-list entry is removed.

## B7: Renderer split, step 1 (separate paint from panel)

Depends on: V5. Facts: `renderer.hpp` includes LVGL, `esp_lcd_*`, FreeRTOS; `render.cpp` (877 lines) is LVGL drawing; `panel.cpp`,
`present.cpp`, `raster.cpp`, `sh8601.cpp`, `axs15231b.c` are panel/flush/RGB565 specifics.
Steps:
1. Define two ESP-free ports in new headers: `PaintTarget` (what the shared LVGL code draws into: a width, height, a pixel format enum
   `{rgb565, xrgb8888}`, a pointer-to-stride buffer lease `begin_frame()/end_frame(DirtyRect list)`) and `PresentPort`
   (hands a finished region to a panel or a KMS page flip). The engine-facing `Renderer` API (apply `RenderFrame`, capture screenshot,
   report `RendererStats`) stays and becomes ESP-free by holding `std::unique_ptr<RendererImpl>`.
2. Do not move `render.cpp` yet; only make `PaintTarget` the single place `render.cpp` obtains its buffer from. Record in findings
   every RGB565 assumption still inside `render.cpp` (V5 step 2 list) and fix those that are in the shared paint path by routing them
   through the format enum; `raster.cpp`'s `RGB565`/`RGB565A8` conversion becomes `convert_to(PixelFormat)` with a RGB565 implementation
   identical to today's.
3. `AssetCache::compact()` must compact into the target format; ESP keeps RGB565; the cache key includes the format.
Verify: GATE on all four boards (display paths differ); screenshot parity: the emulator's existing scenario screenshots are byte-identical
to the V2 baseline run (`firmware/tools/emulate_scenario_screens.py`, read its header; compare with `cmp`). Size within the index budget.

## B8: Renderer split, step 2 (shared LVGL core compiled for two platforms)

Depends on: B7. Steps: move the LVGL drawing sources that are free of panel code (per B7's list, expected: `render.cpp` and its helpers) so they can
be compiled both by ESP-IDF (`firmware/components/sc_platform/CMakeLists.txt` as today) and by the Linux CMake (phase C) from their
existing path. Add `lv_conf` knobs the Linux build needs as a `#if` free header `lvgl_options.hpp`, never `CONFIG_`.
Check by building these files in the host suite with real LVGL v9.2.2 on x86 (fetch pinned tarball by SHA from V5 inside the job) with
`LV_COLOR_DEPTH=32` and `=16`: add `firmware/tests/host/render_lvgl_depth.test.cpp` drawing a fixed `RenderFrame` (a rectangle, text via a
fake font measurement, an image) and asserting pixel values at 5 points for each depth.
Verify: that test passes at both depths; GATE (all four boards) unchanged. Done when allow-list entry for `renderer.hpp` is removed.

## B9: `Board`

Facts: `Board` owns panel, touch, PMIC, GPIO and reads `CONFIG_SC_BOARD_*`/`CONFIG_SC_BOARD_EMULATED`.
Steps: make the ESP-free part a `BoardDescription` (id, `PanelKind`, `TouchKind`, pin lists as plain integers, `NativeViewportHint` used only
to supply the initial viewport on ESP, `Capabilities`) and keep `Board` the ESP-typed hardware owner, accessed by the application through
`BoardPort { description(); power_*; reset_reason(); }`. `profiles.cpp` data already is plain data; move only what has ESP types.
Linux supplies a `BoardDescription` built from the display and a host config (C4). The viewport-from-board hint stays on ESP only.
Verify: GATE all four boards plus emulate; `rg -n "esp_|driver/" firmware/components/sc_platform/include/sc_platform/board.hpp` empty.

## B10: `configuration.hpp` and `CONFIG_` use in `composition.cpp`

Facts: `configuration.hpp` includes `<sdkconfig.h>` (about 60 `CONFIG_SC_*` uses in `composition.cpp`, mostly `BOARD_EMULATED`, `USB_COMPOSITE`,
`DEBUG_USB`, `S3_USB_LOCAL_ONLY`, size and limit constants). Decision DEC-2: keep the macros; the Linux build provides `native/linux/sdkconfig.h`.
Steps: (1) in `configuration.hpp` stop including `<sdkconfig.h>` at header level where the macros are not needed by the header; include it in
the `.cpp`. (2) Guard the two ESP-only blocks in `composition.cpp` that call ESP APIs not yet behind ports (USB composite/MTP start, OTA
trial confirmation, `esp_vfs_fat_info`) behind named private methods defined in a separate file `composition_esp.cpp` (ESP only) and
`composition_native.cpp` (Linux, phase C), so `composition.cpp` itself has no ESP include left (`rg -n "#include <(esp|freertos|driver|nvs)" firmware/main/composition.cpp` empty).
(3) Document the full list of `CONFIG_SC_*` symbols that `native/linux/sdkconfig.h` must define, with the value the Linux build uses and why (table in
findings): emulation 0, USB composite 0, debug USB 0, local-only 0, buffer sizes = the board's S3 defaults.
Verify: GATE; `composition.cpp` include grep empty. Done when `Application` compiles in the host suite against an ESP-free include path.

## B11: Host-side compile of the whole `Application`

Depends on: B1-B10. Steps: add `firmware/tests/host/application_compiles.test.cpp` that compiles `firmware/main/composition.cpp` (not links to a
real board) against only: the ESP-free public headers, fakes of the ports under `firmware/tests/host/port_fakes/` (in-memory Settings, Volume
directory, Executor on threads, TransportPort double, InputSource double, PaintTarget buffer), and `sdkconfig.h` from a new
`firmware/tests/host/include_native/sdkconfig.h`. Add one scenario: construct `Application`, start, push a touch, take a screenshot, stop.
This is the first run of the shared orchestrator without ESP-IDF and is the entry criterion for phase C.
Verify: the test builds and passes under ASan+UBSan on ni-vm. Done when it passes; record receipt id and the compile warnings list.

## B12: Phase B closing measurements and decision

Run GATE on all four boards, `qemu` emulation, the native core qualification (`run_remote.py --sanitize`) and the full host suite. Fill a table
in the status log: per board flash/RAM before/after, suites before/after. Apply the stop rule (index section 8): if the budget or suites criterion
is violated, write `docs/plan/2026-11-21-pi-targets-09-fallback-separate-linux-application.md` explaining M3 (a separate `native/linux`
`Application` reusing the ESP-free headers) and stop phase B. Also run the size comparison required by `/home/arthur/dev/smoothieware/CLAUDE.md`
only if firmware behaviour changed (it must not have; state "no behaviour change; sizes above").
Done when the table is in the log and the decision recorded.
