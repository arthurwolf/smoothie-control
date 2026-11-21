# Pi targets, phase 0: verify first (V1-V12)

Part of `docs/plan/2026-11-21-pi-targets-00-index.md` (read its section 9 rules first). Every task here is
read-only or produces a measurement; none edits product code. Each appends one section `## V<n>` to
`docs/plan/2026-11-21-pi-targets-findings.md` (create it with the heading `# Findings (append only)`), containing:
the exact commands run, the raw result (trimmed), the DECISION taken by the rule given in the task, and the date.
Later tasks cite "findings V<n>". If a decision differs from the index's decision table, edit the table row and add the
reason there.

All local read commands use `rg -l`/`rg -c` before `rg -n`, bounded output. Remote commands go to `ni-vm` only; never
to the `ni` host alias.

## V1: Port-coupling inventory (decides DEC-1, DEC-2 and the order of Phase B)

Depends on: none. Files: read `firmware/main/*.cpp|hpp`, `firmware/components/sc_platform/**`.

Steps:
1. For each class member of `Application` (`firmware/main/composition.hpp:71-121`: `Board, Diagnostics, Volume,
   Settings, Network, AssetCache, Renderer, Power, Inputs, Audio, FirmwareUpdate, WifiStartupRetry, Transport`, plus
   `Executor` instances such as `transport_worker_`; list any member the grep missed with
   `rg -n "^\s+\w[\w:<>]*\s+\w+_(;|\{|\()" firmware/main/composition.hpp`), produce one table row:
   class, header path, ESP/LVGL/FreeRTOS types in the header (`rg -n "esp_|freertos|nvs_|sdmmc|driver/|lv_|i2c_|uart_|TaskHandle|QueueHandle|SemaphoreHandle|CONFIG_" <header>`),
   number of call sites from `composition.cpp` and `host_services.cpp` (`rg -c "board_\.|store_\.|settings_\.|..."` per member),
   whether any call is on a per-frame or per-input-event hot path (read the call sites), and whether the class is
   constructed by value (member) or through `unique_ptr`.
2. For each of the 120 ESP-matching lines of `composition.cpp` (`rg -n "esp_|freertos|FreeRTOS|CONFIG_|nvs_|lv_|driver/|TaskHandle|xTask|xQueue|ESP_LOG" firmware/main/composition.cpp`)
   classify as: time, task id, heap stats, delay, restart/reset reason, OTA/firmware, VFS info, logging, `CONFIG_` guard.
   Count per class. Same for `host_services.cpp`, `app_main.cpp`, `sd_firmware.cpp`, `content_background.cpp`.
3. Inventory the existing host-test fakes: `ls firmware/tests/host/include firmware/tests/host/*_fakes`, and for
   `display.test.cpp` read lines 1-60 and the `g++` line in `firmware/tests/host/run.sh:311`. Record which ESP symbols
   are already faked and how (header-only no-ops vs behaviour).
4. Precedent: read `firmware/components/sc_platform/board/board.cpp` and `storage/volume.cpp` for the
   `CONFIG_SC_BOARD_EMULATED` path (emulated board draws into a framebuffer; `emulated_sd.cpp` serves a host directory
   over UART1) and note which seams it already crosses.
5. Optionally measure feasibility of a functioning-shim approach (alternative M1): list the DISTINCT ESP/FreeRTOS
   symbols used by every `.cpp` that Phase C would share (everything except `display/panel.cpp`, `sh8601.cpp`,
   `axs15231b.c`, `board/*`, `storage/volume.cpp` SD mount, `storage/settings.cpp`, `transport/*`, `input/inputs.cpp`,
   `system/executor.cpp`). `rg -o "\b(esp_|nvs_|xTask|xQueue|xSemaphore|vTask|heap_caps_|uart_|i2c_|lv_)\w+" -h <files> | sort | uniq -c | sort -rn`.

