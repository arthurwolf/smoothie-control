# Raspberry Pi portable-operation coverage

## 2026-12-28 · Explicit retry

- [x] Linux simulation · 190 serial checks · [stale retry denied](../proof-matrix/receipts/pi-retry-retry-20261228.json) and [stale disconnect and switch denied](../proof-matrix/receipts/pi-retry-switch-20261228.json).
- [x] [Storage worker exception](../proof-matrix/receipts/pi-retry-error-20261228.json) · returned a profile error without ending the panel process.
- [ ] Packaged host · retry while the controller profile is edited, the screen changes or input disappears. Verify zero new connections for a stale request. Exercise the alarm overlay separately.

## 2026-12-28 · Controller worker retirement

- [x] Local Linux one-core · 321 network checks under address and undefined behavior sanitizers · two abandoned lookups maximum · numeric endpoint still available · six fragments 50 ms apart exceeded one 150 ms deadline · interrupted response remained uncertain · `pi-controller-wait-timeout-20261228`
- [x] Local Linux one-core · 186 worker and serial checks · V2 handshake response withheld · worker closed the socket and joined within 2 s despite 10 s read timeout · no reconnect · `pi-controller-wait-owner-20261228`
- [ ] Packaged Pi · change profiles during stalled controller connection and active file transfers · measure input responsiveness and shutdown · verify no delayed commands on a replacement link. Timed-out system lookups may still finish in isolation. The transfer adapter uses its own two-second network limits.

## 2026-12-28 · Optional firmware version in Controller setup

- [x] Local one-core · 29 shared-engine tests and 588 assertions · field, version mismatch, generation mismatch, preservation on scan and withdrawal of Pause, Cancel and Stop on edit · `pi-version-form-20261228`, `pi-version-scan-20261228`
- [x] Local one-core · 174 serial replay checks · pinned file preflight · M115 before Idle and Run queries · revoked request silent · replaced build stopped after M115 · `pi-file-check-idle-20261228`
- [x] Linux one-core loopback · disposable Smoothieware V2 `native-experimental` · network discovery 5318 ms · transfer readback, same-size replacement refusal, installation recheck, single selection · `pi-network-build-worker-20261228`
- [x] Five controller fixture tests and 34 collector tests · reject malformed build labels, ambiguous records and guest fixture version disagreement · `pi-network-build-version-20261228`
- [ ] Packaged network staging, publication and file selection with a pinned build · replace build between calls · verify no next write
- [x] Local one-core · 170 serial replay checks · expected `replay` accepted, `replay-other` rejected, only M115 transmitted in both fixtures · `pi-version-serial-20261228`
- [x] Local one-core · firmware recheck after verified connection · 173 serial checks, 14,015 native checks, 306 Bun tests, 47 shared scenarios and 502 events · absent or different version closes the transport without sending the queued temperature request · `pi-recheck-renew-20261228`
- [x] Profile and travel storage · permission changes on version edit rejected until controls are disabled · version, controller and mapped axes isolate pinned records · legacy limits preserved · `pi-version-permissions-20261228`, `pi-version-storage-20261228`
- [x] Local collector · 34 tests · missing, repeated and malformed boot identifiers rejected · `pi-version-collect-20261228`
- [ ] Lite network snapshot `1d70ada37a4343788c1fda5aef5858f2` · admission timed out after three hours before compilation · worker absent · supersede with current operator feedback and pinned firmware fixture
- [ ] Dispatcher · Lite first demo boot failed in `22f20de851e24845931c72234a9bb76b` · timeout waiting for bootfs and scdata before first frame · retry with one emulated CPU submitted before version-specific travel storage
- [ ] Rebuild both variants from the updated snapshot · save fixture42, recover required version after guest restart, save X travel 0 to 125 mm and 600 mm/min, verify both on a third distinct boot · retain captures and pi-version.json
- [ ] Verify controller replacement, firmware changes, saved settings and restored travel on physical setups · version strings do not establish device identity

## 2026-12-28 · Manual V2 configuration discovery · Local one-core fallback

