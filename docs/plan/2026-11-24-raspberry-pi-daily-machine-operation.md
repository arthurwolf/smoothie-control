# Raspberry Pi daily machine operation implementation plan

History: see [archived implementation and verification evidence](2026-11-24-raspberry-pi-daily-machine-operation.archive.md).

> Execution guide: use Superpowers executing-plans, or subagent-driven-development when authorized and useful. Check off work only after its stated acceptance check passes. This document is a plan. Physical machine operation requires its own authorization.

**Goal.** Make the Raspberry Pi image a standalone daily operator panel for Smoothieware-controlled CNC mills, 3D printers, and laser cutters, from installation and file intake through setup, job completion, fault recovery, and maintenance.

**Architecture.** Keep the native C++ engine and shared YAML interfaces. Add a production Linux composition that joins the engine, portable machine service, Linux transport adapters, and persistent settings. Smoothieboard owns motion timing, machine-side execution, and machine safety logic. The Pi owns operator interaction and coordination.

**Stack.** C++17, LVGL, Linux DRM/KMS and evdev, Raspberry Pi OS arm64, systemd, NetworkManager, shared contracts and interface packages, WebAssembly Micro Runtime for extension parity.

**Scope and decisions.** Assume G-code comes from an external CAM tool, slicer, or laser authoring tool. Smoothieware V1 and V2 are the candidate controllers. Only publish the combinations actually qualified. Pi 4 and Pi 5 are the initial board candidates. Prefer controller-side file playback and a verified file handoff first. Evaluate Pi-side streaming only if a supported controller cannot receive files reliably or if a required workflow needs streaming. Keep Marlin, GRBL, Pi GPIO motion generation, and CAD/CAM/slicing outside this release. Controller-specific support, safe output behavior, and exact firmware versions come from evidence gathered during qualification.

## Baseline and code ownership

| Area | Existing implementation and starting point |
| --- | --- |
| Packaged app | [Image assembly](../../distribution/pi-image/build_image.sh) installs the binary from [Linux host build](../../native/host-linux/build.sh). [Live loop](../../native/host-linux/src/frame_dump.cpp) handles content, rendering, input and settings. Production machine and plugin effects are absent. |
| Portable machine logic | [Machine service](../../native/machine/README.md) defines requests, snapshots, authorization, bounded queues, and generation limits. [Replay and transport tests](../../native/host-linux/tests/run_transports.sh) exercise Linux drivers separately. |
| Reference composition | [Firmware composition](../../firmware/main/composition.cpp) shows the existing machine service and host boundary. Reuse portable contracts and review lifecycle differences for Linux. |
| Provisioning | [Linux settings and package host](../../native/host-linux/src/sd_host.cpp), [Pi image](../../distribution/pi-image/), and [emulator launcher](../../distribution/pi-qemu/run.sh). Interface switching already exists. The current recipe seeds the demonstration interface and allocates a 384 MiB writable partition. Measure usable space and image growth before choosing production capacity. |
| Product interfaces | [Mill](../../examples/interface-sets/cnc/), [printer](../../examples/interface-sets/printer/), [laser](../../examples/interface-sets/laser/), and the shared screens staged by the [content installer](../../firmware/tools/build_sd_content.py). |
| Existing work | [Original Pi target plan](2026-11-21-targets-manifest-and-raspberry-pi.md), [Pi network plan](2026-11-22-pi-network-settings.md), [target qualification](../../documentation/targets.md), [machine service handoff](../implementation/05-machine-services.md). Reuse their evidence at the level and revision actually tested. |

## Execution and review rules

- Record the source revision, image checksum, board and display models, controller firmware and modules, machine profile, enabled transports, and result for each run. Track implementation, automated qualification, emulator qualification, physical bench qualification, and live job acceptance separately.
- Follow repository guidance before editing or building. Compile through the remote build dispatcher. Begin with an isolated simulator or controller bench. Reserve shared hardware before use. Build physical acceptance cases around controller and machine manufacturer procedures, with motion and outputs inhibited during fault injection where applicable.
- Preserve one shared engine and shared screen files. Put Linux I/O and platform services in the Linux host. Let capability and authorization state drive controls. Keep the state of a controller or job separate from the selection of an interface or theme.
- Establish measured budgets for boot time, input latency during controller traffic, telemetry freshness, long-run memory, storage usage, and loss detection before declaring a release candidate. Measure again using final images on each supported board class.
- Review five failure cases explicitly: an acknowledgement lost after a write, a different controller appearing at a saved address, a controller reset while the Pi is offline, interrupted file publication or image updates, and a control surface disappearing while a command is active. The corresponding checks are in work packages 2–6 and 12.

