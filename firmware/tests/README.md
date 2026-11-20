# ESP32 firmware qualification tests

The tests extend the completed source-writing grant; they are not hardware
qualification. Do not flash, open a serial device or connect to a controller.

## Host primitives

`host/run.sh` compiles actual `sc_platform/base.hpp` and
`system/allocation.cpp` with AddressSanitizer and UndefinedBehaviorSanitizer
inside the installed `ni-build arm` whole-job remote route. Its name reflects
the dispatcher's available C/C++ shell route; this suite uses the remote Ubuntu
host compiler, not the Arm or ESP32 instruction set. The compiler banner and
source manifest in the receipt identify the actual compiler/input.

The small headers in `host/include` substitute only capability allocation,
monotonic clock, task delay and ESP error naming for the primitive suite. The
additional suites use the explicit driver doubles described below. They do not
simulate the ESP-IDF scheduler, peripheral drivers, PSRAM, DMA or electrical
behavior. Tests execute the production queue/operation/diagnostic/allocation
code, including real host threads and condition variables. They catch loss of
terminal queue reservation, payload-limit bypass, reordered/misowned payloads,
missed producer wakeup, cancellation of an accepted commit, duplicate terminal
completion, unbounded diagnostics, leaked secrets and leaked emergency reserves.

Use `firmware/tools/remote_validate.py host --task-dir ABS_MARKED_SCRATCH_DIR`
for a fresh attempt. It refuses an unmarked/non-scratch output directory and an
existing attempt. Its `--probe` mode is a boot/process-aware Ilium monitor.
Compilation runs only on ni-vm through the installed dispatcher, with hashed
source and returned artifacts. The runner's exit also requires dispatcher
cleanup, separately from the test binary's exit.

## Control schemes, hints and decorations

`host/inputs.test.cpp` executes the production `Inputs` mapping of
`contracts/spec/controls-and-indicators-v0.1.md` section 2 against GPIO/ADC
doubles: encoder detents to `focus_next`/`focus_previous` (source encoder) with
the push button as `activate`; the two-button chord (Next and Click held
together send one `back` when the second goes down; neither single event is
sent until both are released; a session change mid-chord fences it); directional
buttons and the joystick as `focus_move` with repeat; and `derive_controls()`
for each attached-hardware combination. It also replays identical timestamped button edges at polling periods from 5 ms to 1 s (gesture kinds and event timestamps must not change), checks held-at-boot arming, the admitted-event count returned by `poll()`, and touch-read back-off. `host/button_gesture.test.cpp` isolates the hold thresholds, `ButtonDebouncer` and the bounded `ButtonEdgeCapture` queue (order, edge times, overflow, teardown). `host/board_profiles.test.cpp` pins the
profile scheme (original touch panel: `two_button`, others: `none`) and
`host/display.test.cpp` pins the dirty-region repaint gate (only consecutive
revisions of the same screen repaint the padded engine rectangles; anything else
repaints the whole surface). The ESP-IDF case
`headless LVGL paints engine decorations with exact alpha and bounded partial
repaint` (run by `remote_validate.py qemu`) renders disabled `decoration` canvases
with real LVGL: `#rrggbbaa` fills and strokes blend at their own alpha (not halved
like a disabled control), a 180..360 degree ring paints only the upper half, and a
partial repaint flushes a few thousand pixels yet is pixel-identical to a full one.
Hardware behaviour of the buttons, hints and animation rate is not covered.

## Component discovery

`PYTHONDONTWRITEBYTECODE=1 python3 firmware/tests/tooling/test_component_resolution.py`
checks the real directory links ESP-IDF consumes. It caught all four aliases
escaping the repository before they were corrected. This is an executed path
resolution regression, not a source-string assertion.

## ESP32-S3 target

`firmware/tools/remote_validate.py target --task-dir ABS_MARKED_SCRATCH_DIR`
requests a real target build inside the remote dispatcher. The job obtains the
ESP-IDF 5.5.2 release archive including its submodules, reports archive hashes,
installs tools in a locked task-owned remote scratch cache, obtains WAMR 2.4.4, and builds a private copy. Python3.12.15 and SDK archives are checksum verified; CMake3.30.5 and Ninja1.11.1.4 are pinned, with Ninja limited to16 jobs. The cache is removed at final handoff; it never replaces remote system Python.
Canonical component aliases are reconstructed in the private copy. Managed
component installation and all generated configuration/build artifacts stay in
the remote job; only selected final artifacts are returned. The job never
flashes or runs a physical device. A target build does not prove display, input,
SD, UART, Wi-Fi, audio, memory availability, power-loss recovery or OTA behavior.