- [x] Home → Settings → Discovery · 8 authored controls per family · mill, printer, laser · packaged source and visible enabled control required
- [x] Linux serial replay · 154 checks · M115 before discovery · no configuration request at boot, without playback evidence or during motion · one `cat /sd/config.ini -d` after idle checks · laser detected, raw configuration absent from result
- [x] Portable service · 13,821 reported native checks · 297 TypeScript machine and discovery tests, 3,220 assertions · stale evidence refused · partial configuration discarded after alarm or startup banner
- [x] Profile and policy · serial V2 policy replay · V1 excluded · extra path, unrelated page and disabled control rejected
- [x] Native and TypeScript · simulated 5 s delay, split terminator, missing file, aborted transfer, cumulative overflow (two 2,049-byte records against a 4,096-byte limit), lost terminator · no automatic retry
- [x] Synthetic USB peer · 8 tests · single manual read, identity before read, telemetry before and after read, early/duplicate/mutating commands rejected
- [x] Printer 800 × 480 · extruder and heated bed labels and clip bounds · shared engine
- [x] Disposable V2 network firmware · pinned installation · 5,041 ms read · status after read · changed installation blocked discovery before dispatch
- [x] Disposable V2 · changed marker before Select → verified original installation on a new connection → prior publication refused → fresh transfer selected once · `pi-network-replacement-20261228`
- [x] Shared engine · `253-discovery-labels-integration.test.ts` · 11 tests passed, 1,393 assertions · pending read disables repeat input · unsent, unknown, rejected and acknowledged replies · visible labels, no outgoing machine requests on feedback
- [ ] Packaged network discovery · printer Settings → Discovery → Read → Back → Home → file transfer · capture and verify on both variants
- [ ] Desktop image · `operator-v2-discovery` · packaged control source checks, delayed peer, equipment screenshot and transcript · submitted before mid-read alarm/reset changes
- [ ] Packaged and physical · actual five-second firmware delay, configuration size limits, reset during read, malformed or missing file, subsequent poll recovery

## 2026-12-28 · Status telemetry · Local one-core fallback

- [x] Native `sc_machine_tests` · 13,606 reported checks · `telemetry_parity.cpp` assertions passed
- [x] `packages/machine` · `bun test src/test` · 273 tests across 13 files · 2,595 assertions
- [x] `Run|F:x,100|L:40|L:41|S:0.5` · no feed override, laser power or spindle speed from this report
- [x] Laser profile · `Run|L:0|S:0.5` → 0% laser power, no spindle speed · `Idle|WPos:0,0,0` → no laser reading
- [x] V2 selected file · negative timing or progress reply → disputed selection, no idle clearance
- [ ] Packaged and physical panels · run to idle, missing readings and controller change · verify units, stale indicators and profile identity

## 2026-12-28 · Controller file cancellation · Local one-core fallback

- [x] V1 serial profile · independent `allow_job_cancel` opt-in · missing USB serial, malformed setting, V2 rejected
- [x] Host permissions · reviewed path, operation, origin, control uniqueness, revocation and expiry
- [x] Shared engine · `208-operator-cancel` and `243-controller-choices` · 589 tests, 3,805 assertions
- [x] Controller form · separate Stop and Cancel fields · `243-controller-choices` rerun · 17 tests, 380 assertions
- [x] Portable service · `sc_machine_tests` · 13,541 checks including V1 abort, stale playback, replacement, reported name only, path mismatch and missing reply
- [x] Linux pseudo-terminal replay · 134 checks · no abort on unnamed byte progress · queued result retirement checks included
- [x] Synthetic cancellation denial · 63 emulator metadata cases, 33 collector and 8 controller tests · disabled control missing, enabled, duplicate, offscreen, wrong family or truncated metadata rejected · injected abort refused · `pi-collect-cancel-20261228`
- [ ] Packaged printer 800 × 480 · read-only controller · open cancellation review from Job, tap the disabled confirmation, verify the denial and no wire write · new `cancel-denied.png` required on the next paired image run
- [ ] Packaged Pi · reviewed controller file → active playback → Cancel → current job and output observations
- [ ] Physical V1 USB · queued movement, heaters, spindle and laser state after cancellation

## 2026-12-27 · Pause and panel checks