## 1. Freeze the support and workflow inventory

- [ ] Trace every reachable machine action in the mill, printer and laser interfaces, including shared screens and responsive branches. For each action record its request or host setting, required capability and permission, observed feedback, and controller/profile support. Inventory guidance-only and explicitly disabled controls separately.
- [ ] Compare the inventory to portable service operations and the actual Pi effect loop. Classify each row as ready to wire, missing a host adapter, missing a portable operation, missing UI, unsupported on that controller, or awaiting verification.
- [x] Record prospective compatibility rows by Pi model, display/input, controller generation, transport and machine type. The candidate matrix below records those dimensions. Exact board revisions and firmware versions will be entered during physical qualification before publishing support.
- [ ] **Exit check.** Every operator workflow below has a traceable inventory row and either an implementation task or a named, justified compatibility limit.

## 2. Wire the production host and state lifecycle

- [x] Extract a production composition from the live Linux path in `native/host-linux/src/frame_dump.cpp`, preserving the renderer and screen fixture entry point. Link `native/machine` and the Linux transport sources in the image build. Verified by the native production replay, Arm link, and packaged-image boot recorded below.
- [x] Route canonical machine requests from the engine to the portable service. Execute transport effects outside service dispatch, route correlated receipts and callbacks to the originating session, and publish the authoritative machine snapshot and action results to the engine. Drive all service deadlines from a monotonic clock. Verified on the enabled read-only path by the worker and production app replays below. Mutation qualification remains open.
- [ ] Keep controller I/O off the input/render path. Bound queues and worker shutdown. Use one arbiter per machine session so consoles, plugins, polling and job control share ordering and permissions. Define precisely what disconnect, interface change, lock, app exit and service restart do to the session and outstanding requests.
- [ ] Add production-entry tests through the same executable and event path as the image. Start with read-only connectivity and telemetry against a pseudo-terminal peer, then prove an authorized test request reaches that same peer and renders its result.
- [ ] **Exit check.** A test driven from the UI proves request, wire exchange and visible state change. Inject late and duplicate callbacks, lost acknowledgements, and interface changes. Retired callbacks cannot advance a new session and uncertain writes are never repeated automatically.

## 3. Provision and qualify connections

- [ ] Join connection settings to real connect, disconnect, and read-only verification. Store supported generation, transport, endpoint or stable device identity, serial settings, machine type, axis units, and module configuration. Reject incompatible combinations before mutation is enabled. Expose discovered, configured, and verified identity separately.
- [ ] Prefer stable USB serial identities over numbered device paths. Cover unplug/replug, multiple ports, permission errors, port already in use, boot without a controller, and identity or fingerprint mismatch. Document supported header wiring and board-specific serial configuration from authoritative board docs during implementation.
- [ ] Exercise network address entry, wired client and direct-device setup, Wi-Fi changes, offline startup, IP changes, timeouts, and return from lost connectivity. Validate the precise supported Smoothieware V2 network command path. Keep V1 networking unsupported until a documented, qualified command path exists.
- [ ] **Exit check.** Supported links reconnect to the expected controller without issuing mutations until the current controller state and capabilities are established. A different controller at the same endpoint stays unarmed and is visible to the operator.

Record the following identity checks separately for each transport so a firmware-version match does not count as device identity:

Smoothieware V2's `version` command reports a four-bit board configuration read from hardware pins. The default network MAC includes only eight bits derived from the chip UID. Neither field can reliably identify a replacement controller. The Pi machine worker currently labels firmware-only network matches `endpoint_only`. Keep write authorization separate from that match. The [network installation identity prototype](2026-11-24-raspberry-pi-controller-program-transfer.md#bind-the-v2-network-profile-to-the-controller-installation) specifies the command and HTTP checks required before admitting transfer. For transfer authorization use a fresh controller status query, since the aggregate snapshot timestamp can advance on position or temperature replies while the status observation ages.

