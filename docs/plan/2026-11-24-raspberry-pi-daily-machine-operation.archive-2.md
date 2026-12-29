# Raspberry Pi daily machine operation inventory

## Archived 2026-11-28

### Static navigation and action inventory

Reachability starts at each package entry and follows literal navigation across every YAML branch, including shared screens. This overapproximates runtime reachability. Controller-dependent branch evaluation, dynamic targets, permission verification, and host feedback still need the production-host checks.

#### cnc

132 screens reachable by literal links. Missing literal targets: none.

Capability keys referenced in visibility or enablement expressions: job.pause, job.resume.

Screens with explicitly disabled controls: alarms.yaml, cycles.yaml, filament.yaml, laser-focus.yaml, laser-material.yaml, leveling.yaml, machine-settings.yaml, media-load.yaml, pen.yaml, probe.yaml, shared/device-v1/responsive/wifi.yaml, tools.yaml.

| Operation or setting | Screen paths |
| --- | --- |
| Machine request: `console_command` | console.yaml |
| Machine request: `home` | homing.yaml |
| Machine request: `job_cancel` | cancel-confirm.yaml |
| Machine request: `job_list` | jobs.yaml |
| Machine request: `job_pause` | job.yaml, run-cnc.yaml |
| Machine request: `job_resume` | job.yaml, run-cnc.yaml |
| Machine request: `job_select` | jobs.yaml |
| Machine request: `job_start` | job-review.yaml |
| Machine request: `jog` | jog-axis.yaml, move-axis.yaml |
| Machine request: `query` | discovery.yaml |
| Machine request: `refresh_status` | alarms.yaml, axis-info.yaml, connection.yaml, job.yaml, live-inputs.yaml, live-job-time.yaml, live-power.yaml, observe-axis.yaml, probe.yaml, run-cnc.yaml, status.yaml |
| Machine request: `set_babystep` | babystep.yaml |
| Machine request: `set_output` | fan.yaml, heater-presets.yaml, output-setpoint.yaml, spindle.yaml |
| Machine request: `set_override` | override-adjust.yaml, override-overview.yaml |
| Machine request: `set_tool` | tool-detail.yaml, tools.yaml |
| Machine request: `set_work_offset` | coordinate-system.yaml, work-offset.yaml, zero-confirm.yaml, zero-work-origin.yaml |
| Machine request: `set_z_offset` | z-offset.yaml |
| Machine request: `stop` | stop.yaml |
| Host setting or command: `display.reduced_motion` | shared/gestures-v1/settings.yaml |
| Host setting or command: `ethernet.mode` | shared/device-v1/responsive/ethernet.yaml |
| Host setting or command: `favorites.add` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.down` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.kind` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.label` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.macro_id` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.path` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.remove` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.select` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.up` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `gestures.action` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.defaults` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.gap_ms` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.long_ms` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.levels` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.macro_id` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.path` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.value` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.values` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.slot` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.test` | shared/gestures-v1/settings.yaml |
| Host setting or command: `interface.select` | shared/device-v1/responsive/interfaces.yaml |
| Host setting or command: `network.connect` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `network.disconnect` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `network.scan` | shared/device-v1/responsive/wifi-networks.yaml, shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `network.test` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `pi_login.disable` | shared/device-v1/responsive/raspberry-login.yaml |
| Host setting or command: `pi_login.password` | shared/device-v1/responsive/raspberry-login.yaml |
| Host setting or command: `wifi.enabled` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `wifi.password` | shared/device-v1/responsive/wifi-networks.yaml, shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `wifi.ssid` | shared/device-v1/responsive/wifi-networks.yaml, shared/device-v1/responsive/wifi.yaml |

#### printer

132 screens reachable by literal links. Missing literal targets: none.

Capability keys referenced in visibility or enablement expressions: job.pause, job.resume.

Screens with explicitly disabled controls: alarms.yaml, cycles.yaml, filament.yaml, laser-focus.yaml, laser-material.yaml, leveling.yaml, machine-settings.yaml, media-load.yaml, pen.yaml, probe.yaml, shared/device-v1/responsive/wifi.yaml, tools.yaml.

