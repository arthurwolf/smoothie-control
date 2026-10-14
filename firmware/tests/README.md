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
monotonic clock, task delay and ESP error naming. They deliberately do not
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

The content-import suite executes the actual importer and canonical path parser
against an in-memory storage double. It checks admission before disk mutation,
transaction ownership, traversal/offset rejection, failed-write retry and abort
preservation. Finish/seal tests now link the actual manifest decoder and exercise provenance/seal failure and retry, inventory mismatch and terminal ownership. Real FAT publication remains unqualified. Its
provenance regression failed before the control-byte admission fix.

A complete firmware suite must additionally cover storage/update failures,
transport callbacks, editor/dialog routing, teardown and suitable emulation.
The first host suite does not establish those gates.

`host/revision_store.test.cpp` executes actual production storage against real isolated POSIX files. OpenSSL supplies real SHA256 (checked against a known vector); only SD mounting, free-space reporting and FatFs Unicode folding are substituted. The default production mount point is retained; the store owns the test-supplied mount path. This can qualify journal corruption/readback logic, not FAT power-interruption durability or actual SD removal.

OTA suites execute the production update state machine with a declared SDK flash double and real SHA256, including disabled gates, corrupt readback, cancellation, consumed-handle cleanup and all six rollback-health requirements. Signed approval tests use ephemeral in-memory RSA keys and independently constructed literal transcripts; the OpenSSL adapter verifies actual signatures and altered fields. These tests do not claim SDK flash, secure boot or target cryptographic behavior. Authorization tests cover exact owner/intent/policy/session/expiry/revocation and entropy collisions. Settings tests execute the production codec with an explicit NVS double, checking future/corrupt-record preservation, namespace separation, commit failure and readback.

Profile tests compile unconfigured, original-touch and B selection independently, preserving unknown B wiring. Admission uses the SDK GPIO validity mask and eight-bit expander limit. Input tests execute production touch/button/encoder/joystick normalization with explicit GPIO/I2C/ADC doubles and test-only attachment profiles, including session/neutral-release fences and failed teardown retries. They establish event logic, not electrical timing or real sensors. `tooling/test_validation_boundaries.py` uses `SC_VALIDATION_SCRATCH` pointing to an existing marked scratch folder and performs no compilation/network work.


Endpoint tests compile the HTTP parser from the checksum-verified ESP-IDF5.5.2 dependency cache; prepare that cache through the target job before running the full host suite. They exercise production URI admission with no DNS or socket use, including bracketed IPv6 syntax, invalid ports/escapes and control bytes. Network lifecycle tests execute production station ownership with explicit synchronous SDK callback/error doubles; they do not establish real event-loop scheduling, radio or socket behavior.


Executor host tests substitute FreeRTOS tasks with actual host threads and notifications/semaphores with mutexes and condition variables. They cover bounded saturation, cancellation and draining, startup allocation failures, restart refusal and concurrent submit/stop. They cannot establish real FreeRTOS priorities, multicore scheduling, stack usage or watchdog behavior; the SDK Unity app is the target execution gate.


Use `remote_validate.py host --suite executor` for the focused executor gate. `remote_validate.py qemu` builds/runs only the SDK Unity app, independently of the complete application target. Its library dependencies and component cache live in marked task-owned remote scratch. IPv6 URI admission is available only when the target SDK enables IPv6; host IPv6 syntax checks do not imply that firmware configuration can connect IPv6. The Unity app checks that compiled capability explicitly.