An unsolicited file selection, suspension or completion can update job telemetry while a status query is outstanding. The native and TypeScript response assemblers now reject an acknowledgement containing only those job events as evidence for a status query. Remote verification passed 213 native checks, 38 TypeScript protocol tests and the 15-turn cross-language trace (receipt `4ef00ad91f5f4159a4db10b93f2fb987`).

For transfer authorization also require a current, typed playback query with explicit `idle_observed_at` evidence. It is cleared before each playback query, before a machine write and on connection retirement or expiration. The playback state can remain `unknown` even when the controller reported no active playback. A fresh negative playback reply after completion supplies idle evidence while keeping the completed job visible. A selection, suspension, pause, active job or completion report alone cannot supply it. The remote checks passed 209 native checks, 27 TypeScript tests and a 15-turn cross-language trace (receipt `608492849b9f4149a1e2397496b040ae`). Combining playback evidence with motion status and exclusive operator authorization remains a panel integration task. Qualify the next transfer after completion as part of that workflow.

The Linux transfer gate accepts only a matched, acknowledged motion and playback query pair from one session. Both observations must fall within their request and freshness windows, with exact `Idle` motion state and explicit no-playback evidence. The remote host policy test passed stale, future, pre-request, mismatched request and session, unknown delivery, moving and missing observation cases (receipt `717d0bb684f349c4a447f07c9dbf3dd4`). The worker must still invoke this gate with current connection-generation and operator authorization before writes. The Linux machine session now issues the two read-only queries using its own monotonic clock and the I/O owner’s distinct request keys. The remote pseudo-terminal replay verified the exact wire sequence and gate outcomes for idle, moving and revoked authorization (receipt `6e48575c65cb4b62a01a4b1f6b81c0be`). The replay uses scripted V2 responses over a UART fixture. Network worker integration still needs a controller-binding and operator-approval lifetime that can be revoked during the transaction.

| Scenario | Required observation |
| --- | --- |
| Correct firmware and expected USB device | The Connection screen shows the reported build. Controller setup distinguishes a matched USB serial from an endpoint with unconfirmed identity. Verify both states and confirm telemetry begins only after verification. |
| Wrong firmware generation or missing firmware response | The Connection screen reports verification failure or unavailability. No telemetry or screen request reaches the unverified peer. |
| Different USB device running the same firmware | The saved USB identity check rejects the device before the first protocol request. |
| Header serial or network endpoint reused by another controller running the same firmware | The firmware report alone leaves the device identity unresolved. Require an independently verified device identity or explicit operator revalidation before enabling commands. |
| Verified controller disappears or resets | Remove the old verification and expired observations. Re-establish identity and current controller state before permitting new commands. An uncertain request remains unresolved until reconciled, with no automatic replay. |

## 4. Make control, stop and recovery predictable

- [ ] Publish distinct disconnected, connecting, read-only, enabled, stale, alarm, active job and outcome-unknown states using existing contract semantics. Give position, temperature, job and output fields a freshness policy. Audit UI guards and server-side authorization independently.
- [ ] Define interruption outcomes for rejected commands, controller alarms, link loss, Pi app crash, Pi power loss, controller reset, queue saturation and a busy controller. Prefer the controller's independently observable job state when reconnecting. Never auto-start, auto-unlock, or auto-resume from a remembered panel state.
- [ ] Keep feed hold, cancel, software halt, and hardware emergency stop distinct. Confirm delivery stages and observed behavior separately. Keep the stop path responsive under ordinary queue load and communicate when the controller is unreachable. Verify that physical emergency-stop and interlock behavior remain independent of the Pi.
- [ ] For any press-and-hold motion mode, prove release, screen exit, input-device loss and transport failure behavior. Use bounded incremental moves where the controller cannot guarantee termination after input loss.
- [ ] **Exit check.** Test the complete fault matrix against simulated peers, then qualify device-level outcomes on authorized hardware. Recover toward known state after a controller reset or unknown result. No success indication may be based only on a successful socket write.

