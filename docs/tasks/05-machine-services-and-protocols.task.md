# Task 05 — Portable machine services and Smoothieware protocols

Status: source checklist completed by manual source readback, 2026-10-13. Both TypeScript and C++17 implementations contain the evidenced in-scope handlers and lifecycle corrections. Source written, not compiled, not tested, not run; no device connection or machine operation. See [the source handoff](../implementation/05-machine-services.md) for exact files, protocol evidence, limitations and the independently owned firmware effect-capacity dependency.

## Assignment and purpose

Write the complete machine-service source in portable C++17 for ESP32 and TypeScript for browsers: connections, capabilities, telemetry, typed actions, command arbitration and board-resident jobs. Separate protocol/domain policy from drivers, browser permissions, rendering and eventual interface files.

Read [Task 01](01-shared-content-runtime.task.md)'s frozen contract and start immediately; its implementation is not a prerequisite. Task 02 owns firmware adapters, Task 03 browser adapters and Task 04 plugins. Both platform composition roots integrate this library; no sixth agent is needed.

The source implementation now exists in the two owned roots; operational compatibility remains unverified. Independently owned panel research will determine actual screens, menus and navigation; this task supplies their future mechanisms and facts.

The original planning session created documentation only. Assigning this brief activates the newer source-writing grant over older research-first sequencing, without authorizing execution, research, hardware access or edits outside ownership.

## Rules and explicit exclusions

- Write production source and source documentation only. Do not compile, build, install dependencies, run or write tests, run type checking or linting, start servers, invoke simulators, flash hardware, deploy or send any machine command.
- Read back source and reconcile signatures/imports; report source inspection, never proven parity or operational support.
- Do not create actual screen YAML, menu hierarchies, example dashboards, demonstration screen packages or research-derived navigation taxonomies.
- Do not edit other lanes, research or root configuration. Propose canonical fields to Task 01; no private replacement contract.
- Do not create branches/worktrees, mutate Git state, commit, push, fetch, publish, purchase, invoke paid inference, change accounts or send external messages.
- No device permissions, controller connections, LAN scans or inspection of users' live machine sessions. Official documentation/source reading is permitted.
- Preserve concurrent edits; reread before editing and adapt. Never reset, stash or overwrite another agent's work.
- TypeScript uses `snake_case` values/functions and `PascalCase` types; only Bun for later authorized tooling.
- Expected errors use canonical `Result<T>` and `ScError`. Do not use `any`, type suppression, unvalidated JSON, exceptions as ordinary control flow or native public interfaces requiring RTTI/exceptions.
- Bound input/output, queues, parsing and dispatch. Redact secrets, credential-bearing URLs and unrestricted board/console text.
- Software stop is best-effort communication, never a safety-rated circuit, proof motion ceased or interlock bypass.

## Ownership, package surface and file plan

Sole production ownership: `packages/machine/**` and `native/machine/**`. Own the local TypeScript manifest and native component manifest. Own `docs/implementation/05-machine-services.md` and this task's checklist/history during implementation. Provide an Added/Changed/Fixed paragraph in that handoff for Task 01 to consolidate into the root changelog.

Use this file layout. Split a module further only for a clear responsibility, keeping all changes inside these owned roots.

```text
packages/machine/
  package.json
  tsconfig.json
  README.md
  src/
    index.ts
    service.ts
    config.ts
    connection_state.ts
    request_policy.ts
    capabilities.ts
    command_arbiter.ts
    delivery_state.ts
    telemetry_store.ts
    polling_scheduler.ts
    units.ts
    jobs.ts
    board_paths.ts
    diagnostics.ts
    protocol/
      profile_registry.ts
      profile_types.ts
      line_decoder.ts
      response_assembler.ts
      numeric_fields.ts
      gcode_serializer.ts
      smoothieware_v1.ts
      smoothieware_v2.ts
      supported_operations.ts
native/machine/
  CMakeLists.txt
  README.md
  include/smoothie_control/machine.hpp
  src/
    machine_service.cpp
    machine_config.cpp
    connection_state.cpp
    request_policy.cpp
    capabilities.cpp
    command_arbiter.cpp
    delivery_state.cpp
    telemetry_store.cpp
    polling_scheduler.cpp
    units.cpp
    jobs.cpp
    board_paths.cpp
    diagnostics.cpp
    protocol/
      profile_registry.cpp
      line_decoder.cpp
      response_assembler.cpp
      numeric_fields.cpp
      gcode_serializer.cpp
      smoothieware_v1.cpp
      smoothieware_v2.cpp
      supported_operations.cpp
    internal/                         # private headers mirroring responsibility boundaries
docs/implementation/05-machine-services.md
```

Publish source as `@smoothie-control/machine`, entry `src/index.ts`, depending on `@smoothie-control/contracts`. Do not import other implementation lanes. Prefer bounded protocol parsers over a general command framework. No dependency installation or fabricated lockfile.

Native component `sc_machine` exposes `<smoothie_control/machine.hpp>` and depends on `sc_contracts`. Keep ESP-IDF networking/UART/LVGL/NVS/filesystem headers out of its API. Use portable C++17, bounded storage and injected time; Task 02 owns platform code.