| Operation or setting | Screen paths |
| --- | --- |
| Machine request: `console_command` | console.yaml |
| Machine request: `home` | homing.yaml |
| Machine request: `job_cancel` | cancel-confirm.yaml |
| Machine request: `job_list` | jobs.yaml |
| Machine request: `job_pause` | job.yaml, run-printer.yaml |
| Machine request: `job_resume` | job.yaml, run-printer.yaml |
| Machine request: `job_select` | jobs.yaml |
| Machine request: `job_start` | job-review.yaml |
| Machine request: `jog` | jog-axis.yaml, move-axis.yaml |
| Machine request: `query` | discovery.yaml |
| Machine request: `refresh_status` | alarms.yaml, axis-info.yaml, connection.yaml, job.yaml, live-inputs.yaml, live-job-time.yaml, live-power.yaml, observe-axis.yaml, probe.yaml, run-printer.yaml, status.yaml |
| Machine request: `set_babystep` | babystep.yaml |
| Machine request: `set_output` | fan.yaml, heater-presets.yaml, output-setpoint.yaml, spindle.yaml |
| Machine request: `set_override` | override-adjust.yaml, override-overview.yaml |
| Machine request: `set_tool` | tool-detail.yaml, tools.yaml |
| Machine request: `set_work_offset` | coordinate-system.yaml, work-offset.yaml, zero-confirm.yaml, zero-work-origin.yaml |
| Machine request: `set_z_offset` | z-offset.yaml |
| Machine request: `stop` | stop.yaml |
| Host setting or command: `display.reduced_motion` | shared/gestures-v1/settings.yaml |
| Host setting or command: `ethernet.mode` | shared/device-v1/responsive/ethernet.yaml |
| Host setting or command: `favorites.add` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.down` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.kind` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.label` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.macro_id` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.path` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.remove` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.select` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.up` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `gestures.action` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.defaults` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.gap_ms` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.long_ms` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.levels` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.macro_id` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.path` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.value` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.values` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.slot` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.test` | shared/gestures-v1/settings.yaml |
| Host setting or command: `interface.select` | shared/device-v1/responsive/interfaces.yaml |
| Host setting or command: `network.connect` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `network.disconnect` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `network.scan` | shared/device-v1/responsive/wifi-networks.yaml, shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `network.test` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `pi_login.disable` | shared/device-v1/responsive/raspberry-login.yaml |
| Host setting or command: `pi_login.password` | shared/device-v1/responsive/raspberry-login.yaml |
| Host setting or command: `wifi.enabled` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `wifi.password` | shared/device-v1/responsive/wifi-networks.yaml, shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `wifi.ssid` | shared/device-v1/responsive/wifi-networks.yaml, shared/device-v1/responsive/wifi.yaml |

#### laser

132 screens reachable by literal links. Missing literal targets: none.

Capability keys referenced in visibility or enablement expressions: job.pause, job.resume.

Screens with explicitly disabled controls: alarms.yaml, cycles.yaml, filament.yaml, laser-focus.yaml, laser-material.yaml, leveling.yaml, machine-settings.yaml, media-load.yaml, pen.yaml, probe.yaml, shared/device-v1/responsive/wifi.yaml, tools.yaml.