| Test scope | Passed | Dispatcher receipt |
| --- | ---: | --- |
| Missing Pause acknowledgement across job and run layouts | 42 tests, 252 assertions | `2ee6f73b107e4b0da8efebc06c43e02a` |
| Pi settings and program library snapshot | 105 tests, 1,400 assertions | `663ede225f5947acb4c90ca4d6e3fb93` |
| Linux serial, network and simulated serial controller | 32, 273 and 118 checks respectively | `feba2ed5d53b4b6eabf9ae939e97b478` |
| Emulator metadata, simulated peer transcripts and image collector | 43 checks, 7 tests and 21 tests respectively | `4a47a0298a4e4fa9b446a2e01a8aea96` |
| Native preflight including travel storage and audio routing | 8 suites | `040eaeb8c2c14db089cb0e7723189c32` |
| Duplicate controls, invalid origins and extra intent fields | Native permissions test and syntax checks for the panel, worker and both replay sources | `941494cc5e0c48ee90d8c8cdc02820a2` |
| Serial terminal validation, stalled write, closed channel and refusal of the next write | 44 serial checks with sanitizers | `5e12709faaef481498877d8430657380` |
| Emulator metadata, simulated peer and collector including mismatched disk and damaged offline bundle | 43 checks, 7 tests and 22 tests respectively | `5e12709faaef481498877d8430657380` |

- [ ] Packaged Lite and Desktop · acknowledged Pause · one `M25`, subsequent playback report and paused screen
- [ ] Packaged Lite and Desktop · withheld acknowledgement · one `M25`, fresh identity and playback report, persistent delivery warning
- [ ] Packaged Lite and Desktop · Pause disabled · read-only transcript
- [ ] Packaged Lite and Desktop · wrong USB serial · recovery screen and zero controller commands
- [ ] Packaged Lite and Desktop · software Stop enabled · a single `M112` after identity and playback, visible outcome
- [ ] Packaged Lite and Desktop · software Stop disabled · unavailable control and read-only transcript
- [ ] Physical panel and controller · observed motion, queued commands, interlocks and recovery for each machine

This is a source comparison on 2026-12-23, not a qualification result. The portable operation catalog is `native/machine/src/protocol/supported_operations.cpp`; Raspberry Pi operator grants are in `native/host-linux/src/operator_control_policy.hpp`, with additional identity, profile and transport checks in the host. A catalog entry does not prove that the configured firmware has the module or that an acknowledgement means physical completion. Individual authored controls and responsive variants still need the inventory described in `2026-12-23-raspberry-pi-action-inventory.md`.

| Portable operation | Declared capability | Current Pi path and remaining work |
| --- | --- | --- |
| Firmware identity, machine configuration, status, position, temperature, endstops, homing, playback progress, playback time and modal state queries | The corresponding `query.*` capability | Observations use a separate restricted grant. Configure and qualify each supported firmware and transport; distinguish unknown and stale data from confirmed state. A reported build is not physical controller identity. |
| Controller file list | `job.list` | Observation path; the panel profile currently enables listing for V1. Qualify version and transport behavior, bounded listings, stale state and errors. |
| Controller file select | `job.select` | Separate reviewed-selection grant and verified-transfer path. Verify selected bytes, profile and identity after interruption and replacement; selection is not authorization to start. |
| Pause | `job.pause` | Narrow parameterless grant for specific shipped controls with further host and profile checks. Qualify acknowledgement, observed player state, queued motion and reconnect. |
| Software stop | `stop` | In-progress narrow V1 USB opt-in for the shipped Stop control. Verify queue saturation and delivery uncertainty. Software stop is not a hardware emergency stop. |
| Home | `home` | Not authorized as a Pi operator mutation. Require verified axis mapping, homing policy, fresh state and observed outcome before granting. |
| Jog and coordinated XY move | `jog`, `move_absolute_xy` | Pi motion disabled. Machine-frame checks require `jog.machine_limits`. Verify profile activation, fresh homing, rounding and input loss through the packaged host. |
| Output | `set_output` | Not authorized as a Pi operator mutation. Configure and qualify each heater, fan, spindle, laser and auxiliary mapping, range and applicable safety prerequisites. A setter acknowledgement is not output readback. |
| Start and resume | `job.start`, `job.resume` | Pending identity, reviewed selection, player state, uncertain acknowledgements and restart checks |
| Cancel | `job.cancel` | V1 USB opt-in · verified serial · reviewed active selection · packaged and physical checks open |
| Override, babystep, Z offset, tool and work offset | `override`, `babystep`, `z_offset`, `tool`, `work_offset` | Not authorized as Pi operator mutations. Qualify machine-specific bounds, semantics and readback. Acknowledgement does not establish a physical position or selected tool. |
| Unlock and console command | `console` | Not authorized as Pi operator mutations. Define an explicit privileged workflow and independent alarm/state observations before exposing either. |