Export exactly `create_machine_service(config: MachineConfig): Result<MachineService>` in TypeScript. In namespace `smoothie_control`, export the corresponding native `Result<std::unique_ptr<MachineService>> create_machine_service(const MachineConfig&)`. The service exposes `dispatch(event) -> Result<MachineEffect[]>` and `dispose() -> void`, using an owned bounded native effect vector. Do not add an undocumented direct `send_gcode`, callback-driven transport, global singleton or second queue API.

`MachineConfig`, `MachineProfile`, `MachineIntent`, `MachineRequest`, `MachineSnapshot`, `MachineEvent`, `MachineEffect`, `RequestKey`, `ScError`, `DeliveryState` and transport records belong to Task 01's canonical contract. Internal parsed replies and pending-command records belong here. Export immutable snapshots through `snapshot_changed` effects; do not require platforms to inspect service internals.

## Implementation checklist and order

- [x] Read Task 01 and current owned files; map every machine field/event/effect to canonical definitions. Record compatible contract additions in the handoff and coordinate with its owner before callers diverge.
- [x] Create package/component manifests, fixed public entries and real factory/configuration validation. Define all operation/error/profile tables before command handlers are added.
- [x] Implement bounded line decoding, numeric parsing, board-path handling and exact command serialization in both languages with the same documented acceptance rules.
- [x] Implement version-specific protocol profiles and response assemblers, including unsupported operations and documented limitations for each selected transport.
- [x] Implement connection/session state and delivery tracking; distinguish local acceptance, firmware acknowledgment and observed machine state throughout.
- [x] Implement capability and authorization policy, command arbitration, queue admission, completion, cancellation and disconnect reconciliation.
- [x] Implement telemetry storage/freshness, polling scheduling, axis/output models, jobs and every canonical typed request handler supported by evidence.
- [x] Wire the public factory and complete event/effect dispatch. Read imports/exports and native component declarations against Task 02 and Task 03 integration instructions.
- [x] Read back every changed source file; record source coverage, disabled/unsupported profile operations, unresolved upstream evidence and all deferred validation in the handoff. Update this checklist only for source work actually finished.


All checks above record source authoring and manual readback only. The four temporarily rejected lifecycle/alarm corrections have now been applied in both owned languages, and resource/grammar/diagnostic parity was reconciled. All execution-based validation remains deferred under the grant.

Do not satisfy a step with placeholder success, empty handlers, invented device replies, TODO-only adapters or catch-all `unsupported` for operations whose selected dialect is documented. Unsupported is appropriate for genuinely absent capability, unknown dialect or undocumented semantics; each such case needs a precise reason.

## Frozen event/effect boundary and execution model

Platform roots serialize events. Dispatch performs bounded local work and returns ordered effects without I/O, recursion or driver calls. Follow canonical FIFO order. Retain bytes exceeding the turn budget and continue through the agreed tick/event scheduler.

Canonical `MachineEvent` covers requests, `cancel_request{key}`, transport open/data/response/write/close/error completions, ticks and shutdown. `transport_write_completed{key,accepted_bytes,delivery_state}` reports serial/WebSocket write receipts; it never implies firmware acknowledgment. Task 01 owns the cancellation event; callers must not substitute whole-session disconnect for request cancellation.

Effects are `open_transport`, `write_bytes`, `http_request`, `websocket_send`, `close_transport`, `request_completed`, `snapshot_changed` and `diagnostic`. Completion is request_completed{key,result,delivery_state,acknowledged_meaning?}; retain the original key and distinguish documented acknowledgement meaning from execution. Internal operations use distinct keys and explicit parent mappings; an untagged `ok` cannot complete another request.

Async events retain key, session and monotonic time. Reject malformed keys, drop retired-session results with bounded diagnostics and never reuse outstanding keys. Bounded terminal bookkeeping prevents duplicate callbacks from producing duplicate completion.

`dispose()` is idempotent and retires all keys. Document that platform shutdown first dispatches `shutdown`, drains returned close/cancel effects and then disposes; disposal itself cannot synchronously operate hardware. Dispose releases memory and makes subsequent dispatches return `disposed`, with no command effects.

Effect bytes have immutable ownership through terminal callbacks. Copy retained input into bounded state; never retain native callback spans or TypeScript buffers after ownership transfer.

### Profile and configuration contract

Use `MachineProfile{id,family,firmware_generation,firmware_version?,transport,capabilities,axis_map,units}` with `family:"smoothieware"` and generation `v1`, `v2` or `unknown`. Profile IDs identify protocol/configuration assumptions, not UI screen families. Unknown must remain unknown; a working serial connection or generic `ok` is insufficient proof of a firmware generation.

Validate resource limits, timeouts, polling policy, axis/output IDs, unit dimensions, endpoint shape and duplicate mappings before constructing a usable service. Reject zero or nonsensical limits, unsupported transport/profile combinations, credentials embedded in logged identifiers and nonfinite numbers. Do not silently substitute default UART pins, baud, hostname, profile generation or machine axes.