| Operation or setting | Screen paths |
| --- | --- |
| Machine request: `console_command` | console.yaml |
| Machine request: `home` | homing.yaml |
| Machine request: `job_cancel` | cancel-confirm.yaml |
| Machine request: `job_list` | jobs.yaml |
| Machine request: `job_pause` | job.yaml, run-laser.yaml |
| Machine request: `job_resume` | job.yaml, run-laser.yaml |
| Machine request: `job_select` | jobs.yaml |
| Machine request: `job_start` | job-review.yaml |
| Machine request: `jog` | jog-axis.yaml, move-axis.yaml |
| Machine request: `query` | discovery.yaml |
| Machine request: `refresh_status` | alarms.yaml, axis-info.yaml, connection.yaml, job.yaml, live-inputs.yaml, live-job-time.yaml, live-power.yaml, observe-axis.yaml, probe.yaml, run-laser.yaml, status.yaml |
| Machine request: `set_babystep` | babystep.yaml |
| Machine request: `set_output` | fan.yaml, heater-presets.yaml, output-setpoint.yaml, spindle.yaml |
| Machine request: `set_override` | override-adjust.yaml, override-overview.yaml |
| Machine request: `set_tool` | tool-detail.yaml, tools.yaml |
| Machine request: `set_work_offset` | coordinate-system.yaml, work-offset.yaml, zero-confirm.yaml, zero-work-origin.yaml |
| Machine request: `set_z_offset` | z-offset.yaml |
| Machine request: `stop` | stop.yaml |
| Host setting or command: `display.reduced_motion` | shared/gestures-v1/settings.yaml |
| Host setting or command: `ethernet.mode` | shared/device-v1/responsive/ethernet.yaml |
| Host setting or command: `favorites.add` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.down` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.kind` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.label` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.macro_id` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.path` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.remove` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.select` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `favorites.up` | shared/gestures-v1/favorite-settings.yaml |
| Host setting or command: `gestures.action` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.defaults` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.gap_ms` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.long_ms` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.levels` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.macro_id` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.path` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.value` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.parameter.values` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.slot` | shared/gestures-v1/settings.yaml |
| Host setting or command: `gestures.test` | shared/gestures-v1/settings.yaml |
| Host setting or command: `interface.select` | shared/device-v1/responsive/interfaces.yaml |
| Host setting or command: `network.connect` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `network.disconnect` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `network.scan` | shared/device-v1/responsive/wifi-networks.yaml, shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `network.test` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `pi_login.disable` | shared/device-v1/responsive/raspberry-login.yaml |
| Host setting or command: `pi_login.password` | shared/device-v1/responsive/raspberry-login.yaml |
| Host setting or command: `wifi.enabled` | shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `wifi.password` | shared/device-v1/responsive/wifi-networks.yaml, shared/device-v1/responsive/wifi.yaml |
| Host setting or command: `wifi.ssid` | shared/device-v1/responsive/wifi-networks.yaml, shared/device-v1/responsive/wifi.yaml |