The common operation catalog does not list `job_delete`, `job_move` or `probe_cycle`. The V2 protocol profile separately adds delete and move with `job.delete` and `job.move` capabilities, and the portable service handles `probe_cycle` through its probe channel, which requires a verified V2 build and additional capabilities. The Pi operator policy currently denies these mutations. Trace each UI path and qualify the host and controller behavior before enabling them. A profile capability flag alone is insufficient: the Pi must admit the specific trusted user action, verify the current controller and state, and show its actual result. Plugin effects and dynamic actions are not covered by this comparison.

The Pause, software Stop and reviewed-program selection and transfer guards now share the appliance-setting guard's visible-bounds check, requiring the button's bounds to intersect its clip. Added policy cases for fully clipped Pause and Stop controls and partly visible program selection; these changes have not been tested. Also exercise keyboard activation and the actual packaged controls before treating the operator-control boundary as qualified.

The literal screen scan refreshed on 2026-12-24 found these request kinds. Counts are authored occurrences across responsive variants, not reachable controls or supported operations. The linked action tables identify each source and control; policy and feedback still require control-by-control verification.

| Authored request | Occurrences | Pi disposition to verify |
| --- | ---: | --- |
| `query`, `refresh_status` | 44, 247 | Restricted observations; each query requires its own profile capability. |
| `job_list`, `job_select` | 58, 28 | Listing is observational; direct selection is denied. Reviewed selection uses a separate host path. |
| `job_pause`, `stop` | 84, 10 | Only specifically approved controls and parameterless requests may pass; additional host, profile and transport checks apply. |
| `home`, `jog`, `move_absolute_xy` | 48, 112, 8 | Denied pending profile and motion-bound qualification. |
| `job_start`, `job_resume` | 32, 56 | Denied pending job-state and authorization work. |
| `job_cancel` | 8 | V1 USB opt-in · `shared/machine-v1/common/cancel-confirm.yaml` |
| `set_output`, `set_override`, `set_babystep`, `set_z_offset` | 474, 357, 14, 16 | Denied pending supported mappings, bounds and observed-state qualification. |
| `set_tool`, `set_work_offset`, `console_command` | 40, 489, 7 | Denied pending machine-specific authorization and verification. |
| `job_delete`, `job_move`, `probe_cycle` | 21, 21, 8 | Denied by the current operator policy. V2 has separate file-operation catalog entries and a probe channel; their Pi UI paths and firmware behavior need qualification. |

The 44 literal `query` occurrences request firmware identity (27), homing (8), machine configuration (8) and status (1). The 247 refresh requests use the portable service's refresh path. The file-list requests include dynamic folder and prefix expressions; the counts do not validate their values or establish that a given controller permits listing.

Software-stop latency remains open. The Pi worker gives an approved stop queue priority and revokes an in-progress selection or transfer. Selection checks that revocation while awaiting controller responses, but the same worker also performs synchronous file reads and network operations, which may delay the next check. A stop approval expires after 500 ms, so a blocked worker can reject a stop before it reaches the controller. The currently approved stop is limited to verified USB; qualify that path during controller-media selection as well as future stop and transfer combinations. Make blocking operations interruptible at bounded latency or design another transport-safe priority path; do not extend the approval lifetime merely to conceal a blocked worker, since a delayed request could affect a later machine state. Keep identity and session checks, report uncertain delivery, and test stop during selection, transfer, stalled reads, queue saturation and disconnect. Measure end-to-end delay; a software stop never substitutes for the independent hardware emergency stop.