Keep configured/observed capability provenance distinct. Effective capabilities intersect protocol support, configured features, grants and observed restrictions. Missing temperature is unknown, not proof of no heater. Discovery grants no mutation permission.

The private registry supplies operation mappings, serializers/parsers, completion matchers, limits and evidence per generation/transport. Domain code does not know G-code spellings. Reserve a Marlin/GRBL extension seam without implementing or claiming those adapters.

## Smoothieware evidence and transport policy

Each operation table records official URL plus section/version/source locator, generation and required module/configuration/capability. General command documentation does not prove support in every deployed build.

| Profile surface | What this task may implement | Required limitation |
|---|---|---|
| V1 serial | Documented commands over the selected serial stream, with bounded line parsing and generation-specific completion | Baud, physical interface and board configuration come from the platform/user-selected profile; do not infer electrical wiring |
| V2 serial | Documented V2 commands through the same transport-neutral machinery, using V2 response and configuration rules | Do not import V1 response/configuration assumptions merely because G-code spellings match |
| V1 HTTP | Explicit endpoint capability description and an unsupported command-transport result until a primary source establishes a usable exact dialect | Official network documentation warns about HTTP interaction during file execution and concurrent HTTP/telnet use; do not invent a generic POST command API |
| V2 HTTP/WebSocket | HTTP-origin configuration with documented WebSocket `/command` command channel; bounded HTTP resources only where documented | Do not call static HTTP file serving a command endpoint; WebSocket requires complete messages and has a documented command-buffer constraint |
| Unknown generation | Configuration reporting and explicit unsupported/unknown state; only separately evidenced nonmutating identification if available | No guessed version, mutating probe, speculative endpoint search or automatic fallback to another dialect |

V2 documents a 132-byte command buffer. Account for terminators and document whether capacity includes them; if unclear, choose and explain a conservative smaller payload. Never split one logical G-code line into independent WebSocket messages.

V2 `/upload` has a separate documented 1024-byte buffer. Version 0.1 jobs operate on board-resident files; upload is not a canonical request. Do not use `/upload` for commands or add an upload pipeline.

V1 port 115 is Simple File Transfer Protocol, not SSH SFTP. V2 FTP/shell differ from HTTP/WebSocket. Current contracts lack raw TCP: do not add telnet/FTP/SFTP clients.

HTTP status, transport success and command success are separate. A 2xx response from a page server is not proof a command ran. Network error after request delivery may mean `outcome_unknown`. Browser CORS, mixed-content and permission failures are transport errors reported by Task 03; machine code must not suggest disabling browser protections or retry through an invented proxy.

Do not combine command/monitoring sessions automatically. V1 HTTP/telnet hazards include external clients; local queuing cannot ensure exclusivity. Expose this limitation in profile metadata.

## Bounded framing, parsing and serialization

### Stream decoder

Serial chunks may split any newline, UTF-8 sequence or reply. Retain bounded partial lines; accept profile-defined terminators and treat CRLF as one delimiter. Never equate callbacks with replies or require a trailing newline per callback.

Parse ASCII protocol tokens and explicit UTF-8 diagnostic/filename text. Invalid bytes produce bounded diagnostics and defined resynchronization, never numeric zero. Discard overlong lines through the next delimiter; mark affected replies ambiguous and never accept truncated acknowledgments.

Cap partial bytes, lines per dispatch, line/response length, fields, diagnostic previews and unsolicited messages. Overflow faults the session with `receive_overflow`; never silently drop possible acknowledgments. Preserve possibly sent mutation uncertainty.

Separate banners, unsolicited reports and replies. Ignore empty lines only where permitted. Use anchored grammar: `ok`/`error`/temperature substrings inside filenames or prose are not protocol tokens.

### Response assembler and acknowledgment

Build a per-command response matcher with accepted line categories, bounded accumulator, expected terminator/ack grammar, error grammar and timeout behavior. Associate replies with the single response-bearing in-flight command. Never dispatch a new command merely because an arbitrary line arrived.

Multiline output such as file listings may end with a command-specific terminator plus a general acknowledgment. Follow the exact selected dialect; do not expose a partial list as complete on timeout or disconnect. If no reliable completion rule is evidenced for an operation, mark that operation unsupported and record what evidence is missing.

A firmware acknowledgment establishes only the documented acceptance/completion property of that reply. A motion-command `ok` must not be relabelled “motion complete” unless the protocol explicitly provides that guarantee. Position, job progress and stop state must be updated from observations, not inferred from successful command transmission.

Recognize busy/wait/status output without extending absolute deadlines indefinitely. Use a separate idle deadline only where documented. After timeout, retire/resynchronize before further mutations so late replies cannot complete the next command.

### Numbers, units and command construction

Parse complete decimal tokens with finite/range checks independent of locale. Reject junk, overflow, NaN/Infinity and disallowed negatives. Specify matching decimal formatting/rounding in both languages so serialization preserves physical meaning.