## Controller transfer staging evidence

  - Source audit of the local Smoothieware firmware mirrors identified two candidates. V1 `src/modules/communication/GcodeDispatch.cpp` opens the named SD destination directly in write mode, and its line-based receive path can skip comments and transform lines. Its `SimpleShell.cpp` raw `upload` path blocks command processing until a control character ends the stream. Keep that route disabled until connection loss and bounded exit can be proved. V2 `Firmware/src/Consoles.cpp` also opens the supplied path in write mode and handles upload per output stream. Both firmware snapshots contain shell file readback, digest and rename operations. These are source observations, with no installed firmware or transport qualification.
  - Prefer the V2 firmware's dedicated `/upload` WebSocket for the network candidate. The firmware's `Firmware/Hal/network/src/web_socket.cpp` receives a filename, byte count and payload frames on a separate connection. The Smoothie Server actual-firmware test `tests/test_firmware_http_frames.py` exercises those frames, verifies the saved bytes and retrieves them through HTTP. Its recorded passing service test (`173456a690414673a59fe57228558560`) is simulator evidence for the firmware protocol, with no Pi client or physical controller result.
  - Implement the Pi upload as a separate bounded transfer on the already verified V2 controller, using the Linux WebSocket framing and an exclusive idle workflow. Generate a unique non-program staging name under the configured readback directory. Match the frame-size and path limits of the exact supported firmware revision. Send exactly the declared bytes and retire the transfer socket on error, cancellation or timeout. The firmware opens the destination for overwrite and its completion text alone cannot establish the final bytes. Require independent bounded byte readback and SHA-256 verification before attempting publication. Qualify destination collision behavior with both source and destination pre-existing and no-overwrite semantics on the actual controller storage. Verify the final published identity before granting selection. If only HTTP readback is available, establish how the installation limits access to the staging directory before advertising this workflow.
  - Fixed a Linux WebSocket prerequisite: if the firmware sends its final reply followed immediately by socket closure, the client now drains complete frames before reporting closure. Each poll also enforces the configured total receive-work bound. A loopback regression waits until the server has closed before polling and confirms both replies are delivered. All 36 remote Linux network checks passed (dispatcher receipt `511a8a660c92453198633ca97754591c`).
  - Linux network request errors now carry their originating request key without replacing the open connection key. Stale requests cannot send on another session or close its connection. The remote network suite passed 41 checks, including a live loopback connection receiving stale open, send, HTTP and close attempts before a valid round trip (dispatcher receipt `d4d42e1284b341e3914d857aba78bd85`).
  - Linux WebSocket writes can explicitly send masked binary frames for upload data. Existing callers still send text frames by default. The loopback server verified both frame types and exact binary payload bytes, including NUL and 0xff. All 47 checks passed through the remote dispatcher (receipt `4587860ed896433cb89b149742ccea6c`). The staging transaction and controller-side validation remain open.
  - The Linux V2 staging adapter sends a generated `.part` path under `/sd/www`, a decimal byte count and binary frames up to 1024 bytes. It requires the firmware completion frame and an independent HTTP response containing the exact reviewed bytes. The worker boundary accepts an authorization callback and uses numeric IPv4, an 8 MiB input ceiling, a 60-second transaction budget and two-second transport I/O phase limits. These are initial implementation limits pending representative job tests. Production authorization, storage cleanup, publication and operator progress remain open.
  - The remote Linux network suite passed 105 checks with address and undefined-behavior sanitizers (dispatcher receipt `c4ce702376fb4014ad66f840e7a9a4c1`). Loopback checked exact filename, count and payload framing, immediate peer closure after acknowledgement, exact readback success, rejection of a same-length one-byte mismatch, empty input and missing authorization.
  - The subsequent remote suite passed 193 checks (dispatcher receipt `7624e444ae794c89aa93676e0501637f`). A lost upload acknowledgement and authorization revoked before readback both prevented any HTTP request. When the first readback connection closed without a response, the adapter retried the GET and verified the bytes. It never retries the upload. Smoothie Server's user-network mode forwards both paired ports to the same firmware HTTP listener, so the adapter can use one loopback origin for both operations in the next firmware test.
  - The V2 source path from the shell's `mv` through `syscalls.c` reaches FatFs `f_rename`, whose FAT and exFAT branches reject an existing destination. The simulator implements its own filesystem backend, so physical collision testing remains independently required.
  - The optional `SC_TEST_V2_FIRMWARE_PORT` transport fixture passed against native Smoothieware V2 in a disposable Smoothie Server instance. The production staging adapter uploaded two distinct 1027-byte files over the board's loopback HTTP listener. The firmware rejected a rename onto the existing destination and both subsequent HTTP reads returned the original bytes. The fixture then established a new `.gcode` path was absent, renamed the staged source, verified exact bytes at the published path and confirmed the old path returned 404. The runner preflights the HTTP service and verifies clean supervisor shutdown. Remote build receipts identify the extended fixture (`88a7afa4ff1244a89d6597e688ea943e`), firmware (`2ee8b7bcc3564be38c90af2786f4bff3`) and supervisor (`1bb32d9c423f4aa7941ef17aa0502233`). This verifies the firmware operation on the native simulator storage backend.
  - The Linux publication adapter now revalidates the staged bytes and destination absence, issues one rename, and requires exact destination readback and source absence. It derives the final name from the generated staging name and requires the caller to maintain verified controller and exclusive idle authorization throughout. The remote Linux suite passed 193 checks and the native firmware fixture passed with the new adapter (dispatcher receipt `91683bd17c164986848e0aa2d3528816`). The operator workflow must still supply that authorization and only grant job selection after verified publication. Physical controller storage tests remain open.
  - The machine session now derives the upload origin from its live V2 command channel, checks fresh idle motion and playback before both staging and publication, and services the command channel while the transfer adapters run. Channel retirement or caller revocation invalidates the transaction. The native firmware simulator fixture transferred a comment-only program through this session path, independently verified the published bytes and rejected a denied caller (dispatcher build receipt `7356f86ecedf48549d593650d29c1818`). The fixture supplies authorization only for the disposable board. Worker-side exclusive reservation is now implemented. The worker accepts one fresh transfer activation after a V2 firmware handshake and invokes a host-owned controller binding check during the transaction. It retires permission on screen retirement, disconnect, operator revocation or shutdown. The native firmware fixture verified denied binding and successful publication through the worker (dispatcher receipt `b49f6fda043944b195db0dacb51df17e`). Its binding callback is fixture-supplied. The worker now rechecks its reservation after the binding check and tags the result with the initiating screen and connection generation. A synchronized simulator fixture held the binding callback open, confirmed a competing transfer was rejected, retired the initiating screen, and observed an unverified result with no remote path. A fresh transfer then succeeded (dispatcher receipt `8c18abc00cd448e2970c153537a58521`). A native firmware simulator run revoked authorization after observing bytes in a private staged file. The worker reported an unverified partial path, no corresponding runnable program existed, and a subsequent authorized transfer succeeded (dispatcher receipt `40265eef13b74ad3a14e754a648b220f`). The audited V2 WebSocket teardown does not visibly close an in-progress upload stream, so repeated-abort handle reclamation and partial-file cleanup on qualifying firmware remain open. Production controller binding, operator consent, selection and physical interruption tests remain open.
  - Keep the V2 line protocol secondary because it shares a command channel. Require proof that a payload line cannot be interpreted as a machine command after a write or connection failure. V2 USB serial has distinct firmware receivers (`dl` and `ry` in `Firmware/src/CommandShell.cpp`); qualify their blocking behavior, cancellation, close failure and independent readback separately. Keep V1 and unqualified serial rows on the removable-media handoff.
  - A verified staging result is bound to the same configured HTTP origin for publication. The native firmware fixture confirmed changed origin, revoked authorization and changed reviewed bytes leave the source intact and the destination absent before a successful retry under valid authorization. All 193 remote network checks also passed (dispatcher receipt `68617c4ece6a4a8498e68a28a9d962e2`). This guards against mixing profile endpoints. A replacement at the same endpoint still requires separate controller authorization.
  - The operator guide now gives a removable-controller-card handoff with digest comparison and controller listing on V1. It leaves the panel transfer and verified selection rows open.