The reviewed-file reader now checks the current authorization between 64 KiB reads and after the final metadata check. Both local library staging and controller-media selection pass their existing revocation checks to it. A focused remote test passed complete reads, cancellation before and during a multi-chunk read, and a size mismatch (dispatcher receipt `e3ffcc3aa79745379567aa09e2da0b4a`). A separate remote syntax-only compile passed for the two integrated callers (receipt `32a4147d4aa1456a8803e1b7edf58931`). A later remote transport suite passed the reader cases, 32 serial checks, 259 network checks and 110 simulated-controller checks (receipt `a2904ab2fb584455bf938031ee2589de`); the changed reader, caller and test source hashes matched the checkout when checked. This suite does not measure stop latency during a stalled file read. A full packaged application build and controller replay remain open. A single `pread`, file open, metadata operation, digest calculation or network call can still block or delay the worker, so chunking alone does not establish a stop-latency bound.

An Arm application cross-build passed with the pinned compiler and graphics archives (receipt `20235bccad964caf88acada39f3f85e3`). Ten source inputs have changed since that snapshot, including the operator policy and login adapter; the executable is not the current image candidate.

A focused native policy test passed for the snapshot containing the Pause, Stop and reviewed-program visible-button intersection checks (receipt `8cfc97b50d054af2acb94c687f41e74d`). The policy and fixture have since changed for the password control, so this is not verification of the full current policy or the packaged input path.

## Network transport

Linux HTTP transport previously compared the response buffer length with itself while waiting for the next chunk. The corrected predicate captures the previous length. The split-response regression and the rest of the Linux network transport suite passed 260 checks under address and undefined-behavior sanitizers (receipt `d2815e8d07b847959be1c286642646d8`). The monitor lost visibility as the job completed; the dispatcher receipt and exit record establish the result. Packaged-image and real-controller network acceptance remain open.

A later policy and transport run passed 32 serial checks, 260 network checks and 110 pseudo-terminal machine replay checks (receipt `01d2d86b17fe470eb8fa1a015f752892`), despite its monitor losing the worker at completion. Six of 284 recorded inputs changed afterward, including the linear-jog and touchscreen work; the policy and transport source inputs were unchanged. Re-run the combined current checkout and do not infer physical-controller acceptance.

## 2026-12-28 · Physical travel and coordinated XY

- [x] Linux one-core · travel version 1 · machine frame, explicit mapping, controller binding and reviewed storage · `pi-directory-travel-20261228`
- [x] Local one-core · 13,853 native checks and 293 TypeScript tests · `jog.machine_limits` · requested and encoded coordinated endpoints, negative work coordinates, origin tolerance, rounded physical overtravel
- [x] Local native and TypeScript · `!!`, `ALARM:1`, `Alarm:2|MPos:0,0,0,0` · previous and mid-alarm homing invalid after Idle · fresh post-alarm evidence accepted
- [x] Local Linux · disabled homing blocks travel editor · profile store and travel tests · `pi-travel-storage-flags-20261228`, `pi-travel-alarm-reference-flags-20261228`
- [ ] Dispatcher · rerun with explicit empty machine-frame overrides for six work-frame fixtures and post-alarm homing tests · packaged controller replay and physical alarm recovery still open
- [x] Local one-core native `sc_machine_regressions` · homing at 102 ms · X referenced at 201 ms, unknown at 202 ms despite fresh X_min and position · new unhomed X accepted · forced expiry clears referenced rotary axis
- [x] Local one-core · 13,955 native checks, 304 Bun tests, 46 shared scenarios and 495 events · `pi-travel-handoff-ack-20261228`, `pi-travel-alarm-ack-20261228`
- [x] Homing reply · split data and acknowledgement, inline acknowledgement, partial axes, duplicate reports and rejection · fresh at 99 ms, no command at 100 ms despite delayed acknowledgement
- [x] V2 simulated selection · contradictory idle → Start rejected without sending bytes → fresh idle and new selection → matching byte count → Start accepted
- [x] Physical-frame profile only · reject missing feed ceiling, unreferenced axis and out-of-range start · legacy work-frame profile unchanged
- [ ] Pi motion grants remain disabled · missing live homing, verified build, fresh travel binding and qualified physical setup

## Travel bounds before enabling Pi motion

The current profile has one `axis_limits` map with no declared coordinate frame. The native and TypeScript serializers compare linear jogs with the work-position observation, while probe search and probe-cycle checks use machine position. Coordinated XY movement reads both frames but compares its work-coordinate targets to the same bounds. Rotary jogging uses a fresh machine-position status sample; the native bounded linear-jog branch does not require its position sample's timestamp to match the latest status timestamp. A work offset or stale position can therefore change the bounds decision without reflecting the current physical machine position. The Pi motion grant remains closed.