`axis_map` maps stable logical IDs to evidenced controller axis designators and dimensional units. Do not assume exactly XYZ, a Cartesian machine, linear motion on every axis or a printer extruder. Rotary units are angular; a feed-rate unit must be compatible with the selected axis/action and controller mode. Unsupported coupled-axis semantics are explicit, not silently converted.

Canonical typed actions carry physical values and units. Convert only through a dimension-aware conversion table. Do not let a UI label such as “mm” set the controller's modal unit state. A jog implementation must either use an evidenced independent/relative command or an explicitly serialized mode-change sequence with tracked restoration and failure handling; never blindly send `G91`, a move and `G90` around an unknown active program.

Use fixed templates and validated typed values. Reject CR/LF/NUL/forbidden metacharacters in names/paths; never interpolate console commands into another command. Apply encoded-byte limits including terminators.

## Machine state, telemetry and capabilities

Keep connection state separate from machine activity. Connection transitions include disconnected, connecting, connected, reconnecting and faulted as defined by the canonical contract. Machine activity includes unknown and evidenced operating states; lack of replies is not evidence of idle, stopped or ready. Preserve an alarm condition until the selected profile provides evidence it cleared.

Every measurement is `{value,unit,observed_at,validity}` with `known`, `unknown` or `stale`. Use monotonic event time. Only a successfully parsed observation updates `observed_at`; a timer, request acknowledgment or repeated UI read does not refresh it. A connection transition marks affected measurements stale/unknown without replacing remembered values with fabricated zeros.

Model axes, outputs and temperatures as collections with stable configured IDs and capability metadata. Position may need separate machine/work coordinates if evidenced; never collapse coordinate systems into one unlabeled number. Record homing knowledge independently from position. Do not infer homing from a zero coordinate or successful connection.

Model capability-specific spindle/laser/heater/fan/coolant/vacuum/other outputs with kind, units, range, read/write flags and provenance. Percentage, PWM and RPM are not interchangeable.

Preserve alarms/error codes with bounded sanitized context. An error fails its operation without erasing unrelated telemetry. Unknown fields require bounded namespaced diagnostic/extension storage.

Coalesce state/freshness changes into immutable `snapshot_changed` effects per dispatch, preserving terminal results. Do not expose mutable internals or rebuild large snapshots per byte.

### Polling scheduler

Implement timers as `tick` processing; never create a platform timer inside this library. Poll only read-only queries supported by the profile and permitted by telemetry policy. Use separate configurable cadences for connected-idle and job-running states; no fabricated universal safe frequency. Do not poll V1 HTTP during active file execution.

A due query enters the same arbiter as user/plugin commands. Coalesce duplicate pending telemetry queries, give them bounded priority and prevent them from starving user requests. Skip obsolete polls after disconnect or package changes; never build a backlog of every missed interval.

Explicit `refresh_status` returns a result describing what observations were requested/obtained, including partial unsupported fields. It must not require every machine type to expose temperature or job state. Maintain field-level freshness so one successful query does not mark the entire snapshot current.

## Request policy, queue and delivery semantics

### Authorization and capabilities

Serialized content/guest payloads contain MachineIntent only. MachineRequest{key,intent,origin,grant_ref} is created by the platform from live owner identity and opaque host authority; reject claimed content/guest grants. Inject AuthorizationPort.authorize(grant_ref,origin,intent,now_ms) through MachineConfig. Each host request carries that origin and authorization context. Call AuthorizationPort at admission and again immediately before a mutation leaves the queue, because session, grants, profile or machine state may have changed. A screen, plugin and privileged console all pass through this same service; none can invoke physical transport directly.

Home/jog/output/job/stop/console actions require relevant grants and capabilities. UI confirmation belongs elsewhere; missing/stale decisions return `permission_denied`/`authorization_expired`. A grant permits the attempt, not a physical safety claim.

Return distinct machine-readable reasons and readable redacted messages; never collapse unsupported, denied, stale, disconnected, busy, malformed and uncertain outcomes into false.

Never automatically clear interlocks/alarms, home, enable motors/heaters or unlock firmware. Unknown prerequisites fail explicitly; this source-only task cannot qualify machine safety.

### Command arbiter

Use one ordered owner of response-bearing commands per machine session. Implement a bounded queue of typed operations, their parent request, required capabilities, deadline, delivery state and response matcher. Do not allow overlapping untagged requests merely because serial or WebSocket APIs can accept concurrent writes.

Admission checks reserve queue/resources before accepting a request. Reserve enough effect capacity for its terminal outcome. Queue exhaustion returns `queue_full` without emitting a write effect. Coalesce read-only polling requests but never merge separate mutating user actions or silently replace one jog with another.

Cancellation of a queued unsent operation removes it and completes as cancelled. Cancellation after transport submission records delivery state and cannot claim the command was undone. `disconnect` may terminate local work but does not equal `stop`; `job_cancel` is a machine action with its own evidenced semantics.

Priority stop requests remove/preempt unsent ordinary work and use the earliest protocol-permitted dispatch opportunity. They cannot overtake bytes already handed to a physical transport unless an explicitly evidenced out-of-band mechanism exists. Do not introduce a second unsynchronized raw-byte path for emergency-looking UI actions.