## Integration and image checks

### Current integration and image checks

The Linux worker binds an approved Pause input to the active screen and controller connection and expires the request after 500 ms. The remote build, screen fixture, 28 serial checks, 36 network checks and 60 pseudo-terminal checks passed in the retained output of dispatcher receipt `56fa95d9a7b349b78f0d9b7d474077ee`. The dispatcher returned exit 75 because the artifacts exceeded its return-size limit. A focused retry returned the test executable with a matching SHA-256 and passed all 60 pseudo-terminal checks (dispatcher receipt `3087abb0611a460db1a43ed1c53d161b`).

Controller setup now stores an explicit Pause opt-in for Smoothieware V1 serial profiles with an expected USB serial. Existing profiles default to disabled. V2 remains open pending command qualification. The shared form, all three Connection routes and replay fixture passed static checks. The remote build and host replay passed persistence, disabling, rejection of profiles missing USB identity or using V2, and controller switching (dispatcher receipt `e634b1b22879494e8034d00064c7b49d`). Physical USB Pause qualification remains open.

Pinned the Raspberry Pi OS base archive to the SHA-256 reported by the verified operator-program image assembly. The recipe verifies both warm-cache inputs and new downloads before decompression, and publishes only an already verified download from its private work directory. Shell syntax and comparison against the recorded base digest passed. This pins one release input. Repeated complete image builds still need comparison before claiming reproducibility.

The isolated wrong-cache check rejected the archive before decompression. Subsequent candidate assemblies passed the pinned-base check and completed packaging. Full-image reproducibility remains open.

Isolated a reproducibility defect in the image recipe's ext4 creation. Two runs with the same staged files and current mkfs options produced different filesystem UUIDs and disk hashes. A controlled repeat with fixed UUID, directory hash seed and filesystem clock produced byte-identical ext4 output. Apply reproducible metadata and a stable input epoch to both real partitions, including inherited and generated file metadata, then compare complete images. The controlled filesystem experiment does not verify the full recipe.

The ext4 reproducibility fixture also tested independently created staging trees. Their images differed even after pinning UUID, directory hash seed and filesystem clock and normalizing source atime and mtime. Inspecting the packaged program inode identified source ctime as the remaining difference in that file's timestamps. A release solution must control or normalize packaged inode metadata across independent staging runs. Reusing one staging tree would hide this defect.

Both ext4 partitions now use ordered tar staging with fixed timestamps and omit staging inode change times. The release recipe pins a distinct UUID and directory hash seed for each filesystem, using the base release date as its build epoch. Two independent fixture trees built through the exact helper and fakeroot produced the same ext4 checksum, preserved numeric ownership, permissions and a symlink, and passed read-only fsck. Full image reproducibility, FAT boot metadata, compatibility with the remote ext4 tools and guest boot remain open.

The image recipe now uses one UTC build epoch for both ext4 filesystems and the generated FAT boot files. It sets the source timestamps for cmdline.txt and config.txt before copying with timestamp preservation. Shell syntax and epoch propagation into fakeroot passed. The workstation does not have mcopy, so the actual FAT write and byte comparison are deferred to the remote image recipe.