`snapshot.timestamp` is also advanced by non-status observations, including temperature and job reports. An optional machine-snapshot field now exposes the status observation time and clears it when status is retired. Rotary jog, probe and paired XY serializers, the native probe boundary and authored screen guards now use that field. The generated component registry has been rebuilt. The focused browser suite passed 158 tests covering the corrected rotary exact-entry screens and coordinated-move display (receipt `940949331027402f9ea602e12723913a`). This timestamp change does not qualify travel bounds or permit Pi motion.

The current machine-service snapshot, including the native probe-boundary change, passed generated-contract checking, 203 TypeScript tests, 10,598 native checks and 45 cross-language parity scenarios (receipt `956c6f8e006d4e3b989a478aefc3a557`). These checks do not qualify Pi motion or physical travel bounds.

Bounded linear jogging now requires the position to belong to the latest status observation in both native and TypeScript serializers, including when unrelated telemetry advances the general timestamp. Generated-contract checking, 10,604 native checks, 204 TypeScript tests and 45 cross-language parity scenarios passed (receipt `49520ee8624347bd8b28a39f1994a194`); all 1,333 recorded inputs matched the checkout at verification. This does not resolve the coordinate-frame ambiguity or enable Pi motion.

Shared engine sources changed after the earlier screen run. A fresh WebAssembly build and 158 focused screen tests passed (receipt `d1b2aa2d511c4747bb9cd7aeafb1eeff`); its source hash `8719775deac9bc06f3f4a79dcf5da880a5ba6c91ae98121bb158ce383863f63f` matched the checkout before the generated module was updated. This does not qualify machine travel bounds or physical operation.

Profile design decision: add a separately versioned machine-frame travel record rather than reinterpreting `axis_limits`. Each enabled axis must name its existing mapped identity and unit, finite minimum and maximum, and positive feed limit. Bind the record to a verified controller identity and firmware generation; reject missing, mismatched or unsupported records. The identity mechanism must be qualified separately for each transport: the current installation identifier is only configured for V2 network profiles, and a USB serial number alone does not prove which machine is attached. Existing profiles remain valid for their previous consumers but cannot authorize Pi motion until an operator explicitly reviews and saves the new record. A profile save alone does not establish homing, the current position, controller identity or independent protective functions.

Consumer inventory: legacy axis limits are read by native capabilities, configuration validation, probe channel, G-code serialization and telemetry projection; the TypeScript service has corresponding capabilities, configuration, serialization and telemetry consumers. The probe channel has no direct TypeScript counterpart. Account for all of these when introducing the new record; do not make a machine-frame claim merely by exposing the existing limits in telemetry.

For the earlier snapshot containing the new field and serializers, generated type contracts, 203 TypeScript tests, 10,544 native checks and 45 cross-language scenarios passed (receipt `5bb9b8f7628948febf1021b5810ee59d`). The same job subsequently failed because its browser toolchain path had expired; it predates the probe-boundary and screen-guard changes. A current shared-engine build and further tests remain necessary.

- [ ] Define a versioned profile meaning for physical travel bounds, units, homing and controller identity. Legacy bounds are ambiguous: retain their old interpretation where existing hosts require it, but do not silently migrate them to a physical safety claim or admit Pi motion from them.
- [ ] For each admitted linear or rotary axis, require supported firmware, explicit mapping, finite ordered machine-frame limits and feed limits, a current homed state and fresh machine-position observations bound to the current session. Treat reset, disconnect, controller replacement and stale observations as loss of authorization.
- [ ] For relative jogs, check both the requested target and the target implied by the serialized, rounded delta against machine-frame limits. For coordinated work-coordinate moves, validate the work-to-machine transform from a same-observation pair and check both requested and encoded machine targets. Reject missing, inconsistent, non-finite, stale or out-of-range inputs; do not infer a transform from an unrelated observation.
- [ ] Keep the C++ and TypeScript contracts, validation and serializers equivalent. Audit probing and every other `axis_limits` consumer, then provide an explicit profile upgrade path and operator feedback for profiles needing review.
- [ ] Test nonzero work offsets, negative coordinates, both endpoints, rounding across each limit, missing or old homing and positions, changing offsets, stale sessions, controller reset, consecutive jogs and rejected profiles. Verify shared-runtime parity, then exercise the actual Pi control and transport with output disabled before any authorized physical machine check. Software bounds do not replace independent limits or an emergency stop.