If a multi-command action fails after an earlier command was accepted, return a partial outcome with the last known delivery stage. Restore protocol mode only when restoration is evidenced and safe to issue under the current state. Never launch an unbounded compensating sequence or infer rollback of physical effects.

### Delivery state and retry

`not_sent` means no bytes for the operation were accepted by an adapter. `partially_sent` means a strict prefix may have reached the transport. `sent_unacknowledged` means submission completed without the required controller acknowledgment. `acknowledged` reflects the exact documented acknowledgment property. `outcome_unknown` means available evidence cannot establish what the controller did.

Transport write completion includes accepted byte count. Validate it against the requested length; a partial completion is not success. For a partially transmitted line, reconnecting and resending the line can concatenate, duplicate or repeat motion; do not do so automatically. Close/fault the protocol session as necessary and retain a truthful terminal outcome.

Retry only operations explicitly classified as read-only/idempotent and only under a bounded documented policy. Do not automatically retry possibly delivered mutations after timeout, disconnect, HTTP failure, WebSocket closure, page reload, device sleep or restart. A retryable transport error does not make every domain request retryable.

After a new connection, allocate a new session ID, discard old parser state and reestablish observations. Do not replay the prior mutation queue. Queued unsent read-only requests may be rescheduled as new requests according to policy; queued user mutations terminate so intent is not silently carried into a different controller session.

## Canonical request behaviors

| Request | Required source behavior | Error and completion details |
|---|---|---|
| `connect` | Validate selected profile/settings, open the appropriate adapter and perform only documented nonmutating setup/identification | Connected means transport/protocol setup completed, not machine ready; unknown identity stays visible |
| `disconnect` | Retire session, finish pending requests with accurate delivery, request transport close and stale measurements | Never translate this to a physical stop or job cancellation |
| `refresh_status` | Schedule supported read-only telemetry through the arbiter and report field-level outcomes | Partial knowledge is explicit; unsupported temperature on a mill is normal |
| `query{query_kind}` | Resolve a typed query through the selected profile and bounded response parser | Unknown query kinds and undocumented response formats fail explicitly |
| `home{axes}` | Validate each mapped axis, grant, capability and evidenced command semantics | Do not assume all axes or declare homed from a write acknowledgment |
| `jog{axis,delta,feed_rate}` | Validate dimension/range/mode and serialize an evidenced controlled move | Never mutate modal state around a running job without a documented supported mechanism |
| `set_output{output_id,value,unit}` | Use output-specific mapping and range semantics; query/observe readback where supported | A successful setter acknowledgment does not invent a measured output value |
| `job_list` | Request and assemble a bounded board-resident listing with explicit completeness | Distinguish files/directories when evidence supports it; malformed/partial listing remains partial |
| `job_select{path}` | Validate a controller path and supported file type/path encoding; issue selection | Retain selected vs actively executing job separately; do not auto-start |
| `job_start` | Require a selected, supported job and authorized explicit action | Do not imply start success until the profile's acceptance condition; observed running may arrive later |
| `job_pause` | Use the exact profile's pause mechanism and report its documented meaning | Distinguish accepted pause request from observed paused motion/job state |
| `job_resume` | Resume only an evidenced resumable job state through the profile mechanism | Do not map resume to generic start when that could restart a file |
| `job_cancel` | Use a documented cancellation mechanism with known scope | If no exact semantics are evidenced, return unsupported; never substitute reset, disconnect or `M112` |
| `stop` | Attempt the selected software-stop mechanism with priority and transparent delivery state | Do not report physical emergency stop, cleared energy or stopped spindle from local transmission |
| `console_command{text}` | Require privileged console grant, bounded single command and explicit unsafe/mutating classification | Unknown commands are conservatively mutating; console cannot bypass limits, queue or authorization |

The official general command reference lists examples including `M105`, `M114`, `M119`, `M20`, `M23`–`M27`, `M112`, `M3` and `M5`. Build the exact mapping from the selected generation/module's source, including parameter grammar and completion semantics. Do not infer that every listed code works on every machine or that code names establish job cancellation/resume behavior.

## Board-resident jobs and path separation

Keep machine-program storage distinct from the SD content package that defines Smoothie Control's interface. `ContentPath` is a UI-package path; a controller's job path follows the selected board filesystem/protocol and must not be normalized by the content-path resolver. Define a private validated `BoardPath` representation and preserve the user's intended filename bytes within documented encoding limits.

Reject command delimiters and traversal where unsupported. Do not silently rewrite spaces, case, Unicode or directory separators into a different existing file. Handle the controller's documented root and quoting rules; if a path cannot be represented losslessly by the protocol, return `unrepresentable_path` rather than selecting another file.

Bound listing entries, names, nesting and reply bytes; no recursive whole-card enumeration. Preserve file/directory/unknown kind, optional size and exact identity. Extensions do not prove type; board text is never HTML.

Job state distinguishes no selection, selected, starting, running, pause requested, paused, resume requested, cancelling, complete, failed and unknown as permitted by canonical records. Pending local transitions must not overwrite observed machine state. Map unsupported distinctions to explicit pending operation metadata rather than inventing telemetry.

