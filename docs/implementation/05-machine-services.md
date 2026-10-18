# Machine services — implementation and validation handoff

Current host qualification: **TypeScript and C++17 compiled/checked and executed successfully**; 77 TypeScript tests, 191 native assertions, fifteen matching cross-language turns and the actual CMake test target. See executable validation below. No physical controller was connected.

Historical source-grant status: **source completion criteria met by manual source readback**, 2026-10-13. Both TypeScript and C++17 implementations are authored. **Source written, not compiled, not tested, not run**; no machine connected. The source grant began about 05:42 Europe/Paris and completion occurred before its four-hour boundary. A sensitive-path false positive temporarily rejected four corrections; after the user's instruction to apply them in all owned languages, the normal edit command succeeded. All four are now present; no hook/config was changed.

## Public boundary and ownership

`packages/machine/src/index.ts` exports `create_machine_service(config: MachineConfig): Result<MachineService>` from `@smoothie-control/machine`. `native/machine/include/smoothie_control/machine.hpp` exports `smoothie_control::create_machine_service(const MachineConfig&) -> Result<std::unique_ptr<MachineService>>`. All public types are canonical Task 01 contracts; internal parsing/arbitration types are private. Both services implement serialized `dispatch` and `dispose` without physical I/O. Native authorization is a non-owning port that must outlive the service.

Author-supplied `MachineIntent` describes an action, never authority. The host constructs `MachineRequest` with origin/grant. Admission validates bounded identity/text and authorization; mutating writes reauthorize immediately before handoff. Plugin and screen origins use the same policy. Configuration capabilities are declarations, not discovered board modules, safety interlocks or grants.

Task 02 owns native composition/transports; Task 03 owns browser composition/transports. Configuration consumes the compatible canonical additions `axis_limits`, `output_map`, machine resource ceilings, idle/running polling cadence and richer snapshot maps. No private public-contract copies, research changes, screen definitions, example packages or fake telemetry were authored. Firmware coordination reports component symlinks named `sc_contracts`/`sc_machine`; this task's manifest depends on `sc_contracts`.

Hosts execute effects FIFO outside dispatch. Channel callbacks preserve the `open_transport` key; individual write receipts preserve the corresponding write key; caller completion retains its original request key. Ticks advance bounded retained input, freshness and deadlines, including when polling is disabled. Neither transport-open nor accepted bytes are firmware acknowledgment. HTTP response metadata is not a command acknowledgment. V2 HTTP configuration selects a WebSocket transport, so the service does not issue speculative HTTP command requests.

## Exact source inventory

TypeScript root `packages/machine/`:

- `package.json`, `tsconfig.json`, `README.md`: private source package, canonical dependency, strict source config and host integration notes; no installed dependencies or generated lockfile.
- `src/index.ts`, `src/service.ts`, `src/config.ts`: public factory, transactional dispatch, event/effect handling and bounded configuration.
- `src/connection_state.ts`, `src/request_policy.ts`, `src/command_arbiter.ts`, `src/delivery_state.ts`: session/correlation, authorization, one-response-owner queue and delivery transitions.
- `src/capabilities.ts`, `src/telemetry_store.ts`, `src/polling_scheduler.ts`, `src/units.ts`: capability models, observed field storage, coalesced polling and dimension-aware conversions.
- `src/jobs.ts`, `src/board_paths.ts`, `src/diagnostics.ts`: exact board listing identities, separate board-path grammar and redacted bounded errors.
- `src/protocol/profile_registry.ts`, `src/protocol/profile_types.ts`, `src/protocol/smoothieware_v1.ts`, `src/protocol/smoothieware_v2.ts`, `src/protocol/supported_operations.ts`: selected dialects, operation metadata and pinned source roots.
- `src/protocol/line_decoder.ts`, `src/protocol/numeric_fields.ts`, `src/protocol/gcode_serializer.ts`, `src/protocol/response_assembler.ts`: byte framing, finite numeric grammar, typed encodings and command-specific reply ownership.

C++17 root `native/machine/`:

- `CMakeLists.txt`, `README.md`, `include/smoothie_control/machine.hpp`: `sc_machine` manifest, source integration notes and fixed canonical factory.
- `src/machine_service.cpp`, `src/machine_config.cpp`, `src/connection_state.cpp`, `src/request_policy.cpp`, `src/command_arbiter.cpp`, `src/delivery_state.cpp`.
- `src/capabilities.cpp`, `src/telemetry_store.cpp`, `src/polling_scheduler.cpp`, `src/units.cpp`, `src/jobs.cpp`, `src/board_paths.cpp`, `src/diagnostics.cpp`.
- `src/protocol/profile_registry.cpp`, `src/protocol/smoothieware_v1.cpp`, `src/protocol/smoothieware_v2.cpp`, `src/protocol/supported_operations.cpp`, `src/protocol/line_decoder.cpp`, `src/protocol/numeric_fields.cpp`, `src/protocol/gcode_serializer.cpp`, `src/protocol/response_assembler.cpp`.
- `src/internal/protocol.hpp`, `src/internal/service.hpp`: private owned records and helper declarations; no platform drivers or public replacement contracts.

## Pinned primary evidence

Primary source read on 2026-10-13. These pins select dialect assumptions; they do not identify a deployed firmware image or prove which modules its configuration enables.

V1 source pin `38e2cc083db0e4f768535a9bf2d32cdf104ea980`:

- [SimpleShell.cpp](https://github.com/Smoothieware/Smoothieware/blob/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src/modules/utils/simpleshell/SimpleShell.cpp): `$G`, `get status`, `$J` and M20 handling.
- [Robot.cpp](https://github.com/Smoothieware/Smoothieware/blob/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src/modules/robot/Robot.cpp): `get_query_string`, M114, modal conversion and direct delta movement.
- [Endstops.cpp](https://github.com/Smoothieware/Smoothieware/blob/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src/modules/tools/endstops/Endstops.cpp): G28/G28.2, G28.6 and M119.
- [Player.cpp](https://github.com/Smoothieware/Smoothieware/blob/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src/modules/utils/player/Player.cpp): M23–M27, `abort_command`, file-selection and progress messages.
- [GcodeDispatch.cpp](https://github.com/Smoothieware/Smoothieware/blob/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src/modules/communication/GcodeDispatch.cpp): M112 exact reply, alarm rejection and splitting uppercase G/M command text.
- [TemperatureControl.cpp](https://github.com/Smoothieware/Smoothieware/blob/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src/modules/tools/temperaturecontrol/TemperatureControl.cpp): M105 current/target labels and configured heater setters.
- [Switch.cpp](https://github.com/Smoothieware/Smoothieware/blob/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src/modules/tools/switch/Switch.cpp), [SpindleControl.cpp](https://github.com/Smoothieware/Smoothieware/blob/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src/modules/tools/spindle/SpindleControl.cpp), [PWMSpindleControl.cpp](https://github.com/Smoothieware/Smoothieware/blob/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src/modules/tools/spindle/PWMSpindleControl.cpp): configured Switch percentage/PWM and dedicated spindle RPM encodings.

V2 source pin `2a21c0108b1d095ecd8b2b9358e94055f053c003`:

- [CommandShell.cpp](https://github.com/Smoothieware/SmoothieV2/blob/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src/CommandShell.cpp): `grblDG_cmd`, `$J -r`, `get status`, non-GRBL M20 and shell acknowledgment.
- [Robot.cpp](https://github.com/Smoothieware/SmoothieV2/blob/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src/robot/Robot.cpp), [Endstops.cpp](https://github.com/Smoothieware/SmoothieV2/blob/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src/modules/tools/endstops/Endstops.cpp): status/coordinate modes, G28/G28.2, G28.6 and M119.
- [Player.cpp](https://github.com/Smoothieware/SmoothieV2/blob/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src/modules/utils/player/Player.cpp): `handle_m23`, M24/M25/M27 and deferred `abort_command`.
- [Dispatcher.cpp](https://github.com/Smoothieware/SmoothieV2/blob/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src/Dispatcher.cpp), [Consoles.cpp](https://github.com/Smoothieware/SmoothieV2/blob/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src/Consoles.cpp): no inferred dedicated M112 handler; `process_command_buffer` control-X abort and exact `ALARM: Abort during cycle` report.
- [web_socket.cpp](https://github.com/Smoothieware/SmoothieV2/blob/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/Hal/network/src/web_socket.cpp): command WebSocket forwards input through the console parser.
- [TemperatureControl.cpp](https://github.com/Smoothieware/SmoothieV2/blob/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src/modules/tools/temperaturecontrol/TemperatureControl.cpp), [Switch.cpp](https://github.com/Smoothieware/SmoothieV2/blob/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src/modules/tools/switch/Switch.cpp): configured heater, HWPWM percentage and SIGMADELTA PWM semantics. Dedicated V1 RPM spindle support is not inferred for V2.

[Official network documentation](https://smoothieware.org/network), sections “V2 HTTP and WebSocket server”, “V1 Web Server” and “V1 HTTP API”: V2 complete FIN messages, `/command`, command buffer 132 bytes; `/upload` uses a separate 1024-byte buffer and is excluded. V1 warns about HTTP refresh during file execution and HTTP/telnet concurrency. [Official command reference](https://smoothieware.org/supported-g-codes.html) supplements the pinned generation-specific source; module source controls ambiguous behavior.

## Selected transport/profile table

| Selection | Encoded source behavior | Limitation |
| --- | --- | --- |
| V1 serial | Bounded LF commands, command-specific serial replies | Host supplies exact firmware/module configuration |
| V2 serial | Bounded LF commands; control-X software halt | Host supplies exact firmware/module configuration |
| V2 HTTP origin | Opens corresponding `ws:`/`wss:` origin at `/command` | Platform owns WebSocket framing; no speculative POST |
| V2 explicit WebSocket | Exact credential-free `/command` URL | One complete text frame per command, conservative 128-byte limit including LF |
| V1 HTTP or WebSocket | Explicit unsupported transport | Documented web resources do not establish a qualified command dialect |
| Unknown generation | Configuration description available; wire operations rejected | No identification from generic `ok` |
| Marlin/GRBL firmware, FTP/telnet/upload | Not implemented in this assignment | Smoothieware GRBL-mode switch is not a GRBL firmware adapter |

Endpoint admission deliberately supports ASCII DNS names and canonical dotted IPv4 only, with optional decimal port 1–65535; IPv6, legacy numeric hosts and credential/query/fragment URLs are rejected in both languages.

Capabilities gate every operation in addition to profile selection, state and authorization. `query{query_kind:"profile"}` and `query{query_kind:"capabilities"}` describe configured models without I/O. `protocol.grbl_mode` must be explicit for home and false for V2 M20 listing.

## Operation and acknowledgment table

| Intent / query | Encoded command | Selected reply / meaning |
| --- | --- | --- |
| `query modal_state` | `$G` | `[GC:…G20/G21…]` plus `ok`; observation only |
| `query status` | `$G`, then `get status` | V1 `<state|…>` terminal without universal `ok`; V2 naked payload plus `ok` |
| `query position` | `$G`, then `M114` | Parsed supported work fields plus `ok` |
| `query temperature` | `M105` | Configured identifier labels with current/target Celsius; no fixed T/B assumption |
| `query endstops` | `M119` | Configured axis pin read values; not independent electrical polarity qualification |
| `query homing` | `G28.6` | Explicit per-axis flags; zero position and home receipt do not establish homed state |
| `query job_progress` | `M27` | File byte current/total or explicit not-playing; never time remaining |
| `refresh_status` | Bounded sequence of enabled queries and modal dependencies | Per-query results, unsupported/skipped/partial counts; no fabricated complete refresh |
| `home` | `G28 AXIS0…` non-GRBL; `G28.2 AXIS0…` GRBL mode | Acknowledged handler; later homing observation required; `$H` excluded because it clears halt |
| `jog` | `$J -r AXISdelta Ffeed` | Bounded noncontinuous physical delta; no G91/G90 restoration guess |
| `set_output` | Fixed host-selected module encodings below | Setter acknowledgment never synthesizes measured output |
| `job_list` | `M20` | Begin/End file list plus `ok`; bare names, no claimed sizes or recursion |
| `job_select` | `M23 relative/path` | Exact `File selected` plus `ok`; no automatic start |
| `job_start`, `job_resume` | `M24` | Selected-file start or M25 feeder resume; running requires observation |
| `job_pause` | `M25` | Paused feeder; queued movement may continue |
| `job_cancel` | `abort` | V1 final aborted/not-playing report; V2 dispatcher `ok` precedes deferred abort completion |
| `stop` V1 | `M112` | Exact emergency-stop-request reply; reset/unlock never sent automatically |
| `stop` V2 | Control-X byte 24 | Exact `ALARM: Abort during cycle`; already halted may give no reply and expire uncertain |
| `console_command` | One privileged bounded printable line | Same policy/arbiter; no raw bypass, uploads, comments/delimiters or inferred physical success |
| `connect`, `disconnect` | Transport effects | Explicit session lifecycle, no machine-operation implication |

Output whitelist: V1 dedicated spindle `M3 S<rpm>`/`M5`; V1/V2 configured Switch HWPWM spindle `M3 S<normalized×100>`/`M5`; configured Switch SIGMADELTA fan `M106 S<pwm 0..255>`/`M107`; configured heater `M104` or `M140` with `S<celsius>`. Host ranges are mandatory and commands cannot overlap without an evidenced selector. No guessed tool selector or V2 RPM spindle fallback. Output identities have no evidenced M105 label binding, so model readback is false and output measurements stay unknown; temperature labels are separate observations.

## Encoded lifecycle, bounds and errors

One response-bearing command owns the untagged protocol. Queue cancellation completes unsent work as `not_sent`; active cancellation immediately reports uncertainty while retaining the reply matcher and preventing compound tail submission. Write callbacks distinguish zero, partial and full acceptance. Missing receipt after handoff is uncertain. Timeout, disconnect, shutdown, overflow or framing ambiguity retires ownership and never retries a possibly delivered mutation. Reconnect creates a fresh session and terminates previous queue work. V2 control-X uses priority through this arbiter and marks displaced submitted work uncertain. V1 M112 remains ordered behind its current owner.

Successful halt and either successful or rejected privileged console completion retire the transport and remaining queued work, preventing old reply tails or changed console input mode from acknowledging later commands. Acknowledgments describe handler acceptance, not movement completion, heater readback, physical stop or safety-rated behavior.

LF/CRLF framing retains bytes across arbitrary chunks, including split UTF-8. Bare CR, other forbidden control bytes, malformed UTF-8 or overlong lines retire the session rather than truncate an acknowledgment. Each drain consumes at most 32 lines and the configured byte-work budget. Retained fragments block another write and have a read deadline. Finite decimal parsing bounds token/exponent/range; both serializers quantize magnitude with `floor(abs(value)×1000000+0.5)`, restore the sign, trim fractional zeros and normalize negative zero, giving an explicit six-decimal half-away-from-zero rule over their bounded binary input values. Serializers emit bounded fixed decimal grammar and reject values that round to zero where movement/rate would be lost.

Default resource ceilings: 8 commands/request; response bytes `min(65536,max_receive_bytes)`; listing entries `min(256,max_queue_depth×4)`; 128 telemetry fields; effects `max_queue_depth+8`; line bytes `min(4096,max_receive_bytes)`; 6 axes, 32 outputs, 16 errors. Optional explicit ceilings are validated, with absolute caps respectively 8, 1048576, 4096, 128, 256, 16384, 6, 32, 64. Ordinary queue cap is 128 with one reserved priority-stop slot, receive cap 1048576 bytes, write cap 65536 bytes, with selected wire commands capped at 128 bytes. Terminal-key retention is bounded. These are engineering limits, not measured ESP32 memory capacity.

Polling is tick-driven, one coalesced enabled read slot at a time, with optional idle/running cadence and zero disabling it. No missed-interval backlog. Each telemetry field owns its parsed observation timestamp, unit and validity. Disconnect/age makes known values stale; ticks and acknowledgments do not refresh measurements. XYZ modal length conversion requires a fresh `$G`; active file/motion samples retain uncertain controller-length units because reads are not atomic. MPos ABC use explicitly configured actuator units. External clients can still change state between observations; this service cannot claim exclusive board ownership.

Board paths are separate from content-package paths. Selection accepts a bounded ASCII grammar, optional `/sd/`, at most 16 segments, no traversal/empty segments/options/comment injection; unsupported names return unrepresentable errors rather than being rewritten. V1 uppercase G/M inside filenames is rejected because its dispatcher can split commands. Listings preserve reported spaces/UTF-8 and expose selectable status. V1 itself lowercases M20 names, so original filesystem case cannot be reconstructed. Sentinel-like filenames remain a protocol ambiguity. Listing overflow/malformed entries return incomplete coverage, not a fake full listing.

Job state tracks selection, starting, running, pause requested, M25 pause, resume requested, suspension and cancelling separately. M27 byte progress alone cannot distinguish pause; only matched local M25 establishes that association. M600 suspension is not resumed using M24. V2 abort acknowledgment leaves cancelling until observation; byte offset reaching total does not establish completion. Only evidenced terminal file messages establish complete. Unsolicited file selection invalidates local identity assumptions.

Errors use canonical `ScError`, with bounded stable descriptions and no console text, board contents, endpoint credentials or grant tokens. Failure codes include invalid profile/request/key/unit/axis, missing capability/permission/expired authorization, unsupported generation/transport/operation, busy/queue/resource exhaustion, malformed/overlong/overflow response, rejection, cancellation, deadline, restart and transport loss. Session diagnostics include profile, session/caller/wire identities, operation/parser stage, queue count and response ceiling. Retired callbacks emit at most one redacted diagnostic per turn and do not advance clocks, parser work or another command. No failure implies machine safety.

## Source completion audit and integration dependencies

Manual source inspection reconciled the named owned-file inventory, public factories/manifests, canonical TypeScript/native request and event variants, effect payloads, operation tables and all supported handler branches. Readback is the authorized source acceptance method; it establishes source coverage, not operational behavior or compiler compatibility.

| Requirement | Source inspected | Source result |
| --- | --- | --- |
| Fixed canonical factories and portable boundaries | `src/index.ts`, `src/service.ts`, native public header/service, both manifests | Present; no platform drivers or second send/queue API |
| Every typed request and event | Both service dispatchers/admission/serialization branches; canonical machine contracts | Substantive handlers or precise profile/capability/state rejection |
| Protocol evidence and supported/unsupported mappings | Both profile registries, generation profiles, operation tables and evidence/operation tables in this handoff | Explicit generation/transport selection; no invented HTTP endpoint |
| Bounded protocol and board identity | Both line/numeric/path/listing/response/serializer implementations | Copied fragmented input, strict text/numbers, exact supported names, bounded incomplete results |
| Queue, authorization, cancellation and uncertainty | Both policies/arbiters/delivery helpers and service pump/drain/retirement paths | One response owner, reauthorization before mutation, reserved stop slot, no replay |
| Telemetry, model diversity and board jobs | Both capability/telemetry/polling/units/jobs implementations | Dimensioned configured collections, field freshness, pending vs observed states |
| Key/session and callback isolation | Both connect admission and dispatch guards | Parent reserved during collision recovery; all retired callback kinds drop before state advancement |
| Privileged console and alarms | Both drain paths, telemetry observers and response assemblers | Success and rejection retire console channel; exact V2 alarm line observed |
| Resource/lifecycle reconciliation | Both configuration validators and dispose paths | Required JavaScript limits checked; native wide clocks checked before narrowing; retained working buffers released |
| Documentation and exclusions | Both READMEs, this handoff and Task 05 checklist | Source-only limits and deferred validation recorded; no research/product interface edits |

The four corrections rejected during the first attempt are now applied in both implementations: connect-parent correlation reservation with failure cleanup; side-effect-free retired callback handling; console rejection channel retirement; and `Entering Alarm/Halt state` telemetry. Further source review corrected the native console switch scope, a duplicated job-state condition, stop queue admission with ordinary capacity one, explicit decimal-rounding parity, numeric/job/status/modal grammar differences, unknown-output readback and profile capability masking. Common endpoint admission supports ASCII DNS/canonical dotted IPv4 and decimal ports 1–65535; IPv6 and legacy numeric hosts are explicitly unsupported. Disposal releases retained observations/working buffers; immutable configuration remains owned until service destruction.

No missing peer module or canonical field prevents this machine-library source completion. **Platform integration dependency identified by reading:** `firmware/main/composition.cpp` supplied `max_effects=64` with canonical default `max_queue_depth=64`, while machine admission requires `max_effects >= max_queue_depth+8`. Task 02 was notified to raise effect capacity to at least 72 or explicitly lower queue depth; only that owner may edit the firmware composition file. This dependency does not authorize weakening terminal-effect reservation. Browser composition imports the canonical factory and supplies explicit selected profiles/transport limits; its serial/WebSocket adapters retain distinct channel/write callback identities. Neither platform composition has been compiled or run by this task.

## Evidence limitations and deferred validation

- Exact deployed board firmware/configuration, GRBL-mode setting, axis dimensions, enabled modules, active heater selection, output bindings, switch scaling and transport behavior remain host responsibilities and unverified.
- V1 `abort` can emit only `Suspend cleared` when idle-suspended; it can also precede a later final abort reply. That line is deliberately not accepted as final, so this case expires uncertain rather than falsely releasing response ownership. Broader abort semantics need separate primary evidence.
- Native exception-disabled allocation failure cannot be reliably translated from standard containers; allocator policy and real resource fit need platform qualification. Native factory/dispatch translate allocation failures where exceptions exist. No RTTI-dependent public API is required.
- Manual source reconciliation covered factories, imports, canonical events/effects, profile/operation metadata, parsing/serialization, queue/delivery/cancellation and telemetry/job boundaries. This is not compiler, runtime, ABI, behavioral-parity, transport, timing, electrical or safety evidence.
- Later explicitly authorized validation should check compiler/type compatibility, all stale callback kinds, correlation collisions, cancellation before/after receipt, late reply tails, malformed/chunked input, overflow, queue/effect ceilings, reconnect, modal changes during board jobs, sentinel filenames, controller error terminators and platform callback ownership. No test sources were authored in this grant.
- Firmware/browser composition is independently owned and remains uncompiled/unrun here. No Git mutation, installation, server, simulator, browser, hardware access or deployment occurred.

## Changelog paragraph for Task 01 consolidation

Added portable TypeScript and C++17 machine-service source with evidenced Smoothieware V1/V2 profiles, capability-driven axes/outputs, host-authorized typed requests, bounded decoding/serialization, serialized arbitration with reserved stop admission, telemetry freshness, board-resident jobs and cancellation/delivery uncertainty. V2 HTTP origins select the documented command WebSocket; uncertain mutations never replay. Fixed connect-key collision reservation, retired callback side effects, console rejection channel retirement, exact V2 alarm observation and cross-language limit/decimal grammar handling. Source checklist completed by manual readback; platform integration and all execution-based validation remain unverified. Source written, not compiled, not tested, not run.


## Executable validation follow-up (2026-10-13, complete for machine host software)

The subsequent user goal authorized tests, compilation and controlled execution in every implementation language. This supersedes the original source-only execution exclusion for this follow-up. Machine ownership remains `packages/machine/`, `native/machine/`, their tests/manifests and this handoff. Platform drivers, firmware integration and research remain independently owned. The original source-grant statements above are historical, not the current validation status.

### Verified results and exact scope

| Check | Executed result | Verified remote receipt |
| --- | --- | --- |
| Strict production/test TypeScript, including trace driver | TypeScript 7.0.2; strict optional properties and unchecked indexed access; exit 0 | `52cf9526b4c7420388844f42c5165ca8` |
| TypeScript protocol, operation and lifecycle tests | Bun 1.4.2; 77 tests, 316 assertions, zero failures | `52cf9526b4c7420388844f42c5165ca8` |
| Every native production translation unit | GCC 15.2.0, C++17, `-Wall -Wextra -Werror -fno-exceptions -fno-rtti`; exit 0 | `52cf9526b4c7420388844f42c5165ca8` |
| Native service/protocol execution | 191 assertions; AddressSanitizer and UndefinedBehaviorSanitizer, RTTI disabled; exit 0 | `52cf9526b4c7420388844f42c5165ca8` |
| Compiled native / TypeScript behavior comparison | Fifteen ordered turns match keys, writes, completions/delivery, connection/machine/job states and retirement | `52cf9526b4c7420388844f42c5165ca8` |
| Actual native CMake component manifests | CMake 4.4.4; Release library/test compilation and CTest 1/1 pass with both sanitizers | `6057e7ce9570414c93e9854b700516a2` |

Both final receipts report exit 0 and verified remote cleanup. All compiler/checker descendants and final suites ran on ni-vm through the installed `ni-build arm` bounded whole-job bash route. The route label is not a claim of ARM or Xtensa compilation: the portable host compiler was explicitly GCC 15.2.0. No local compiler was used. CMake was extracted into the temporary remote job from the official PyPI manylinux x86_64 wheel with pinned SHA-256 `f773a0544c66370408f451acd487c2c643b0dfebb48c5d64f3638bc1bb820238`; no system pip/install change was required.

The final sanitized native executable SHA-256 is `0dbc5a88accdd7e8ad1a744cb4c39568fa591fa46aee27189fb8d09f3850f7a4` (43,142,456 bytes). The CMake executable SHA-256 is `e52e05f18b096474c477a923809b86ccf715b52ad0b4e0f64b884e419f210b22` (29,287,712 bytes). Readback compared all 64 current production, canonical contract and test files captured in the final receipt: every hash matches. The CMake pass precedes the last five statement-separation fixes; those changes preserve tokens/behavior and the final warning-enabled compile and sanitizer execution check the current source. This is bounded behavioral coverage, not proof of universal cross-language equivalence.

### Files, regression and coverage

New TypeScript files are `packages/machine/src/test/harness.ts`, `010-protocol-unit.test.ts`, `020-lifecycle-unit.test.ts`, `030-operations-unit.test.ts`, `040-errors-unit.test.ts`, `050-fragmentation-unit.test.ts` and `compare_trace.ts`. Native verification files are `native/machine/tests/machine_tests.cpp`, `tests/CMakeLists.txt`, `tests/run.sh` and `tests/tools/{run_remote.py,probe.py,install_cmake.py}`. `native/machine/CMakeLists.txt` adds the opt-in `SC_MACHINE_BUILD_TESTS` executable; `packages/machine/package.json` supplies local test/remote verification scripts. Both README files document the reproducible remote commands. The provisional Rust/Cargo dispatcher bridge was removed once the native bash route was verified; there is no Rust machine implementation.

The tests use real factories/dispatchers and private protocol helpers, with explicitly injected protocol bytes and host grant decisions. Coverage includes malformed/fragmented UTF-8 and CRLF, all two-part splits of a Unicode listing, bounded numbers/serialization/listings/receive work, V1/V2 response ownership, authorization/revocation, caller/channel correlation, every retired callback kind, queued/active cancellation, disconnect/reconnect without replay, partial/zero/full write receipts, deadlines, console retirement, alarms, queue/stop admission, coalesced polling, per-field freshness, modal linear/rotary units, mapped outputs and board file workflows. Native assertions remain enabled in Release builds. No production fake telemetry or physical transport is used.

A new TypeScript regression first failed because canceling a pending disconnect never completed its caller. Both `packages/machine/src/service.ts` and `native/machine/src/machine_service.cpp` now emit exactly one canceled/not_sent parent completion while the physical close continues; the later close callback cannot complete that parent again. The reproducing TypeScript test, native counterpart and cross-language trace pass. Compiler-reported ambiguous statement indentation was separated in native `machine_config.cpp`, `capabilities.cpp`, `machine_service.cpp`, `units.cpp` and protocol `line_decoder.cpp`, `response_assembler.cpp`, `gcode_serializer.cpp`, `numeric_fields.cpp`; current GCC warnings-as-errors pass without suppressions.

### Attempt accounting and remaining qualification

Earlier execution/accounting failures are not hidden by final passes. Initial native receipt `820e404b062d46ae9a88662345687968` passed 103 assertions. Expanded receipt `793e816c69944d0f9f4d46a530c97a9e` passed strict TypeScript and sanitized native suites before the final regression additions. Attempts `b0013a9cdf2d4b5dbb14fa7024ecb6d1` and `6515680386294399a1f8971173880b29` executed checks but failed dispatcher artifact accounting on generated tooling/cache symlinks; neither has a valid terminal success receipt. Recovery of the first was rejected once; their vanished workers were checked once and their exact remote jobs/source evidence are preserved for dispatcher recovery. The current wrapper removes its entire temporary tooling tree before artifact accounting. No service-owned job/cache was deleted by this lane.

CMake attempt `5f60c8aa27204354a8316de4d4f344f2` failed because remote Python has no pip; checksum-pinned wheel extraction resolved that tooling dependency. Warning-enabled attempt `bc320e3a64234efc8e36d08198936301` correctly failed on five remaining native indentation diagnostics; the final receipt above passes after their correction. These failed attempts have verified remote cleanup. One launcher preflight failed before allocating a remote job because its artifact directory was absent; the driver now creates it explicitly.

A repository-wide bare `bun test` attempt yielded 280 pass, 5 fail and four load errors: core parity requires `SC_NATIVE_TEST` via its qualification runner, and browser tests lacked workspace/module dependencies (`dexie`, `fake-indexeddb`, `happy-dom`, `@smoothie-control/core`). Those conditions were forwarded to the owners and are outside machine-only snapshots. Later peer qualification is documented in their own handoffs. No whole-product green result is inferred here.

Firmware composition now supplies queue depth 16 and effect capacity 64, satisfying the factory reservation requirement and superseding the historical mismatch above. Browser composition imports the canonical factory and passes host authorization, selected profile and transport limits. Their source wiring was read; actual ESP-IDF linking/emulation, browser transport execution, platform grant/adapter integration and physical serial/Ethernet remain platform-owned qualification. Firmware may refresh its snapshot to pick up the now host-confirmed native warning fixes. This lane does not claim Xtensa execution, device memory fit, exception-disabled allocation-failure recovery, deployed board module/configuration correctness, timing, electrical safety or physical interlocks. Pure machine service execution needs no CPU/device emulator; target emulation belongs to firmware. No hardware, deployment, Git mutation or research-tree change occurred.

### Changelog paragraph for Task 01 consolidation

Added and executed machine-service regressions for both implementation languages: 77 TypeScript tests/316 assertions, 191 sanitized C++17 assertions, a fifteen-turn compiled cross-language comparison, strict TypeScript checking, warning/error and exception/RTTI-disabled native compilation, and the actual CMake/CTest target. Fixed cancellation of a pending disconnect caller in TypeScript and C++ without retracting transport closure or completing twice; separated firmware-reported native warning statements without weakening compiler diagnostics. Remote receipt cleanup is verified for the final runs. Physical transports, complete platform integration and hardware qualification remain explicitly unverified by this lane.

## Wave 6 additions (2026-10-15): live controls and richer telemetry

TypeScript and portable C++ now implement this section. Remote verification results are recorded in the parity qualification section below; this does not qualify physical transports or firmware integration. Everything below is Smoothieware-only because `resolve_profile` rejects every other family. Marlin (`M220`/`M221`/`M290`) and GRBL real-time override bytes (`0x90`-`0x9D`) are deliberately not mapped: there is no adapter to hold them (DEFERRED, see `contracts/spec/components-gaps-disposition.md`).

### New intents

| Intent | Capability (host-configured) | Encoded command | Guards |
| --- | --- | --- | --- |
| `set_override {target: feed, percent}` | `override` and `override.feed` | `M220 S<n>` (Robot.cpp:904) | Any connected state, also while a file runs. Percent rounded half up; default bounds 10..200, `profile.override_limits.<target>` may widen to 1..1000 (the controller clamps at 10..1000). |
| `set_override {target: flow, percent}` | `override` and `override.flow` | `M221 S<n>` (Extruder.cpp:314) | As above. |
| `set_override {target: speed, percent}` | `override` and `override.speed` | `M221 S<n>` (Laser.cpp:198, laser power scale only) | As above. Extruder and Laser both consume `M221`, so a profile claiming `override.speed` and `override.flow` together is rejected (`invalid_profile`). No spindle RPM override is evidenced. |
| `set_babystep {axis, delta}` | `babystep` | `G43.2 <X|Y|Z><delta>` (Robot.cpp:575-592, incremental tool offset plus a move) | Configured X/Y/Z axis in mm, finite nonzero `abs(delta) <= 1` mm, current observed `Idle` and no active file. `babystep.during_job: true` additionally allows a remembered running/paused file only with fresh controller `Run`/`Hold` status (including substates), or fresh `Idle` with a service-paused file. Unknown, expired, Alarm and Door status never authorize this bypass. The value is read in the controller's current length mode, so the host asserts G21 by enabling the capability. |
| `set_z_offset {value}` | `z_offset` (needs a Z axis) | `M206 Z<mm>` (Endstops.cpp:1149, home offset) | Finite, `abs(value) <= 50` mm, Idle and no active file. Takes effect at the next homing; not persistent without `M500`, which this service never sends. |
| `set_tool {tool}` | `tool` | `T<n>` | Integer 0..255, Idle and no active file. |
| `set_work_offset {index, zero_axes?}` | `work_offset` | `G54`..`G59` (index 1..6) or `G10 L20 P<index> X0 Y0 ...` when `zero_axes` lists one to three unique configured X/Y/Z axes (Robot.cpp:529,613) | Idle and no active file; motion and work-coordinate readings are invalidated like a jog. |

All five are `mutating`, go through the same host authorization port, arbiter and `validate_request` bounds as the existing intents, and need their capability to be `true` in `profile.capabilities`. Plugins reach them through `machine.request`: `set_override`, `set_z_offset`, `set_tool` and `set_work_offset` need the `machine.output` grant, `set_babystep` needs `machine.movement`. Core actions `set_override`, `set_babystep`, `set_z_offset`, `set_tool` and `set_work_offset` build exactly these intents (`packages/core/src/content/actions.ts`).

### New read-only query `job_time`

Capability `query.job_time`, command `progress` (Player.cpp:362). Parsed line: `file: <name>, <n> % complete, elapsed time: hh:mm:ss[, est time: hh:mm:ss]`. Fills `job.elapsed_s`, `job.remaining_s` (the estimate is remaining time; absent before 10 s of play) and `job.percent`. `Not currently playing` or `File size is unknown` clears them. It is part of `refresh_status` and polling only when the host enables the capability; `refresh_result.unsupported/skipped` include all seven refresh query kinds, including `job_time`; command-budget omissions remain explicit.

### Snapshot additions

Every new field is optional and absent until observed; a stale observation becomes `validity: "stale"` (measurements) or `"unknown"`/`null` (enum labels). Core exposes the whole snapshot as the `machine.*` lookup root.

| Path | Type | Source |
| --- | --- | --- |
| `machine.targets.<id>` | Measurement, celsius | M105 target of the same label as `temperatures.<id>` |
| `machine.overrides.feed` | Measurement, percent | Status line `\|F:<current>,<requested>,<override>` last number (Kernel.cpp:240) |
| `machine.overrides.speed`, `.flow` | Measurement, percent | Host observation only (not on the wire) |
| `machine.spindle.speed` | Measurement, rpm | Status `\|S:` when no laser module is reported |
| `machine.laser.power` | Measurement, percent | Status `\|L:` (Laser.cpp:316 returns 0..100) |
| `machine.tool`, `machine.work_offset` | Measurement, unit `tool` / `wcs` (1..6) | Host observation only |
| `machine.job.total`, `.percent` | Measurement byte / percent | M27 total; percent derives from `progress/total` while both are fresh, otherwise from `job_time` |
| `machine.job.elapsed_s`, `.remaining_s`, `.layer`, `.layer_count` | Measurement | `job_time` (seconds) or host observation |
| `machine.probe` | `triggered` `open` `unknown` | Host observation |
| `machine.door` | `open` `closed` `unknown` | Host observation |
| `machine.sd_present` | `true` `false` `null` | Host observation |
| `machine.power` | `{state: on/off/unknown, voltage?, current?}` | Host observation (volt, ampere) |
| `machine.network` | `{connected: bool/null, ssid?, ip?, rssi?}` | Host observation (rssi dBm) |
| `machine.coolant`, `machine.light` | `on` `off` `unknown` | Host observation |
| `machine.fans` | `[{id, percent, rpm?}]` | Host observation, at most 8 |

### Host observation event

Smoothie's wire protocol carries none of the door, SD, power, probe, wifi, coolant, light, fan, tool, layer or flow/speed override facts, so the platform that owns them reports them with `{kind: 'host_observation', now_ms, observation}`. Validation is closed and bounded: unknown keys, wrong enum values, `tool` outside 0..255, `work_offset` outside 1..6, ssid outside 1..32 printable ASCII, `ip` outside 2..45 hex/colon/dot characters, rssi outside -127..0, overrides outside 1..1000, laser power outside 0..100, seconds above 8 640 000, layers above 1 000 000, more than 8 or duplicate or badly named fans are refused with one `diagnostic` effect and no state change. Grouped values (`power`, `network`, `fans`) replace their whole group; scalar keys replace only themselves. The event is accepted in any connection state. Host facts age out after `telemetry_policy.stale_after_ms` like every other observation but are not expired by a transport loss, because the transport never produced them. A wire reading of the same key (for example the status-line feed override) takes the key over until the host writes it again.


## Native parity inventory and qualification (2026-10-15)

Scope: portable machine services and their machine-snapshot/intent consumers. TypeScript is a comparison baseline, with demonstrated defects corrected in both implementations. No physical connection, actuation, firmware build/flash, deployment or Git mutation is part of this qualification.

### Complete intent and policy inventory

| Intent set | Native behavior and policy |
| --- | --- |
| `connect`, `disconnect` | Explicit host authorization, fresh session/channel identity, bounded open/close deadlines; cancelling the caller never retracts an already issued close. No implicit reconnect. |
| `refresh_status` | Compound enabled status/position/temperature/endstop/homing/file-progress/file-time reads; positional reads first observe `$G`. Bounded command budget reports unsupported/skipped fields and partial outcomes. |
| `query` | Typed `modal_state`, `status`, `position`, `temperature`, `endstops`, `homing`, `job_progress`, `job_time`, `machine_config`; only configured and evidenced operations. Configuration is advisory, never new authority. |
| `home`, `jog` | Explicit configured axes, units, uniqueness/bounds and fresh Idle/no active file; jog enforces finite nonzero delta, positive feed and configured position/feed limits. Explicit GRBL-mode homing dialect. |
| `set_output` | Configured module/generation setter, output identity/unit/range and capability. Acknowledgment does not update measured output. |
| `job_list`, `job_select`, `job_start`, `job_pause`, `job_resume`, `job_cancel` | Bounded listing/path grammar, explicit selection/start/pause/resume workflow; M25 feeder pause is distinct from physical stop and M600 suspension. Abort never implies heaters off or completion. |
| `stop`, `console_command` | Reserved stop queue capacity; generation-specific evidenced software halt. Privileged bounded single console command rejects capture/restart/delimiters; terminal halt/console retires the channel. |
| `set_override`, `set_babystep`, `set_z_offset`, `set_tool`, `set_work_offset` | Encodings and exact numeric/axis/capability guards in the Wave 6 table above. Empty `zero_axes` is distinguished from absent in native typed content and rejected rather than silently selecting a coordinate system. |

All 20 intent variants use bounded host identity/grant checks. Mutations are authorized and serialized again immediately before send, after telemetry expiry, so queue residence cannot preserve old permission or old Idle state. Expired/rejected authority produces no command. Capabilities are the intersection of configured host permission and explicit protocol support, never inferred from configuration text. Profile validation covers generation/family, exact credential-free transport endpoints, explicit serial speed, unique bounded axes/outputs, module/unit compatibility, finite ordered axis/override limits, and resource/clock ceilings.

### Complete snapshot and observation inventory

Native snapshots carry session/connection/machine state, timestamp, capabilities, advisory interface profile, work/legacy/machine axes, outputs, temperatures/targets, homed/endstop flags, alarms, bounded SD listing entries/completeness and job state/path/progress/total/percent/elapsed/remaining/layer/layer-count. Optional richer fields carry feed/speed/flow overrides, spindle RPM, laser percentage, selected tool/work offset, probe, door, SD presence, power state/voltage/current, network connection/SSID/IP/signal, coolant, light and fans with percentage/optional RPM. Native core projection and typed-envelope budgets include these fields; missing observations remain absent and stale labels become unknown/null rather than retaining known truth.

Host observations validate the complete object before applying any field. Closed keys, finite numeric/integer ranges, enum/string grammar and unique bounded fan identities match the TypeScript contract. Power/network/fan updates replace their groups; other keys merge individually. Disconnect expires controller facts but retains independently sourced host facts until their own age limit. Controller readings take ownership of matching keys; host timestamps do not refresh controller status. Running/modal races keep uncertain coordinates in `controller_length` with unknown validity. M27 totals must fit the shared safe-integer range; elapsed/estimated remaining time comes only from the evidenced Player progress response or explicit host observation.

### Lifecycle, delivery and failure inventory

Connection transitions cover disconnected → connecting → connected → closing/disconnected, error/channel retirement and explicit reconnect. File transitions retain unknown/idle/selected/starting/running/pause-requested/paused/resume-requested/suspended/cancelling/complete distinctions. A transport write receipt is not controller acknowledgment or physical execution. Submitted cancellation completes the caller with uncertain outcome but retains reply ownership until the response is drained; late replies cannot complete twice or satisfy a new command. Retired channel callbacks do not advance service time or modify current telemetry. Partial writes, timeouts and disconnect after submission retire the session; uncertain mutations never replay.

Failure families remain explicit: malformed request/response and invalid time/key; invalid profile/generation/transport; missing capability/unsupported operation; permission denied/authorization expired; invalid axis/unit and out-of-range; busy/not connected; queue full/resource exhausted/deadline expired; canceled, transport error and outcome unknown. Controller-rejection and channel-retirement errors retain their protocol-specific codes. Host authorization errors preserve their code with bounded service wording. Compound results retain accepted-command counts, completed fields, partial status and truthful delivery stage.

### Verification plan and recorded outcome

The literal shared fixture `contracts/fixtures/machine-parity-v0.1.json` is replayed against both implementations by `packages/machine/src/test/shared_parity_trace.ts` and `native/machine/tests/parity_trace.cpp`. Comparison includes ordered commands/effects, full snapshots, completion values, delivery states, acknowledgment meaning and structured failures (code, retryability, source position and nested details); human error wording is intentionally excluded. The fixture covers 41 scenarios and 458 turns, all 20 intents and nine typed queries. Independent fixture assertions prevent two matching defects from counting as success. Existing protocol, lifecycle, error and fragmentation regressions remain part of verification.

Whole-job ni-vm qualification passed on 2026-10-15. Receipt `6009f3f37b424ccfae88fc679a4b3095` ran TypeScript 7.0.2 strict checking, 103 Bun tests (434 assertions), strict C++17 `-Wall -Wextra -Werror -fno-exceptions -fno-rtti` compilation of the machine service and five production core consumer units, and AddressSanitizer/UndefinedBehaviorSanitizer execution. Native execution passed the existing 191 counted checks plus dedicated intent/telemetry regressions; the existing 15-turn comparison and all 41 shared scenarios / 458 turns matched. Receipt `bbee64dcf6d04f97bd1ae6fc848f7869` independently built through CMake and passed both CTest targets, including the shared fixture. GCC 15.2.0 and Bun 1.4.2 were used remotely; these are portable host checks, not an ESP32 firmware build.

All snapshotted input hashes matched current source after both jobs completed. Returned ELF artifacts matched dispatcher checksums; both remote jobs reported verified cleanup. The shared-runner SHA-256 was `3f8266617355b28f27d4f494cbe30c33c1de05c67050bb91e5c17db9b93f23c6`. Earlier attempts exposed and corrected readonly configuration-response narrowing, an incomplete independent snapshot projection, native failed-read source retention and bounded-fallback error parity. Fixture expectations explicitly cover the latter error paths. No failure was waived.

Limitations: no physical execution/stop proof, physical transports, embedded-platform integration or deployment is claimed. Non-Smoothieware families, unknown-generation mutations, unsupported module encodings and upload remain explicit exclusions. Babystep's enabled capability is the existing host assertion of controller G21 mode; the service does not silently change units. Acknowledged offset/tool/override commands do not fabricate observations or persistence.