Decision rule: DEC-1 stands (per-class ports, shared `Application`) if the distinct-symbol list is larger than 60 or
touches peripherals (uart, i2c, nvs, sdmmc, lcd) outside the classes listed in DEC-1's class table. If it is <= 60 and
only time/task/heap/delay/log/OTA families remain after the classes are ported, DEC-1 stands and B1 (system wrapper)
covers them. Choose M1 (functioning FreeRTOS/ESP shim, no port refactor) only if it removes >= 80 % of the port work
AND ESP-IDF's own `linux` target or the FreeRTOS POSIX port is shown to cover tasks, queues, semaphores, and `nvs`
(then record how, with a compiled proof on ni-vm). Otherwise M1 is rejected and recorded.

Done when: the findings section holds the per-class table (it becomes the Phase B work order), the classification
counts, the fakes inventory, and the recorded decision.

## V2: Baselines (before anyone edits ESP32 code)

Depends on: none. Needs ni-vm.

Steps:
1. Record `git rev-parse HEAD`, `git status --short | wc -l`, and the list of dirty files under `firmware/` and
   `native/` (other agents' hunks; do not touch).
2. Host suite baseline: `python3 firmware/tools/remote_validate.py host --task-dir
   /media/arthur/build/smoothie-control-pi-v2/host-baseline --suite all` (mark the scratch dir as the guide says; the
   command refuses an unmarked directory; use `ilium progress` per R13). Expected: all suites pass (last logged:
   32). Record failures verbatim; failures that exist before any change are "baseline failures" and are excluded from
   later gates only if listed here with their cause.
3. Firmware size baseline per confirmed board: `python3 firmware/tools/remote_validate.py target --task-dir
   /media/arthur/build/smoothie-control-pi-v2/target-<board> --confirmed-board-profile <id>` for each of the four ids in
   FACT-15, plus `--size-optimized` for one board, plus `qemu`/`emulate` for the emulated board
   (`python3 firmware/tools/remote_validate.py emulate --task-dir ...`; read `docs/emulator-guide.md` first). Record the
   returned application image size, flash and RAM numbers (the `size` output in the receipt) and the receipt ids.
4. Native core baseline: `python3 native/core/qualification/run_remote.py --out <fresh dir> --sanitize`. Record
   pass counts (last logged: conformance 262/262).

Done when: a baseline table (board, image bytes, flash used/free, internal RAM, receipt id) and the baseline failure list
exist in findings. Phase B gates compare against it.

## V3: ni-vm toolchain and aarch64 route (decides how the Pi binary is built)

Depends on: none.

Steps (all over `ssh ni-vm`, read-only):
1. `ssh ni-vm 'bash -lc "uname -m; cat /etc/os-release | head -3; which cmake ninja make g++ clang++ aarch64-linux-gnu-g++ qemu-aarch64-static mmdebstrap debootstrap bdebstrap genimage podman docker; ls /data/emsdk | head; ls /proc/sys/fs/binfmt_misc 2>&1 | head; id; sudo -n true 2>&1 | head -1; df -h /data | tail -1"'`
   (the earlier non-interactive probe found no cmake/ninja/aarch64 compiler; a login shell may differ).
2. Read how an existing `ni-build arm` script obtains its toolchain (`native/wasm/build.sh` sources emsdk;
   `native/core/qualification/run.sh` for the host compiler and any CMake download pinned by SHA-256, see
   `firmware/components/sc_machine/README.md` "SHA-256-pinned CMake 4.4.4 only inside the temporary remote job").
   The same pattern (pinned download inside the job, in the job's scratch) is how to obtain CMake/Ninja without an
   install.
3. aarch64 options, evaluated in this order; pick the first that works and record the proof:
   (a) `clang++` with `--target=aarch64-linux-gnu --sysroot=<trixie arm64 sysroot>` and `-fuse-ld=lld`;
   (b) `g++-aarch64-linux-gnu` plus the same sysroot; (c) native build under `qemu-user` chroot (slow, last resort).
   The sysroot is a Debian 13 (trixie) arm64 root with `libc6-dev libstdc++-14-dev libdrm-dev` (and `libasound2-dev` if audio is
   built): produce it inside a job with `mmdebstrap --variant=minbase --arch=arm64 --include=... trixie sysroot.tar
   <mirror>` if qemu-user/binfmt is available, otherwise by extracting the `.deb` files for those packages with
   `dpkg -x` (no execution needed) and recording package names/versions/SHA-256 of each `.deb`.
4. Proof job: build a 5-line C++ program (uses `<thread>`, `<cstdio>`, links libdrm) for aarch64 as an `ni-build arm`
   job; `file` on the result must say `ELF 64-bit LSB ... ARM aarch64`; if `qemu-aarch64-static` exists, run it.

Decision rule: record the chosen route as `PI_TOOLCHAIN=<a|b|c>` plus the exact job script; if nothing works without
`sudo`/package installs, add the exact needed commands to the user-only list (index section 7, item 4) and continue
Phase C with the x86_64 dev preset, which needs only the host compiler. Never fall back to a local compiler.

Done when: findings contain the proof job's receipt id (or the blocker plus the exact install commands).

## V4: Content loading on Linux (decides Task C6)

Depends on: none.

Steps:
1. Read `docs/plan/2026-11-20-compiled-screens-plain-folders.md` sections "Target design" 3.1, 3.3, 3.5 and Phase 4
   headings; read its status log tail. Record: is `NativeCompilerBackend` (Phase 4) implemented? Check
   `rg -n "target_key|compile_screen|NativeCompilerBackend|CheckedSet" native firmware --glob '*.{hpp,cpp}' -l`.
2. Read `firmware/components/sc_platform/include/sc_platform/content_files.hpp` and `interface_catalogue.hpp`
   (zero ESP tokens): does `ContentFiles` take an absolute root, and which filesystem calls does `content_files.cpp`
   use (POSIX `open/rename/fsync` or ESP VFS)? A Linux root can be supplied if only POSIX is used.
3. Decide the loading mode for Phase C: "YAML decode" (current runtime) vs "packs".

Decision rule: until Phase 4 of the compiled-screens plan is verified, the Linux host uses the same path the ESP32
uses today (whatever `composition.cpp` does at HEAD) with `ContentFiles` rooted at the Linux content directory; it
adopts packs only through the shared code when that plan lands, using the display's runtime viewport key. Record
which `Application` content methods are involved so C6 can cite them.

## V5: LVGL on Linux and RGB565 assumptions (decides renderer split in B7-B9 and C3)

Depends on: none.

Steps:
1. Record the LVGL configuration the firmware builds with: `rg -n "LV_|LVGL" firmware/sdkconfig.defaults
   firmware/sdkconfig.esp32s3.defaults firmware/CMakeLists.txt` and `firmware/components/sc_platform/system/lvgl_allocator.cpp`
   (custom allocator), `CONFIG_LV_*` values (fonts, draw units, image decoders: PNG/JPEG/SVG? `rg -n "lv_(png|lodepng|tjpgd|svg|font_)" firmware/components`).
2. List every RGB565/pixel-format assumption: `rg -n "RGB565|rgb565|LV_COLOR_FORMAT|uint16_t|565" firmware/components/sc_platform/display/*.cpp
   firmware/components/sc_platform/display/*.hpp firmware/components/sc_platform/include/sc_platform/{renderer,rgb_scanout,dirty_bands,draw_extent}.hpp`.
   For each: file:line, purpose (panel transfer, asset compaction `AssetCache::Entry::compact` in `raster.cpp`, direct
   capture for debug screenshots, dirty-band strip size in bytes). Mark each "ESP panel only" or "paint path shared".
3. Pin LVGL for Linux: download `https://github.com/lvgl/lvgl/archive/refs/tags/v9.2.2.tar.gz` into a task scratch
   directory, compute SHA-256, confirm that `src/drivers/display/drm/lv_linux_drm.c`, `src/drivers/evdev/lv_evdev.c`,
   `src/drivers/sdl/lv_sdl_window.c` exist in it, and confirm that `lv_conf_template.h` has `LV_USE_LINUX_DRM`. Record
   the SHA-256; this value goes in `native/linux/third_party/lvgl.lock` (C2). The repository must not fetch at configure
   time (the CMake manifest rule in `native/core/README.md`): the build script downloads by hash inside the job.
4. libdrm: on ni-vm `ls /usr/include/libdrm /usr/include/xf86drm.h 2>&1`; record how headers are provided (system
   package, or the V3 sysroot).

Decision rule: DEC-3 (32-bit) stands unless step 2 shows the paint path (not panel transfer) hard-codes 16-bit in more than
10 places; in that case B7 must first introduce a `PixelFormat` constant used by both. Record the list as B7's work order.

## V6: Capability keys inventory (feeds A3)

Depends on: none. Run: `rg -n "capabilit" contracts packages/contracts/src firmware/main firmware/components/sc_machine firmware/components/sc_plugins native/core/src --glob '!*.json' | head -80`
and read `contracts/spec/serialized-fields-v0.1.md` line 14, `composition.cpp:661-666`, `composition.cpp:738-760`
(plugin policy), `packages/browser-platform/src/platform/capability_inventory.ts`, and
`firmware/components/sc_machine/src/capabilities.cpp`.

Deliverable: a table of every capability key in use: name, where set, who reads it, meaning, and the target(s) that
set it true today. A3 builds the closed registry from this table, not from guesses.

## V7: Transport event contract (feeds D4-D6, E1)

Depends on: none. Read fully `firmware/components/sc_platform/transport/transport.cpp` (554 lines),
`transport.hpp`, `firmware/components/sc_machine/include/smoothie_control/machine.hpp` and the contract types
`OpenTransport`, `WriteBytes`, `WebsocketSend`, `HttpRequest`, `CloseTransport`, `MachineEvent` in
`contracts/native/include/smoothie_control/contracts.hpp`, plus `packages/browser-platform/src/transport/*.ts` and the
tests under `packages/browser-platform/src/test/`.

Deliverable: a table "operation x situation -> exact MachineEvent sequence": open success/failure/timeout, write
partial/overflow, inbound bytes chunking (limits from `TransportLimits`), websocket text frame, binary frame,
fragmented frame, ping/pong, close from remote, close from local, `cancel(key)`, `shutdown()`, HTTP success/non-2xx/
oversize/timeout, error codes and messages, what is `terminal_reported_` / `opened_reported_`, ordering rules, how
`RequestKey` and `connection_key_` are used, the bounds (`TransportLimits` fields). Also note which behaviours the
browser transports implement differently. This table is the single specification the Linux transports (D) are
written against and the source of the shared fixtures in E1.

## V8: Does the machine service pace serial writes one line per `ok`? (decides D5/D6 flow-control task)

Depends on: none. Read `firmware/components/sc_machine/src/machine_service.cpp`, `command_arbiter.cpp`,
`delivery_state.cpp`, `protocol/gcode_serializer.cpp`, `protocol/response_assembler.cpp`, `request_policy.cpp`, and
`native/machine/tests/` (or `firmware/components/sc_machine/tests/machine_tests.cpp`) for a test that sends several commands over a serial profile.

Question and decision rule: when one operation contains several `WireCommand`s, are all of them emitted in one
`WriteBytes` burst, or is the next line written only after the previous `ok`? Smoothieware's hardware UART has no flow
control (FACT-18), so a burst can overrun it. If the service already paces one command per `ok`, record where and write
the protocol into the transport doc. If it does not, record this as a pre-existing latent issue for the ESP32 UART
too, and implement pacing as an option on serial profiles in `sc_machine` in task D5 with parity in
`packages/machine` (cross-language parity tests exist: "fifteen matching cross-language turns", `native/machine`
README); do not paper over it in the Linux transport.

## V9: Smoothieboard UART/USB facts (blocks only the wiring documentation)

Depends on: none. Use web sources (primary first): https://smoothieware.org/uart,
https://smoothieware.org/smoothieboard-v1-specifications, the Smoothieboard v1 and v2 hardware repositories and
schematics, the Smoothieware config docs for `uart0.baud_rate`, `second_usb_serial_enable`, and the v2 config for the
UART console. Deliverables: for each board (v1, v2) the connector name, pin order, voltage, which UART and which
Smoothieware function (console or debug) it exposes, default baud, USB CDC enumeration (`ttyACM*`, device ids), whether
DTR toggling resets the board. Cite URL + section. Anything not found stays "not found"; the Pi-side pin list in D3 uses
only the Pi side (GPIO14 TXD = physical pin 8, GPIO15 RXD = physical pin 10, GND = pin 6) until this task fills the
board side.

## V10: Pi display and device facts (feeds F4, G1)

Depends on: none. Read at execution time: https://www.raspberrypi.com/documentation/accessories/touch-display-2.html,
https://www.raspberrypi.com/documentation/accessories/display.html, and the Raspberry Pi kernel/overlay README
(`raspberrypi/linux` `arch/arm/boot/dts/overlays/README`) for the DSI overlays. Deliverables: for Touch Display 2 and the
original 7": native resolution and orientation, the exact `config.txt` lines or the statement that the display is
auto-detected, the touch controller and the kernel driver name, whether it works on Pi 4, Pi 5 and Zero 2, the
cable per model, how rotation is done in KMS (`video=` cmdline options, `panel_orientation`), whether the touch axes
rotate with it, DRM connector name (`DSI-1`), DRM plane formats if documented. Cite URLs. Anything not documented is
recorded as "check on hardware" in the G5 checklist.

## V11: `rpi-image-gen` in depth and the image build host (decides F1)

Depends on: V3 (binfmt and privilege facts).

Steps:
1. Read the repository docs the earlier read skipped: `docs/config`, `docs/layer`, `docs/execution` pages linked from
   `docs/index.adoc` at https://github.com/raspberrypi/rpi-image-gen, plus `examples/webkiosk/` (layers, `kiosk.service.tpl`,
   the AB image layout) and `examples/ota`, `examples/splash-screen`. Record: how a layer installs a binary and a
   systemd unit; how partitions (including a separate writable data partition) are declared; whether a read-only root or
   an overlay can be configured (if not, the fallback is the Debian `overlayroot` package or Raspberry Pi OS's overlay
   filesystem mode; record the one proven by documentation); supported device layers (pi4, pi5, zero2?).
2. Find what the build host must provide beyond ni-vm facts from V3: CAP_SYS_ADMIN (test `unshare --user --map-root-user
   --mount true` on ni-vm and on the local workstation), binfmt/qemu-user for arm64 (`ls /proc/sys/fs/binfmt_misc`), disk
   (4 GB+), network.
3. Image assembly is not compilation, but it needs disk and privileges; ni-vm is shared, so prefer it only if (1)
   and (2) pass without `sudo`. Otherwise candidates: the user's workstation (use `background-run`, scratch under
   `/media/arthur/build`), or an arm64 Raspberry Pi host (user-only).

Decision rule: record `IMAGE_HOST=<ni-vm|workstation|pi>` with the proof command output. If none works unattended, F1's
Verify uses the static audit level (L4) only and the user-only list gains "run the image build on X".

## V12: How a screen can ask the host to leave Smoothie Control (decides G2)

Depends on: none. Read the `Action` model in `contracts/native/include/smoothie_control/contracts.hpp` and the
spec `contracts/spec/contract-v0.1.md` / `content-format-v0.1.md` for existing host-level actions (interface choose,
restart, host command), the `Effect` list the host executes (`firmware/main/composition.cpp` effect routing), and the
web equivalent (`packages/browser-platform/src/composition/effect_router.ts`).

Decision rule: if a generic host operation effect exists (an effect that names an operation and is gated by a
capability), add the new operations `session.exit_to_desktop` and `session.set_boot_mode` through it. If every
action kind is closed, add one new action kind through the full contract path (JSON schema `contracts/schema`,
`packages/contracts` types, `contracts.hpp`, Wasm rebuild, manual page) in a single reviewed change, because the
contracts are hand-copied (see the Wasm plan, "Contracts"). Record the exact file list of that change.