## 5. Get programs onto the machine

- [ ] Specify supported intake sources for the production image. Include removable USB media and a documented computer-to-Pi workflow. Provide a panel file picker that distinguishes local files, mounted media and controller files. Document a controller-media handoff where supported transfer is unavailable.
  - Added udev and systemd wiring for FAT and exFAT partitions on USB storage, mounted read-only under a volatile directory exposed through `/media/smoothie`. The service lifetime follows the block device, and detaching the mount stops fresh reads when the device disappears. The image recipe and mount helper passed shell syntax checks. The service and udev rule passed static validation. Qualify this on a rebuilt image with USB insertion, removal during intake and reinsertion, using both supported filesystems.
  - The importer and guest fixture open the real directory under `/run` directly, which preserves the importer's no-symlink checks. The guest test also checks the packaged `/media/smoothie` alias resolves to that directory.
  - Image assembly reads back and compares the installed udev rule, mount unit and helper, and checks the alias target in the compiled root filesystem. A local ext4 fixture passed with the files and correct alias, then failed the alias check after removal. Dispatched a fresh overlay assembly and emulator replay using the checksum-verified app and boot bundle from the last successful intake candidate.
  - The updated overlay image passed assembly and the packaged intake emulator suite (dispatcher receipt `a3def3f2089f4a76a7a14fa7fa538d26`, guest exit 0). Archive SHA-256 `40f1a8edc6846c85c1b9554378e15505989181bc2218ce450da654649391a364`. Disk SHA-256 `58ade3457c9c6f4ff486f3245f25c3cd316203ce6a7999e63d54dc019ac7c79d`.
  - The same image booted with a virtual FAT USB storage device. The guest started the packaged mount unit for its USB partition, found the file through the installed importer, checked read-only, nodev, nosuid and noexec mount options, and imported bytes matching the source digest (dispatcher receipt `97ab4ff35128488e8d69636e0f2d05ac`, guest exit 0). A subsequent run removed the virtual drive, observed service stop and mount disappearance, rejected the stale file selection, reinserted the drive and successfully imported the same bytes again (dispatcher receipt `9b6ea7d5121e4ebfa4447c9a7055d1d7`, guest exit 0). An empty virtual exFAT partition passed the same mount options and the removal and reinsertion lifecycle (dispatcher receipt `ad8b168b42f241a5b24475dcea9a3f9a`, guest exit 0). Import from populated exFAT and physical hotplug remain open.
- [ ] Qualify a controller-side file transfer mechanism per applicable controller version before building a transfer UI. Provide progress, cancellation, destination naming, conflict handling and verified completion. Use temporary publication and verified final identity where supported. An interrupted or unverifiable transfer may not become the selected runnable job.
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
- [ ] Enforce size and free-space limits, accepted extensions and the controller's path rules. Handle missing media, removal mid-copy, invalid filenames, duplicates, unsupported encodings and partition-full errors. Verify that import never writes to interface content or config directories by mistake.
  - The panel passes an opaque scan selection to the importer. The importer compares the opened descriptor's mount and file metadata to the selection before copying. Both host and packaged fixtures replaced the scanned file with an identical name and bytes, observed rejection with no publication and imported it after rescanning. A fresh Arm build, image assembly and packaged FAT hotplug, picker and review replay passed (dispatcher receipt `9f3e9d9b334e43de98a80026ea2c25ab`, guest exit 0). Archive SHA-256 `82915d25f763fe1c9b240c5e1ae2cd4d0e6e5713cb1b9939a205f0b6bf9b4af5`. Disk SHA-256 `da656fa831c9d74b74a51ba832d857de74e081deaddce057101a1ca9ef89fcf9`.
  - The mounted importer now checks the opened volume directory against the media root device before using it. A host filesystem regression reproduced an unmount between the mount check and directory open, leaving an underlying file with the selected name. The importer rejected that file without publication. Ordinary import also passed. Physical USB removal and packaged-image qualification remain open.
  - The packaged intake suite exercises a stale mount and disappearance after data sync before publication using the installed importer. A fresh Arm build and image assembly passed, and the guest console reports success for staged import, the mounted importer and panel picker, and review screen rendering (dispatcher receipt `420155e26bf847da861295e2d8d408ae`, guest exit 0). The archive SHA-256 is `c94012d2e61d8d17bbb54ce74e18a66bd2476e1c757f37fe4b556548c95bacdb`. The disk SHA-256 is `157c18be29d708a492d220725adc1736a99cfdae11fedc29a2dba642ed77eab4`. The first attempt exited 65 because the cached Arm toolchain was absent. The retry downloaded and verified the pinned toolchain before building. Physical removal, controller storage and real-job acceptance remain open.