The controller-capable Raspberry Pi AArch64 build succeeded (dispatcher receipt `8b2bff7a19614b88a849b2157c2abff8`). The returned ELF matched its receipt's size and SHA-256 `106e84f897355cab52d2bed60d6ce93ad2b5459d01390a0e819ef5ab1afce911`. Dispatched a candidate image from this verified executable and the current interface and overlay inputs. The new recipe gates packaging on base archive integrity, prepared filesystems, Connection screen readback, and the dedicated SSH configuration. Image assembly, emulator boot and end-to-end intake are still open.

The populated-library emulator fixture's first attempt verified both image hashes but stopped before seeding because the dispatcher shell lacked the filesystem tools directory on PATH (receipt `baf1570a68734a9d80306c0de689479f`). Retried with /usr/sbin and /sbin appended, using the same exact release image and a new isolated test disk. No emulator result is credited yet.

The root filesystem metadata fixture found a packaging regression in tar staging. Both imports preserved hard links, but only the directory importer preserved the test extended attribute. Restored directory import for the OS root while keeping its fixed UUID, hash seed and filesystem clock. The controlled writable data tree still uses normalized tar staging. The in-flight candidate was dispatched before this correction, so its result is useful for diagnosis and must not qualify the corrected root recipe. Root inode timestamp normalization with extended attributes preserved remains open.

Dispatched the corrected Raspberry Pi image recipe that preserves root extended attributes. Staged the exact previously verified AArch64 executable and compared both updated packaging scripts with the workspace before submission. The first launch form was rejected because the shell safety hook could not verify a variable-based script path. Staging and launching in separate commands with the literal verified script path succeeded. Full build and boot acceptance are pending.

Found a second boot command-line write after disk assembly that bypassed the timestamp-preserving copy. The recipe now sets the final partition ID before its sole boot-partition write, reads the packaged command line back from the finished disk, and emits separate SHA-256 checksums for the boot, root and data partitions. Bash syntax passed. The corrected-root build already in flight predates this adjustment, so a subsequent full build must verify the new readback and partition digest output.

A root filesystem prototype normalized allocated test inode times after directory import. Independently staged ext4 filesystems then matched byte for byte, retained the hard link and extended attribute, and passed read-only fsck. Production still needs bounded enumeration of the real root inode set and a full comparison of two independent image builds.

The release root recipe now normalizes reachable inode timestamps by inode number after directory import. It batches directory reads by depth and checks debugfs diagnostics because command failures may otherwise exit zero. Two independent nested-tree fixtures built through the new script matched byte for byte, retained an extended attribute, a hard link and a symlink, and passed filesystem checks. The in-flight builds predate this change. Full-image comparison and boot are still required.

The native and TypeScript firmware identity suite passed. See the archived protocol evidence.

The packaged printer library passed the 24-file emulator scroll check. See the archived emulator evidence.

The first controller-capable candidate assembled successfully (dispatcher receipt `511915bbddcd49de86dedc3f181b5859`). Its compressed SHA-256 is `58e91531af103003f6fd7392a880ed1238e6a84353789e72327b154d73d59f53`. The packaged executable matched the controller-capable Arm build, and the image reported 275,628,032 bytes available to the ordinary user on its writable partition. This recipe used the root tar importer and predates the root metadata correction. It establishes image assembly and packaged file readback for this candidate. Boot and release qualification remain open.

The current image recipe now reads back and compares the firmware configuration file from the assembled disk alongside the kernel command line. The recipe passes shell syntax and whitespace checks. The existing image jobs predate this additional check.

Matched partition, disk and archive digests (`ff337c9adffc429fbf763471eb6a9246`, archive SHA-256 `f5696e2cc8b094d7b8c4169e805e526fdf26dcf4054fb08c4302bfef25cfc984`). Controller-list image assembled (`6d49f71596544370ae77c8d9dffce5a9`, archive SHA-256 `f2d07bd4226eeb3c47c61c7b40a5c7767550547cef2edd6d2faf9fc805842fbb`). Repeat for release.