Progress may be bytes, line position, percentage or elapsed time only when evidenced. Validate ranges and label their unit. Do not convert an SD byte offset into precise time remaining. Completion requires an evidenced terminal report; reaching a displayed 100% or losing the connection does not prove completion.

External observed selection/job changes win over local assumptions. Report detectable conflicts and invalidate stale workflows; this application does not lock out other clients.

## Errors, observability and bounded resources

Use stable error codes, including `invalid_profile`, `unsupported_generation`, `unsupported_transport`, `unsupported_operation`, `missing_capability`, `invalid_axis`, `invalid_unit`, `out_of_range`, `permission_denied`, `authorization_expired`, `not_connected`, `busy`, `queue_full`, `receive_overflow`, `line_too_long`, `malformed_response`, `command_rejected`, `deadline_expired`, `outcome_unknown`, `unrepresentable_path` and `disposed`. Reuse canonical codes where already defined; do not create aliases for identical conditions.

Separate recoverable operation rejection from a protocol/session failure. A rejected temperature query need not destroy a healthy connection; ambiguous response ownership after dropped bytes may require retiring it. Record the specific transition reason and delivery implication, then notify consumers through result/snapshot effects in deterministic order.

Diagnostics contain operation kind, profile ID, session/request IDs, parser stage, bounded sizes and stable error code. Redact endpoint credentials, authorization tokens, file contents and user console text. Optional diagnostic raw previews are opt-in, bounded and sanitized; no unbounded serial transcript is retained in memory.

Configure limits for pending requests, commands per compound operation, receive bytes, lines per dispatch, response bytes, listing entries, telemetry fields, axis/output count, error history and effects per dispatch. Document default values as engineering defaults, not hardware-qualified capacities. Check sizes before allocating or concatenating.

Check peer counts before allocation and translate allocation failure to `resource_exhausted`. Catch/translate TypeScript boundary exceptions without unhandled Promises; portable dispatch remains synchronous.

## Integration handoffs and source-only completion

Task 02 constructs the native service in its firmware composition root, forwards serialized events and executes transport effects through UART/HTTP/WebSocket adapters. Task 03 constructs the TypeScript service in its browser composition root and does the same through granted Web Serial/fetch/WebSocket paths. This task supplies the exact imports, factory configuration, supported-profile list and effect/event ownership notes in its README and handoff.

Task 01 forwards typed content actions and consumes machine snapshots. Task 04 forwards plugin machine requests with the originating plugin's authorization/capability context; it receives request completion through the composition root. This task must not import either core or plugin host implementation, create dialogs or directly modify a screen.

Implement both dialect paths against the frozen signatures while platform source is being written. Record missing contract fields; continue unaffected work without waiting for research, hardware or compilation.

Source completion requires every owned file to be authored, exports/manifests to agree, each event branch to have real behavior, limits/errors to be explicit, supported operation tables to have evidence and the two implementations to follow the same written semantics. Read each file and compare the TypeScript/native operation and error tables manually. This is not execution-based validation.

The implementation handoff must list files, public API, chosen dependency versions if any, profile support and per-operation unsupported reasons, default limits, source inspection performed, integration notes for Tasks 02/03 and unresolved contract/evidence questions. Include a concise changelog paragraph and mark every implementation/checklist item honestly.

Explicitly defer: compilation/linking, TypeScript checks, lint, parser/queue tests, parity tests, real serial/WebSocket/HTTP behavior, browser permissions/origin restrictions, board firmware version compatibility, command acceptance, telemetry interpretation, motion/output correctness and physical safety qualification. Do not write or run these tests under the grant. A later authorized validation campaign must cover arbitrary chunk boundaries, malformed responses, disconnect timing, partial writes, duplicate callbacks, modal jog behavior, queue overflow and every selected machine profile before operational use.

Completion reports source behavior and remaining uncertainty, never guaranteed stopping, universal firmware support, physical safety or demonstrated runtime parity.

## Appendix: Primary documentation and interpretation notes