- [ ] If streaming is required for a compatibility row, treat it as a separate delivery mode. Specify controller pacing, acknowledgement/backpressure, abort semantics and disconnect outcomes. Qualify long jobs under load. Disable automatic continuation after interruption unless that exact controller and workflow can verify a safe restart point.
- [ ] **Exit check.** Import output from each of the three authoring workflows, verify the selected controller file, and prove interruption or a full disk leaves the last valid job intact and shows a recoverable error.

## 6. Complete the job lifecycle

- [ ] Bind verified selection to controller identity, profile and review. Recheck before Start. Show progress, time, hold, alarms and completion with validity. Read-only playback timing passed host replay; physical qualification is pending.
  - The portable service clears its remembered selection when a replacement selection is sent. Smoothieware can close the old file before a failed open, so a negative or ambiguous reply cannot preserve Start eligibility. Both regressions exercise a successful first selection and a failed replacement. The remote suite passed 209 native checks, 105 TypeScript tests and 45 shared parity scenarios across 478 turns (dispatcher receipt `e602557827694f2aa2c168e2dc976083`). The first attempt exposed a parity expectation that omitted the panel's derived file-list fields. The corrected expectation checks those fields independently of the wire snapshot. A positive selection acknowledgement still needs independent content verification before Pi Start can be enabled.
- [ ] Add a review of units, coordinate assumptions, and program extents or preview where supported. Identify the analysis dialect and declare partial coverage when macros, dynamic offsets or unsupported constructs prevent reliable bounds. Avoid treating preview as proof of clearance.
  - The local reviewer now records a whole-file SHA-256 and byte count independently of endpoint analysis, using the same open descriptor and its before/after metadata. Host checks covered complete analysis, an unsupported arc with trailing bytes, and an overlong line. Partial analysis still has no endpoint bounds or reviewed digest. The packaged intake suite now asserts matching full identity for complete and partial reviews and verifies that partial analysis leaves bounds unavailable. Those assertions passed through the normal reviewer executable on the host, including expected-digest mismatch rejection. The transfer worker now hashes its owned payload on the I/O thread before starting the transaction. A same-length edit with the original digest produced an unverified error and no remote path, and matching bytes still published in the native firmware simulator (dispatcher receipt `9cf89d0362ab401ca4605fbbc4b21bc1`). The worker can now open a library-relative regular file without following a symlink, read a snapshot bounded by the reviewed length and transfer limit, and verify the digest before sending. The native firmware fixture rejected a symlink and published and read back the matching regular file (dispatcher receipt `37ce87f839bc4c05b8ff5b476d0812e2`). The Pi host now records the screen instance that requested review and discards its pending or completed review when that instance is no longer active. Interface changes and library refresh also clear the review owner. This closes the stale-review handoff in source. Navigation during review still needs a panel replay. The Programs on this Pi screen now offers a Send action for a reviewed file when the network installation marker is verified. The Linux host admits that setting only from direct physical input on the active shipped screen with matching source digest, an enabled visible control and the current screen-owned review. It passes the reviewed filename, size and digest to the worker and displays pending, verified, error or uncertain feedback without selecting a controller file. Review replacement, refresh and screen retirement invalidate consent. Remote source compilation syntax passed (dispatcher receipt `61d8bcdadd2e45cabf5963f4f694102a`). The worker now snapshots the current connection generation together with completions. The host downgrades a verified result to uncertain if the connection generation has changed before presentation, or if a previously displayed verification is retired by reconnect, worker shutdown or applying another profile. Remote C++ syntax checks passed for both host and worker (dispatcher receipt `a5c43a8cd8b340e09db69eff5ab2eabb`). Replay of these retirement cases, real input replay, packaged verification and verified selection remain open. The updated suite still needs an image guest run.