## 2026-12-26 travel record

The [prefilled travel replay](../proof-matrix/receipts/pi-travel-prefill-20261226-db1409b833.json) passed four display sizes and 100 assertions. The saved X maximum of 0 mm and A feed of 60 degrees/min remained unchanged while the other four values were edited. All six labels retained their units. This used the existing generated engine on one local core at 03:38:41 Paris time. The primary dispatcher host reported load 80.83 on 46 processors, old-ni refused the connection and bigram was unreachable. The nine image collector tests also passed on this fallback, including truncated downloads and retry after a storage error.

At 03:34:24 Paris time the one-core run passed the operator policy executable, including the 500 ms cutoff, the diagnostics fixture with four executable and checksum combinations, and shell syntax on the image and emulator scripts. The worker, session, profile test and simulated staging test passed C++ syntax checking. The primary host reported load 76.50 on 46 processors and both alternate hosts were unavailable. Rebuild and run the complete integration suites on the dispatcher.

The panel now receives the original monotonic status time from the Linux worker. It expires the travel comparison at the configured telemetry deadline, including when a delayed report reaches the panel or the worker hangs. The [Linux travel and profile fixture](../proof-matrix/receipts/pi-travel-storage-20261226.json) passed the timeout boundary, stale delivery and future timestamps on one local core at 03:50:04 Paris time. The primary host reported load 73.67 on 46 processors and both alternate hosts were unavailable. The combined image and emulator command is `bash distribution/pi-image/dispatch.sh lite travel-reboot`. Require both compared archive hashes and the separate replay result before recording a pass.

Input retirement now clears the panel's transfer consent and verified selection state as well as revoking the worker request. Test loss during staging, after publication before selection and while a result is queued. Check that the operator sees an uncertain outcome and must review the file again. The fixture in `v2_firmware_staging_test.cpp` covers the worker side only. Recheck Pause and Stop expiry at 500 ms and immediately before that deadline. Physical disconnect and independent stop checks remain open.

The current native and TypeScript serializers already select the latest status machine position for a linear jog when `jog.machine_limits` is true. Both contain a test for a work position of 0 with machine X at +5 and a +1 move beyond +5. The earlier linear-jog audit describes the default path. No Pi profile currently grants this capability.

The candidate Linux decoder in `native/host-linux/src/pi_travel.hpp` reads a separate version 1 travel mapping. It requires `frame: machine`, the configured firmware generation, the configured USB serial or installation identifier, homing observation enabled and a complete axes mapping keyed by controller letters. Each axis uses its configured unit, min, max and max_feed_rate per minute. This decoder validates configuration only. It does not publish limits, establish identity, enable motion or verify that the physical machine is homed. The local profile test passed. Verify the complete packaged route and live session checks before considering a motion grant.

The Linux host now opens Machine travel from the saved profile, validates all mapped rows, previews values, requires a separate save, compares the reviewed storage revision under a directory lock and reads the saved record back. The diagnostic uses the last machine-coordinate status sample and displays missing axes, unconfirmed homing and out-of-range readings. Motion authorization remains separate. These paths need integrated Linux, packaged and hardware checks.

The [shared-engine keyboard test](../proof-matrix/receipts/pi-travel-screen-20261226-1b933b01f0.json) passed four display configurations and 40 assertions on the local one-core fallback. It entered X from −50 to 0 mm at 600 mm/min and A from −90 to 90 degrees at 60 degrees/min, checked the review payload, saved revision 12 and retired the draft at revision 13. This covers the generated engine recorded in the receipt. Current native parity, storage, touch, physical input and actual machine operation remain open.

### Rapid reconnect and transfer observations