- [Project README](../../README.md): product requirements; older sequencing is superseded within the assigned grant.
- [Task 01 shared runtime contract](01-shared-content-runtime.task.md): constructors, records, scheduling and ownership.
- [Smoothieware networking](https://smoothieware.org/network): V1/V2 service distinctions, HTTP restrictions, V2 command/upload WebSocket endpoints and limits. Preserve generation/section locators when implementing from this page.
- [Smoothieware configuration options](https://smoothieware.org/configuration-options): machine features and communication settings.
- [Smoothieware supported G-codes](https://smoothieware.org/supported-g-codes.html): command entry points; verify exact generation/module semantics.
- [Connecting Smoothie](https://smoothieware.org/connecting-smoothie): serial/connection context.
- [Smoothieboard V1 specifications](https://smoothieware.org/smoothieboard-v1-specifications): hardware context, not electrical qualification.

Re-read the exact upstream rule and retain its locator when implementing. Do not download unrelated research manuals, execute downloaded code or imply device validation from documentation.

## Appendix: Recorded questions and selected defaults

These are nonblocking engineering decisions for independent implementation, not a request for thirty approvals. Apply the selected default unless explicit user instructions or primary evidence contradict it; record any compatible adjustment and coordinate canonical-contract changes with Task 01.

1. Which firmware family is implemented now?
   - [x] Smoothieware V1/V2 through explicit supported profiles.
   - [ ] Implement Marlin/GRBL dialects in this grant as well.
   - [ ] Other: __________.

2. How is an unknown firmware generation handled?
   - [x] Preserve unknown and reject unevidenced operations.
   - [ ] Treat generic serial acknowledgment as V1 identification.
   - [ ] Other: __________.

3. Where are the public machine types defined?
   - [x] Task 01 canonical contracts, shared by every caller.
   - [ ] Duplicate types inside each platform.
   - [ ] Other: __________.

4. How do services access physical I/O?
   - [x] Return typed effects executed by Tasks 02/03.
   - [ ] Open drivers or browser APIs inside the domain service.
   - [ ] Other: __________.

5. How many response-bearing commands may overlap?
   - [x] One per untagged machine protocol session.
   - [ ] Allow every caller to send concurrently.
   - [ ] Other: __________.

6. What does a local transport write receipt establish?
   - [x] Accepted byte count/delivery stage only.
   - [ ] Successful machine execution.
   - [ ] Other: __________.

7. May a possibly delivered mutation be retried automatically?
   - [x] No; preserve unknown outcome and require new explicit intent.
   - [ ] Retry all timeout failures after reconnect.
   - [ ] Other: __________.

8. What happens to queued mutations on reconnect?
   - [x] Terminate them and create a new session without replay.
   - [ ] Carry them silently into the new connection.
   - [ ] Other: __________.

9. How are input chunks framed?
   - [x] Bounded incremental byte/line decoding across arbitrary boundaries.
   - [ ] Assume one callback contains one complete reply.
   - [ ] Other: __________.

10. How does an overlong protocol line behave?
    - [x] Discard to a defined boundary and report ambiguity/overflow.
    - [ ] Truncate it and continue acknowledgment matching.
    - [ ] Other: __________.

11. How is absent telemetry represented?
    - [x] Unknown/stale with separate observation time and units.
    - [ ] Zero, idle or safe defaults.
    - [ ] Other: __________.

12. Which axes are assumed?
    - [x] Only explicitly configured, dimensioned axis mappings.
    - [ ] Fixed XYZ plus one printer extruder.
    - [ ] Other: __________.

13. How are printer and non-printer outputs modeled?
    - [x] Capability-driven collections with semantic kind and units.
    - [ ] Fixed heater/fan fields for every machine.
    - [ ] Other: __________.

14. What establishes that an axis is homed?
    - [x] Specific evidenced controller state, otherwise unknown.
    - [ ] A zero position or successful home-command write.
    - [ ] Other: __________.

15. How is jog mode handled?
    - [x] Use evidenced semantics and explicit modal-state/compound-operation policy.
    - [ ] Always send relative move then force absolute mode.
    - [ ] Other: __________.

16. What does software stop promise?
    - [x] A best-effort protocol request with transparent outcome.
    - [ ] Physical emergency-stop or guaranteed motion cessation.
    - [ ] Other: __________.

17. How do plugin requests receive authorization?
    - [x] The same machine policy using the plugin's explicit context.
    - [ ] Plugin host bypasses the queue and writes raw bytes.
    - [ ] Other: __________.

18. Is the console an unrestricted escape hatch?
    - [x] No; privileged, bounded and subject to the same policy/arbiter.
    - [ ] Yes; all input is sent directly.
    - [ ] Other: __________.

19. How does V1 HTTP command support begin?
    - [x] Explicit unsupported status until an exact usable dialect is evidenced.
    - [ ] Invent a generic POST endpoint from the existence of an HTTP page.
    - [ ] Other: __________.

20. What is the V2 Ethernet command surface?
    - [x] Documented HTTP-origin WebSocket `/command` with bounded complete messages.
    - [ ] Treat static file HTTP responses as command acknowledgments.
    - [ ] Other: __________.

21. Are FTP, telnet and firmware upload added now?
    - [x] No; keep current serial/HTTP/WebSocket contract and board-resident job scope.
    - [ ] Add new transports and firmware maintenance workflows.
    - [ ] Other: __________.

22. How are content-package paths and job paths related?
    - [x] Separate validators and identities for separate filesystems/protocols.
    - [ ] Normalize both through the SD-relative content path parser.
    - [ ] Other: __________.

23. What happens if a filename cannot be encoded safely?
    - [x] Return an explicit unrepresentable-path result.
    - [ ] Rewrite the name or strip characters silently.
    - [ ] Other: __________.

24. Does job selection start execution?
    - [x] No; start is a separate authorized action.
    - [ ] Automatically start any selected file.
    - [ ] Other: __________.

25. How is undocumented job cancellation handled?
    - [x] Unsupported with precise missing semantics; no dangerous substitute.
    - [ ] Substitute reset, disconnect or emergency-looking G-code.
    - [ ] Other: __________.

26. How are periodic status queries queued?
    - [x] Coalesced bounded read-only operations through the same arbiter.
    - [ ] Independent parallel polling streams that bypass user commands.
    - [ ] Other: __________.

27. How are telemetry timestamps refreshed?
    - [x] Only on a successfully parsed observation of that field.
    - [ ] On each tick, UI read or successful command write.
    - [ ] Other: __________.

28. How are protocol diagnostics retained?
    - [x] Structured, bounded and redacted; raw previews opt-in.
    - [ ] Full perpetual serial/network transcripts.
    - [ ] Other: __________.

29. How is cross-language behavior established during this grant?
    - [x] Shared written semantics and manual source reconciliation, explicitly untested.
    - [ ] Claim parity from matching filenames or API shapes.
    - [ ] Other: __________.

30. Are builds, tests or test authoring part of completion?
    - [x] No; source writing/readback only, with deferred validation listed.
    - [ ] Add a test suite or run checks despite the grant restriction.
    - [ ] Other: __________.

31. Who integrates the machine service into applications?
    - [x] Task 02 owns firmware composition and Task 03 owns browser composition.
    - [ ] Leave integration to an unspecified sixth agent.
    - [ ] Other: __________.

32. What UI artifacts may this task author?
    - [x] None; expose state/actions/errors for future research-informed interfaces.
    - [ ] Machine-specific menus and sample screen YAML.
    - [ ] Other: __________.

## Appendix: Project history and implementation record

- 2026-10-13: Product requirements describe a content-driven ESP32/browser framework, Smoothieware-first connectivity and support for multiple CNC machine types. Research and hardware notes exist; machine-service implementation is not established.
- 2026-10-13: The user requested five independent source-writing assignments before interface research returns, explicitly excluding compilation/testing and actual interface definition files. This brief defines the machine/protocol responsibility within that grant.
- 2026-10-13: Planning evidence distinguished V1 HTTP hazards from V2 command WebSockets, and transport acceptance from machine outcome. These distinctions are contractual limitations, not findings from a live controller run.
- 2026-10-13: Authored TypeScript and portable C++17 machine factories, bounded protocol profiles/parsers/serializers, authorization, arbitration, delivery uncertainty, telemetry/models, polling and board-job workflows. Consumed canonical output/range/resource/freshness extensions and coordinated platform callback ownership. Source readback found and corrected metadata, unit-race, endpoint-grammar and disposal issues. Four further source corrections were not applied because automatic CC Safety Net misclassified a TypeScript property as a sensitive path and prohibited retry; full remaining list and changelog paragraph are in `docs/implementation/05-machine-services.md`. Source completion is partial; not compiled, not tested, not run.


- 2026-10-13 source completion milestone: after the user's instruction to apply the remaining corrections in all owned languages, the normal edit succeeded. Both implementations reserve connect-parent keys during collision recovery, reject retired callbacks before side effects, retire channels after console rejection and observe the exact V2 alarm report. Final source review reconciled a reserved stop slot, wide timeout/required-limit validation, decimal rounding, capability masking, parsing differences, diagnostic context and disposal memory. Task 02 was notified of its composition effect-capacity mismatch. No compilation, tests, execution, hardware access or Git mutation occurred.

## Appendix: Verbatim original request

ok now let's say this project got a "grant" of five different agents that can work on the project for free for the coming few hours, and we want them to do the most amount of work in that time (that means no wasting time compiling anything or testing anything, just write as much code as we can), cand we know we won't have the results of the "research" for a few days, so we want those 5 agents to work on things that we can do before we have the results of the research. this essentially means we can work on everything EXCEPT for the actual "files" that "define" the actual interface itself, like it's structure etc, but we can implement the framework, both the esp32 system and the web system, etc etc. now what I want you to do is break that work into 5 separate parts/tasks that can be worked on in parralel all of them. and then ofr each of those "parts", for each, create a docs/tasks/<nn>-<task-name>.task.md file that describes in extreme detail how to implement that task fully. please create these files, and then describe to me what you created.


## Authorized executable validation follow-up (2026-10-13)

The user authorized the next implementation lifecycle after the source grant: write/run tests and compile applicable code. The source-only restrictions above describe the completed original grant; this follow-up may perform machine-owned executable validation through the required remote compiler service. Research, product screen definitions, live controller actuation and peer implementation ownership remain excluded.

- [x] Add TypeScript protocol, operation and lifecycle tests; local and remote suites pass 77 tests / 316 assertions.
- [x] Compile the production native library and execute the expanded sanitized C++17 suite remotely: 191 assertions, exit 0 with verified receipt.
- [x] Finish strict TypeScript, warning/error and exception/RTTI-disabled native compilation, sanitized execution and fifteen-turn cross-language comparison with verified receipts.
- [x] Compile the actual native CMake manifests and execute their test target remotely: CTest 1/1 pass.
- [x] Record receipt source hashes, integration boundary readback, remaining platform/hardware qualification and changelog in docs/implementation/05-machine-services.md.