- [ ] Drive start, pause, resume and cancel through actual controller events, and handle starting a job at the controller or another authorized client. Keep history sufficient to identify the last file and outcome without implying that a job completed while telemetry was unavailable.
- [ ] **Exit check.** For each machine type, select, review, start, pause, resume, cancel a separate run, and complete a run through the normal panel path. Repeat with stale selection, job already active, and controller reset. Confirm controller-side outcomes by independent readback.

## 7. Finish the mill operator workflow

- [ ] Qualify the supported axes, homing, incremental jogging, position readout, work coordinate selection and setting or verifying the active work origin. Show units and offset provenance and distinguish machine coordinates from work coordinates.
- [ ] Replace the disabled probing action in `examples/interface-sets/cnc/probe.yaml` with a profile-gated probing and tool-datum workflow for supported controllers. Require known probe input and coordinates. Test already-triggered probe, failure to trigger, interruption, and offset readback on the bench before physical motion qualification.
- [ ] Verify spindle state and setpoint, feed override, tool change and restart review. Expose coolant or other auxiliary functions only with a verified module mapping. Provide explicit operator checkpoints for workholding and tool clearance, and qualify a supported dry-run or equivalent preflight workflow.
- [ ] **Exit check.** Run a representative authorized mill job from imported file through setup, execution and finish. Include a tool/datum change where supported, an interrupted run and an independently checked work offset.

## 8. Finish the printer operator workflow

- [ ] Qualify temperature target and actual readout, preheat presets, cooldown, fans and tool selection where supported. Surface heater faults and stale readings. Verify behavior during hold, cancellation and a panel restart.
- [ ] Implement profile-gated load and unload on the disabled filament screen. Require readback of the applicable preparation state. Verify support for the selected tool and guard against unintended extrusion after cancellation, reconnect, or tool changes.
- [ ] Complete supported homing, bed setup or leveling, first-layer review, live Z adjustment, feed and flow adjustments and runout or pause handling. Document single-tool and multi-tool scope by controller configuration.
- [ ] **Exit check.** Complete a representative print from file intake through first layer, live adjustment and cooldown. Qualify filament change and paused-position/temperature behavior for each supported workflow and record limitations on failure recovery.

## 9. Finish the laser operator workflow

- [ ] Connect supported origin and focus controls to controller-backed observations. Replace the disabled focus/frame placeholder with the workflows actually supported by each profile. Establish job placement through verified bounds and a non-emitting framing check where the controller provides one.
- [ ] Keep enclosure and interlock guidance distinct from observed hardware signals. Surface door, cooling, exhaust, air-assist and laser readiness only as supported by verified controller inputs or explicit operator checks. Never infer readiness from the interface selection, a successful connection, or stale telemetry.
- [ ] Validate job review, hold/abort, completion and recovery against controller state and independent interlocks. Establish observed behavior after door events, transport loss and controller reset first with the output disabled and then through authorized machine acceptance.
- [ ] **Exit check.** Complete one authorized representative laser job end to end, and verify interruption and interlock outcomes independently of the panel. Unsupported automatic focus stays disabled and is listed as a profile limitation.

## 10. Support extensions and interface maintenance

- [ ] Port the shared native WebAssembly plugin host to Linux using WebAssembly Micro Runtime and its existing host contract. Handle discovery, validation, rendering, input, resource limits, cancellation and teardown. Use the same machine request and authorization boundary for plugin actions. Verify sound routing if required by the supported interface or plugin.
- [ ] Add an operator path for staging, validating, installing, switching, and rolling back content packs. Retain the previous working pack until the new home screen renders successfully. Handle missing theme, broken asset, failed navigation and incompatible capability requirements.
- [ ] Inventory shared settings that depend on platform effects, including theme and input preferences, extension management, and screen editing if presented. Implement supported operations or hide unavailable entries through capabilities. Check packaged fonts, assets and responsive layouts. Preserve user edits across updates according to documented ownership rules.
- [ ] **Exit check.** Install and revert a working pack, reject an invalid pack, and run a reference plugin with and without machine permission through the shipped image. Confirm plugin failure leaves the panel and machine session usable.