- [x] Linux pseudo-terminal replay in remote build `3bf4ea8536f34b5c88b8ac0c23f55a66` passed 115 checks. Back-to-back Disconnect and Connect produced a different verified session. The replacement controller received exactly three M115 queries across three connections and no other commands. The same build passed 32 serial and 260 network checks.
- [ ] Repeat the transport suite with the revised transfer permission checks and current portable service. The remote replay above predates those changes. The worker and replay test have since changed to retire a queued identity immediately at Disconnect. Check the first update before waiting for the close, then verify the new session. Qualify rapid reconnect on physical links separately.
- [x] [Transfer permission checks](../proof-matrix/receipts/pi-motion-sample-policy-20261228.json) · ordered, acknowledged motion and playback replies, exact freshness deadline, retained selection, contradictory playback, invalid timestamps, empty idle player and completed job.
- [x] [Linux serial simulation](../proof-matrix/receipts/pi-motion-sample-serial-20261228.json) · 186 checks including firmware replacement before motion and playback queries.
- [x] [Disposable Smoothieware V2](../proof-matrix/receipts/pi-player-state-20261228.json) · empty player with no path and an idle timestamp, then a selected file with the exact path and no idle timestamp. [Image collector](../proof-matrix/receipts/pi-player-collector-20261228.json) · require both in order.
- [x] [Disposable Smoothieware V2 playback](../proof-matrix/receipts/pi-playback-done-wire-20261228.json) · ten-byte comment file · M27 → SD printing byte 0/10 · M24 → ok then Done printing file · M27 → Not currently playing then ok. [Collector](../proof-matrix/receipts/pi-playback-done-collector-20261228.json) · ordered, unique completion evidence.
- [ ] Panel Start and Resume · M24 acts on the open file without specifying its name. The isolated test has exclusive access to a disposable player. Test replacement and lost acknowledgements before granting access on the panel.

## 2026-12-28 · Controller storage and transfer interruption

- [x] [pi-profile-store-connect-v1](../proof-matrix/receipts/pi-apply-check-store-20261228.json) Unchanged record accepted. Missing file, exclusive lock, changed bytes and identical bytes under a replacement directory rejected.
- [x] [pi-version-guard-v1](../proof-matrix/receipts/pi-apply-check-grant-20261228.json) Version change with a retained control grant rejected by the profile store test.
- [x] [pi-installation-collect-v1](../proof-matrix/receipts/pi-apply-check-collector-20261228.json) 34 collector tests passed including rejection of missing and inconsistent pre-reset firmware evidence. No guest boot in this test.
- [x] [pi-v2-stalled-transfer-v1](../proof-matrix/receipts/pi-file-cancel-stalled-20261228.json) Both stalled peers saw client EOF within 1500 ms and no retry. 331 sanitizer checks passed.
- [x] [pi-file-transport-v1](../proof-matrix/receipts/pi-file-cancel-tail-20261228.json) 331 network checks including cancellation at 1024 bytes with no tail or readback.
- [x] [pi-network-retirement-v1](../proof-matrix/receipts/pi-file-cancel-owner-20261228.json) V2 fixture withheld handshake reply. Worker joined in less than two seconds. Peer read EOF and the listener saw no pending reconnect.
- [x] [pi-v2-build-v1](../proof-matrix/receipts/pi-file-cancel-sim-20261228.json) Pinned native-experimental selected reviewed file once. Discovery 5184 ms, later status observed. Interrupted upload left no runnable file.
- [x] [Image collector](../proof-matrix/receipts/pi-reconnect-collector-20261228.json) · 34 tests including missing and mismatched boot identifiers for reconnect.
- [x] [Connection review](../proof-matrix/receipts/pi-controller-review-screen-20261228.json) · 33 browser engine tests, 804 assertions with the existing module. Confirm and Keep connection at 320 × 240 and 800 × 480.
- [x] [Operator permission checks](../proof-matrix/receipts/pi-controller-review-policy-20261228.json) · one-second double tap guard, 15-second expiry, job, path, alarm and controller changes. [Linux serial replay](../proof-matrix/receipts/pi-controller-review-serial-20261228.json) · 189 checks including a stale disconnect and replacement request after reconnect.
- [ ] Packaged guest · saved firmware visible after confirmed switch, Keep connection, confirmed Disconnect → Connect without another save, and reboot. Check for fresh frames in the same boot before resetting.
- [ ] Remote motion suite · dispatcher admission timeout before compilation (da6b90e4b6b34baa9e550ca1a793dd44).