The folder-import tests (`host/folder_import.test.cpp`, run in the `catalogue`
suite) execute the actual `FolderImport` and canonical path parser against an
in-memory storage double. They check admission before disk mutation,
traversal/offset rejection, failed-write retry, abort preservation, and that a
rejected or aborted upload leaves the existing folder untouched. Publication
checks that `package.yaml` and `interface.yaml` decode and that the interface id
equals the folder name; there is no manifest. Real FAT behavior remains
unqualified. (The earlier content-import suite with manifest/seal checks was
deleted with the revision store.)

A complete firmware suite must additionally cover storage/update failures,
transport callbacks, editor/dialog routing, teardown and suitable emulation.
The first host suite does not establish those gates.

`host/volume.test.cpp` (suite `volume`) executes the production `Volume` (mount/unmount, root access, root file reads) against real POSIX files, and `host/content_files.test.cpp` (suite `content-files`, run under AddressSanitizer and UBSan) executes `ContentFiles` (atomic writes, write sessions, rename, remove, change events with origin). Only SD mounting, free-space reporting and FatFs Unicode folding are substituted. `host/interface_catalogue.test.cpp` covers the folder scan, boot candidate order and boot trial. These can qualify path and replacement logic, not FAT power-interruption durability or actual SD removal. `tooling/check_sd_writes.py` (suite `sd-writes`) fails the run when any code under `/sd` or `/flash` writes outside `ContentFiles`.

OTA suites execute the production update state machine with a declared SDK flash double and real SHA256, including disabled gates, corrupt readback, cancellation, consumed-handle cleanup and all six rollback-health requirements. Signed approval tests use ephemeral in-memory RSA keys and independently constructed literal transcripts; the OpenSSL adapter verifies actual signatures and altered fields. These tests do not claim SDK flash, secure boot or target cryptographic behavior. Authorization tests cover exact owner/intent/policy/session/expiry/revocation and entropy collisions. Settings tests execute the production codec with an explicit NVS double, checking future/corrupt-record preservation, namespace separation, commit failure and readback.

Profile tests compile unconfigured, original-touch and B selection independently, preserving unknown B wiring. Admission uses the SDK GPIO validity mask and eight-bit expander limit. Input tests execute production touch/button/encoder/joystick normalization with explicit GPIO/I2C/ADC doubles and test-only attachment profiles, including session/neutral-release fences and failed teardown retries. They establish event logic, not electrical timing or real sensors. `tooling/test_validation_boundaries.py` uses `SC_VALIDATION_SCRATCH` pointing to an existing marked scratch folder and performs no compilation/network work.


Endpoint tests compile the HTTP parser from the checksum-verified ESP-IDF5.5.2 dependency cache; the full/transport host runner restores that cache automatically under the shared target-job lock. They exercise production URI admission with no DNS or socket use, including bracketed IPv6 syntax, invalid ports/escapes and control bytes. Network lifecycle tests execute production station ownership with explicit synchronous SDK callback/error doubles; they do not establish real event-loop scheduling, radio or socket behavior.


Executor host tests substitute FreeRTOS tasks with actual host threads and notifications/semaphores with mutexes and condition variables. They cover bounded saturation, cancellation and draining, startup allocation failures, restart refusal and concurrent submit/stop. They cannot establish real FreeRTOS priorities, multicore scheduling, stack usage or watchdog behavior; the SDK Unity app is the target execution gate.


Use `remote_validate.py host --suite executor` for the focused executor gate. `remote_validate.py qemu` builds/runs only the SDK Unity app, independently of the complete application target. Its library dependencies and component cache live in marked task-owned remote scratch. IPv6 URI admission is available only when the target SDK enables IPv6; host IPv6 syntax checks do not imply that firmware configuration can connect IPv6. The Unity app checks that compiled capability explicitly.

`--suite interactions` links the actual dialog/editor implementation. Presentation, font measurement and shutdown are explicit in-memory doubles. Its59 checks cover modal ownership/re-entry, UTF-8 composition/replacement, numeric validation and canonical input completion; they do not execute drawing or decoding. `display/dialog.cpp` was extracted without changing its behavior so these routes can be qualified independently of rendering.

`--suite transport` links production transport, endpoint parsing, network ownership and executor against deterministic HTTP/WebSocket/UART doubles. It never opens a socket or device. `--suite display` links production panel lifecycle, frame admission, byte swapping and flush completion with explicit LVGL/LCD/board/asset doubles. These suites qualify callback, delivery and resource ownership logic, not SDK driver behavior or physical peripherals.

The SDK app additionally contains a target-mbedTLS approval test using an independently signed, public-only test vector, and a headless LVGL pixel test. The latter links actual render/present/editor/dialog code and real LVGL software drawing; only display attachment/teardown and asset lookup are substituted. It checks RGB565 color, clipping, the round viewport mask and text measurement. No raster decoding or physical display claim follows. Receipt `af76da78055f4eaf839e9c94ccfe76b1` executes all eight named SDK cases with zero failures and verified remote cleanup. WHOLE_ARCHIVE retains the test translation units; the runner rejects missing/duplicated cases even if Unity exits successfully.