## 11. Make installation, updates and diagnostics workable

- [ ] Deliver a reproducible, versioned image with checksum, hardware compatibility table, first-boot machine setup, and a quick-start guide. Verify appropriate writable storage sizing and expansion policy for settings, content, staging, logs and job files while retaining the read-only-root design where possible.
- [ ] Add an update and rollback path that preserves settings, controller profiles, credentials, installed content and edits according to documented migration rules. Validate source and integrity before activation. Plan recovery from interruption during migration, damaged state, failed boot or exhausted space.
- [ ] Wire desktop switch and return through existing service hooks. Define behavior during active jobs or uncertain controller state. Provide routine shutdown/restart controls and an accessible recovery path if display or input initialization fails.
- [ ] Provide bounded diagnostic history and an export path for release version, devices, last errors, job/session transitions and update status. Exclude credentials from diagnostic exports. Document troubleshooting for serial permissions, wrong firmware generation, networking, stale readings, file transfer and recovery.
- [ ] **Exit check.** Install from a blank supported card, configure and reconnect after reboot, switch desktop and back, update with existing operator data, force a failed update or restore, and recover from a corrupt interface without losing the valid machine configuration.

## 12. Qualify and release

- [ ] **Automated gate.** Run native engine qualification, Linux display/input and transport suites, portable machine service tests, normal Pi-host integration tests, interface link and capability checks, and image assembly through the remote build route. Add a packaged-image emulator test for connection, stale state, simulated job operation, file import, settings persistence and restart. Preserve known-good baselines.
- [ ] **Physical Pi gate.** Boot the actual candidate image on every supported Pi model. Check display mode, rotation and touch mapping, keyboard/mouse, reconnect, and supported encoders, buttons or pendant. Run real wired DHCP, direct Ethernet sharing where advertised, Wi-Fi association and persistence, and console/SSH login checks. Exercise the enabled serial and network links against real supported Smoothieboards.
- [ ] **Reliability gate.** Run a representative long job workload, test UI responsiveness under telemetry and transfer load, and check memory and storage growth. Run the planned 20 isolated Pi power-loss cycles with filesystem and data readback, including interruption during settings or content writes. Keep machine outputs inhibited for power-cut and destructive fault tests unless a specific authorized procedure requires otherwise.
- [ ] **Machine gate.** Execute the mill, printer and laser acceptance scenarios above using the release image. Record controller outcomes, recovery behavior and supported limits. Re-run the affected workflows whenever the release image changes in a way that could invalidate the evidence.
- [ ] **Release gate.** Publish the actual supported matrix in `documentation/targets.md` and document machine setup, job file intake, known limits and recovery. Add the appropriate changelog entry with implemented changes. Report any incomplete combination explicitly. An emulator or isolated driver pass cannot close a physical or live-job acceptance row.

## Sequencing and definition of done

1. Establish the inventory, host composition and a read-only live connection.
2. Close control, authorization, stop and recovery checks before enabling production machine actions.
3. Demonstrate one complete file-to-finish workflow through the packaged image. Extend the same job and fault contracts to the other machine types.
4. Finish machine-specific workflows, extension parity, installation, update and recovery. Appliance and extension work can proceed once their shared contracts are established.
5. Qualify the release image on physical Pi hardware and representative machines. Daily-use acceptance means an operator can install, connect, prepare, import, run, monitor, stop, recover and maintain each advertised combination through its documented normal workflow.

## Initial checkout reconciliation

The initial image lacked the machine service and transports. The current recipe includes both. Emulator and replay results carry forward within their tested scope. Physical acceptance remains open.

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

### Implementation disposition