## Archived 2026-12-23: playback and program review evidence

  - The service already marks old playback percentages stale. The bundled screen generators and packaged YAML now use the same validity guard for percentage that elapsed and remaining time use. All 381 percentage bindings parsed and were checked for a known-only value across 203 screens. A headless replay of the shipped CNC expression initially rendered “Unknown” for an absent measurement. With explicit unknown handling, its final frames matched a dash without a controller and 25% with fresh playback telemetry from an isolated V1 serial fixture. The replay reused a retained Linux host binary. A second headless run held the serial connection open while withholding progress updates beyond the expiration window, then restored them. The final three frames matched the independent reference renders for 25%, a dash, and 25%, in that order. The Linux host replay suite now includes this regression and the focused case passed independently with the retained executable. The current-source dispatcher run compiled the host app and passed its demo and component fixture. The dispatcher rejected its return bundle because the new files exceeded the artifact size cap, leaving the full replay result unavailable (receipt `ee1c87aa2ce940d2b872198b172b6c18`). The compact retry returned the replay status and logs. All 19 replay checks passed with empty standard error, including percentage expiration and recovery, network profile persistence and readback, profile switching, and staged program publication and refresh (receipt `bc3c7361bb7c4854a5d2d5f8f80a4f5c`). The image builder’s interface staging routine copied all 21 guarded screens across the CNC, printer and laser packages byte for byte (seven per package). Direct readback of the retained packaged review disk found three unguarded bindings each in the CNC Run, printer Job and laser Run screens. A fresh Arm build and image assembly passed, including the builder’s readback of the packaged screen manifest (dispatcher receipt `e86548c72b3842738e68839c904fd176`). Independent readback of the retained archive matched the reported SHA-256 `e07379327bb680d52b1cdc4cc9ff3ba8373338b2b0ed1862bfefb4da20116a53`. Independent readback of the assembled disk’s writable data partition matched the current source SHA-256 for all 21 guarded CNC, printer and laser screens. The updated image booted in the emulator and the touch replay navigated from the home screen via Print (dispatcher receipt `5667fcc1b9544bc7babc8ba61117dfe9`). A packaged printer replay verified a connected V2 controller and sustained motion-status and playback polling, but the Job screen showed “No selected job” during observed playback (dispatcher receipt `44b473aa79a348288bf470eaf55a2f93`). The playback decoder reads the percentage and elapsed time from the controller’s named progress report without retaining the reported path. The Job screen hides the progress card when that path is absent. The Job and Run generators now show a read-only playback card for a connected, running controller with no selected path. The selected-file dashboard keeps its existing path gate. Regenerated 66 screen sources after checking their prior generated content against the checkout. Structural checks verified the card, freshness binding, and absence of machine requests in all three Job layouts for CNC, printer and laser. The rebuilt image with the read-only playback card passed screen-manifest readback (dispatcher receipt `46f9a4a9550444cfbf1d5bc112368144`, archive SHA-256 `697f15ea370ed0ab4fd1c871bcafb63ed29eb2abb68d0eed7e34d309814bdb5f`). The packaged printer Job replay verified that the Observed playback card displayed 25%, 62 seconds elapsed and 180 seconds remaining, cleared all three values while acknowledgements continued, and then displayed the new 40% report and restored timings (dispatcher receipt `17bd0eb2d70e4aa08e132050df714267`). The dispatcher reported exit 74 after all three screen assertions passed and retained the screen recognition and wire logs in its receipt. That run modified an input copy of the emulator driver after dispatch, which the dispatcher rejected. Staging the driver before dispatch fixed artifact return. The repeat passed with exit zero and returned all three screenshots. Its independent wire check counted 40 read-only requests across the fresh, stale and recovered phases (dispatcher receipt `58c4b62f3d474c58aed14f2bfe0920c4`). The same packaged Job screen replay passed on CNC and laser with exit zero, all six screenshots returned, and 41 and 55 read-only requests respectively (dispatcher receipt `238b5410c74c4a3da6a8a021b2bf6d1e`). Both displays showed 25% and timings, cleared the stale readings, and restored timings with the new 40% report. Physical checks remain open.
  - The local reviewer now records a whole-file SHA-256 and byte count independently of endpoint analysis, using the same open descriptor and its before/after metadata. Host checks covered complete analysis, an unsupported arc with trailing bytes, and an overlong line. Partial analysis retains the whole-file digest for byte identity, withholds endpoint bounds, and withholds the digest that denotes complete analysis. The packaged intake suite now asserts matching full identity for complete and partial reviews and verifies that partial analysis leaves bounds unavailable. Those assertions passed through the normal reviewer executable on the host, including expected-digest mismatch rejection. The transfer worker now hashes its owned payload on the I/O thread before starting the transaction. A same-length edit with the original digest produced an unverified error and no remote path, and matching bytes still published in the native firmware simulator (dispatcher receipt `9cf89d0362ab401ca4605fbbc4b21bc1`). The worker can now open a library-relative regular file without following a symlink, read a snapshot bounded by the reviewed length and transfer limit, and verify the digest before sending. The native firmware fixture rejected a symlink and published and read back the matching regular file (dispatcher receipt `37ce87f839bc4c05b8ff5b476d0812e2`). The Pi host now records the screen instance that requested review and discards its pending or completed review when that instance is no longer active. Interface changes and library refresh also clear the review owner. This closes the stale-review handoff in source. Navigation during review still needs a panel replay. The Programs on this Pi screen now offers a Send action for a reviewed file when the network installation marker is verified. The Linux host admits that setting only from direct physical input on the active shipped screen with matching source digest, an enabled visible control and the current screen-owned review. It passes the reviewed filename, size and digest to the worker and displays pending, verified, error or uncertain feedback without selecting a controller file. Review replacement, refresh and screen retirement invalidate consent. Remote source compilation syntax passed (dispatcher receipt `61d8bcdadd2e45cabf5963f4f694102a`). The worker now snapshots the current connection generation together with completions. The host downgrades a verified result to uncertain if the connection generation has changed before presentation, or if a previously displayed verification is retired by reconnect, worker shutdown or applying another profile. Remote C++ syntax checks passed for both host and worker (dispatcher receipt `a5c43a8cd8b340e09db69eff5ab2eabb`). Packaged input replay through publication and verified selection passed against disposable V2 firmware. Navigation during review, connection retirement during an in-flight operation and physical input still need separate replay evidence.