| Inventory group | Next action |
| --- | --- |
| Query and refresh | The read-only grant passes production replay. Atomic link-loss updates and automatic re-verification passed the 41-check serial replay (receipt `87b1dea8d2964c5ca316012e5528e0d5`). Later manual controls and physical links need verification. |
| Console, home, jog, stop, work offset, Z offset, babystep, output, override, tool selection | Portable request kinds exist. The current Pi effect loop denies these mutations before worker submission. Add operation-specific host authorization and verify delivery and observed outcomes against the [operator authorization checklist](2026-11-24-raspberry-pi-operator-authorization.md). |
| List controller programs | Read-only request and production file-list replay exist. Qualify list availability and stale listing behavior per controller profile. |
| Pause controller playback | The Pi host admits only the parameterless Pause intent from enabled, visible shipped Job or machine-specific Run controls on the initiating screen, after checking trusted source and physical input dispatch. The separate profile gate and observed hold outcome still require current packaged and physical qualification. |
| Select a controller program | The Pi program review offers a separate Select action after verified V2 network publication. The worker rechecks the installation, reviewed bytes and idle state, then requires the controller to confirm the opened path and size. Native firmware simulator selection and same-size replacement rejection passed. Packaged panel replay and physical qualification remain open. |
| Start, resume and cancel controller playback | Portable request kinds exist. The Pi effect loop still needs operator authorization routes for these requests. Verify running, resumed or cancelled state independently of command acknowledgement. |
| Machine connection and profile setup | Durable save and switch passed host replay (dispatcher receipt `3bcc36c31f8241899febddfa52d89fcb`). Verified the retained replay digest and zero exit. Its 17 results include valid-profile save, profile switching with traffic on both peers, and pre-wire rejection of a mismatched USB identity. Physical persistence and power-loss checks remain open. |
| File intake and review | Isolated image guest passed program intake, mounted picker and review rendering (`62df2d1904fc4bebb6e7edc9f759b9f7`). |
| Transfer a reviewed program to the controller | The Pi effect loop routes trusted transfer input to the worker, which checks the reviewed bytes and the live V2 controller markers. Simulator evidence covers staging, verification and publication. Verify this route in the packaged panel and finish the verified-selection handoff before enabling playback. See [transfer candidates](2026-11-24-raspberry-pi-controller-program-transfer.md). |
| Framing, probing and filament change | The shipped screens contain disabled controls for these workflows. Add explicit profile-gated operations and verify the required physical observations before enabling the UI. |
| Network, login and interface selection settings | Existing Linux host routes. Verify at packaged-image level and retain physical checks. |
| Display, favorites and gestures settings | Reconcile persistence and live behaviour during host and appliance work. A successful settings write alone is insufficient. |

No physical combination is currently qualified. Use the following candidate sets to schedule physical tests. For every executed row, record the exact Pi revision, display model and input device, controller board and firmware build, machine and configured modules, image checksum, and observed result. Expand a grouped row into individual tested combinations before publishing support.

| Candidate Pi and operator input | Controller link | Machine coverage | Evidence and next check |
| --- | --- | --- | --- |
| Pi 4 and Pi 5 with official seven-inch touchscreen | V1 USB serial with stable USB identity | Mill, printer, laser | Linux pseudo-terminal replay covers read-only queries. Verify USB identity, permissions, unplug and replacement on each candidate Pi before live jobs. |
| Pi 4 and Pi 5 with HDMI and USB keyboard/mouse | V1 USB serial with stable USB identity | Mill, printer, laser | Native and emulator input evidence is available. Verify actual display modes, focus and input-loss behavior, then repeat the serial acceptance checks. |
| Pi 4 and Pi 5 with either qualified display/input setup | V1 and V2 Pi header serial | Mill, printer, laser where the controller exposes a compatible serial port | Confirm exact board pinout and electrical levels, serial console configuration and stable device path. Verify real controller framing, disconnect and recovery independently of USB results. |
| Pi 4 and Pi 5 with either qualified display/input setup | V2 USB serial with stable USB identity | Mill, printer, laser | Verify identity and response parsing against the actual V2 build, followed by serial faults and machine workflows. |
| Pi 4 and Pi 5 with either qualified display/input setup | V2 network command channel over wired Ethernet, with Wi-Fi as a separate candidate | Mill, printer, laser | Profile and transport code accept the V2 route. Verify the actual controller command endpoint, address changes, network loss, reconnect and machine behavior. |

V1 networking and pendant input have no candidate support row. The local USB inventory has no identifiable physical Raspberry Pi test fixture. The approved physical fixture and real-machine acceptance results remain open.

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