## Archived 2026-12-23: desktop switching evidence

- [ ] Wire desktop switch and return through existing service hooks. Define behavior during active jobs or uncertain controller state. Provide routine shutdown/restart controls and an accessible recovery path if display or input initialization fails. The existing console switch commands attempted to create flags directly in root-owned /run. They now use a panel-owned tmpfiles directory and atomically replace one boot-local display selection before requesting the corresponding systemd unit. The root boot chooser reads the persistent default. Host shell fixtures checked both directions, invalid requests and fallback to the persistent default. The switch helper now serializes requests and restores the previously active service on a failed start or immediate inactive result. Both services use Type=exec so systemd reports execution failures. The host shell fixture passed normal switches and simulated startup failure with restoration in both directions. Later compositor exits and user-visible readiness still require guest verification. Image assembly and real systemd rollback passed in the emulator, both for an injected desktop startup failure and for the actual missing /usr/bin/labwc binary (dispatcher receipt `b62c340f1c2f475295d9fb4bfd519b7f`). The full round trip failed because the Lite image supplies no compositor. The switch now detects the missing executable before modifying runtime mode or requesting a service handoff. The shell preflight returned exit 69 with the expected message. An opt-in desktop image now uses the matching official Raspberry Pi OS desktop base with its pinned archive digest, requires labwc, masks the stock display-manager service, and preserves panel-first boot. The Lite image refuses to save desktop as its boot default while the compositor is absent and falls back to the panel if it encounters an existing desktop default. Shell fixtures passed both compositor-present and compositor-absent boot choices. The packaged desktop variant passed the systemd round trip and restored the panel after an injected desktop startup failure (dispatcher receipt `0fca6f3501334d72afeadc5129b6df9d`, launcher and emulator exit zero, image SHA-256 `896cd88220c75460523b9fc442069b3fac49d73d4cd60d19ff22c048c929c75c`). The test reused the verified Arm executable. It verified service state, not visible desktop readiness or physical display/input. The image overlay now exposes the existing return command through a desktop application entry. The entry passed desktop-file validation and the image builder checks its installed bytes. Menu visibility and activation still need a packaged desktop replay. The builder now gives desktop images a separate archive name and the launcher selects that archive and a separate default disk cache when the desktop variant is requested. A shell fixture exercised archive selection, unpacked disk identity, cache isolation and invalid variant rejection. The rebuilt desktop archive booted under the desktop launcher variant and passed service handoff, injected desktop-start failure recovery, and return via the installed desktop entry launched with gio (dispatcher receipt `da04b3d0d5e245699de2c1649fac4328`, guest and launcher exits zero, archive SHA-256 `cdfc01ac474c582f645e323c782560c688ec693f10dfab932f8f3945538596be`). The desktop menu itself and visible readiness remain unverified. In-panel switching and switching policy during active or uncertain jobs remain open.
