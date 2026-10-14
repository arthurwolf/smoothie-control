# Task 01 — Shared content contracts and portable interface runtime

Status: source completion recorded 2026-10-13 after manual source readback. Source written, not compiled, not tested, not run. Handoff: `docs/implementation/01-shared-content-runtime.md`. Created 2026-10-13.

## Assignment and grant boundary

Implement the framework that interprets future interface packages in C++17 on ESP32 and TypeScript in a browser. Own the content model, validation, deterministic layout semantics, navigation mechanics, input routing, bindings, theme resolution and portable runtime state. The five assignments are simultaneous peers: this document is their day-one contract, not a prerequisite that the other four must wait to finish.

Source-writing grant: Do not compile, build, install dependencies, run tests, write tests, run type checking or linting, launch servers, use a simulator, flash hardware, actuate a machine or deploy anything. Read source and official API documentation as needed. Read back your changes and inspect imports, ownership and method signatures without executing the implementation. Report source complete separately from compiled, tested, hardware-qualified or operational. None of those latter claims is authorized or established by this grant.

Do not author actual product screen YAML, menus, information architecture, machine-specific screen flows, representative/demo dashboards, sample screen packages or a preferred navigation taxonomy. The pending panel research owns those decisions. Schemas, interpreters, generic components, state machines, parsers, themes and platform boot/error shells are in scope. Framework support for a feature is not permission to invent the eventual interface using it.

The original brief-preparation session created documentation only. Explicit assignment of this brief activated the newer source-only grant over older research-first sequencing. Preserve requirements, unrelated authorization boundaries, concurrent work and research; do not launch the research goal.

## Five-agent ownership and integration map

| Task | Sole production ownership | Integration responsibility |
|---|---|---|
| 01 Shared runtime | `contracts/**`, `packages/contracts/**`, `packages/core/**`, `native/core/**`, `themes/**` | Canonical contracts, both core implementations, root changelog consolidation |
| 02 ESP32 platform | `firmware/**` | Firmware composition root, hardware/OS/storage/render/I/O adapters; consumes all three native libraries |
| 03 Browser platform | `web/**`, `packages/browser-platform/**`, root `package.json`, root `tsconfig.json`, root `bunfig.toml`, `.gitignore` additions | Browser composition root and workspace configuration; consumes contracts/core/plugins/machine |
| 04 Wasm plugins | `packages/plugins/**`, `native/plugins/**`, `sdk/**` | Both plugin hosts, guest ABI and SDK bindings; plugins never own a physical transport |
| 05 Machine service | `packages/machine/**`, `native/machine/**` | Both protocol/domain services; platform adapters own physical transport and permission dialogs |

Each library owner owns its local manifest and internals. Task 02 owns ESP-IDF root configuration; Task 03 owns root JavaScript workspace metadata. Do not rewrite another owner's manifests. Native components are named `sc_contracts`, `sc_core`, `sc_plugins`, `sc_machine`; Task 01 owns `contracts/native/CMakeLists.txt` for `sc_contracts`. TypeScript package names are `@smoothie-control/contracts`, `/core`, `/browser-platform`, `/plugins`, `/machine`, where each suffix replaces `contracts` after `@smoothie-control/`. Their public entry is `src/index.ts`; native public headers are `<smoothie_control/contracts.hpp>`, `<smoothie_control/core.hpp>`, `<smoothie_control/plugins.hpp>`, `<smoothie_control/machine.hpp>`.

Task 02 registers `contracts/native` and `native/{core,plugins,machine}` as ESP-IDF components. Task 03 declares `packages/*` and `web` as Bun workspaces. Declare upstream-evidenced versions; no install, fabricated lockfile or generated output. Expose public entrypoints first; callers use these signatures immediately without copying missing colleague modules. Continue owned work during integration dependencies.

Each agent owns its task checklist/history and implementation handoff. Task 01 consolidates root `CHANGELOG.md` from the four handoff paragraphs. Tasks 02/03 own application integration; no sixth integrator. Preserve concurrent edits. No Git mutation/remote command, branch/worktree, publishing, paid inference, purchase, account change or external message is granted.

## Frozen shared contract, version 0.1

This provisional engineering contract is normative for all five tasks. Task 01 materializes it in `contracts/spec/contract-v0.1.md`, `contracts/schema/`, `contracts/native/include/smoothie_control/contracts.hpp` and `packages/contracts/src/`. No platform/SDK duplicates. The owner records compatible extensions; incompatible changes require coordinated version/caller updates. Only declared extension fields may be ignored.

### Execution and value model

Use two idiomatic implementations with the same specified semantics: portable C++17 and TypeScript, not a shared Wasm core. The embedded plugin engine must not also be a prerequisite for running the UI. C++ standard-library use must be bounded by configured resource limits, with no exceptions or RTTI required by the public API. Platform-specific allocation policy stays injectable. TypeScript uses Bun for tooling and snake_case functions/values; types use PascalCase. No `any`, `@ts-nocheck`, const enums or unchecked parsed JSON contracts.

Contract primitives: `U32` is 0..4294967295; `I32` is -2147483648..2147483647; `Number` is finite IEEE-754 binary64; `String` is valid UTF-8 at native/guest boundaries and Unicode scalar text in TypeScript; `Bytes` is a copied or explicitly transferred byte buffer, never JSON/base64 by default. `JsonValue` is null, boolean, finite number, string, ordered array or string-keyed object. Public operations use discriminated typed records; arbitrary `JsonValue` is reserved for validated binding values, plugin messages and namespaced extension data. Reject duplicate JSON/YAML mapping keys. No NaN, Infinity, implicit date objects, host pointers, BigInt or executable expressions.

`Result<T>` is `{ok:true,value:T}` or `{ok:false,error:ScError}`. `ScError` has `code` (stable snake_case), `message`, `retryable`, optional `path`, `source_line`, `source_column`, `details` (bounded non-secret diagnostic values). Expected invalid input is a result, not an exception. Exceptions at third-party boundaries are caught and translated. Time is monotonic unsigned milliseconds represented as safe integers no greater than 2^53-1; timeouts use elapsed durations, never wall-clock time. Host adapters provide `now_ms`. Wrap/overflow is handled at the adapter before values enter services.

`RequestKey` is `{session_id:U32, request_id:U32}`; session IDs change on reconnect, package activation, restart or disposal as applicable. Never reuse an outstanding pair; fail allocation on exhaustion until a new session can be created. Every async result retains its origin key and service kind. Late results from a retired session are dropped and logged once. Cancellation before delivery can remove work; after delivery it cannot promise reversal. Bytes handed to asynchronous code have one documented owner and valid lifetime through its terminal callback.

All portable services expose `dispatch(event) -> Result<Effect[]>`, called serially by the platform composition root. `CoreEvent/CoreEffect`, `MachineEvent/MachineEffect`, and `PluginEvent/PluginEffect` are separate typed unions, not an untyped universal bus. A dispatch performs bounded local work, returns ordered effects, and never waits for I/O or recursively dispatches. The platform queues effects and feeds later completions back as events. Events carry `now_ms`; asynchronous events also carry their key. A failed dispatch leaves state unchanged and emits no effects; reserve capacity before commit. Post-handoff failures arrive as completion events. Shutdown is an event: platforms drain close/cancel/retirement effects to terminal or explicit uncertainty before `dispose() -> void` frees local ownership. Never free resources still executing. Service sessions are independent: package changes retire core/plugin owners, not in-flight machine sessions; reconnect retires the machine session. Both platforms drain the same FIFO scheduling order: already-queued external events, then effects in returned order, then newly-arriving completions in arrival order. A fixed per-turn budget yields to the platform event loop. No multithreaded service mutation.

### Content paths and packages

`ContentPath` is a normalized package-root-relative path, e.g. `screens/file.yaml`. No leading slash, empty segment, backslash, NUL, drive letter, URI scheme, query/fragment or `.`/`..` segments. References always resolve from the package root, never the caller file's directory; filesystem symlinks are rejected or constrained by the adapter to remain inside the chosen root. Percent sequences are literal path bytes, never URL-decoded into traversal. Names are case-sensitive in the contract; a package whose names collide on the target filesystem is rejected. UTF-8 names are supported; do not silently normalize Unicode into another filename. Task 01 owns `normalize_content_path` and collision rules; platforms enforce actual root confinement.

The future on-disk package manifest is `package.yaml` with required `schema_version: "0.1"`, `package_id`, `package_version`, `entry_screen`, `files` (path, byte_length, sha256, media_type); optional `theme`, `required_capabilities`, `plugins` (id, wasm_path, permissions, limits). The schema accepts future interface authors' content; this grant creates no actual manifest or entry screen. Manifest file digests are integrity checks, not publisher authentication. Absolute count/size limits are configurable and checked before allocation. Package selection is explicit, and one immutable package revision is pinned for every live screen/plugin session.

Task 01 implements manifest validation and an activation coordinator state machine: `idle -> staging -> validating -> ready -> activating -> active`, with `failed` retaining the previous active revision. Platforms implement staging storage, digest reads, durable activation records and recovery. An activation is permitted only after all listed files are present and validated; unknown/unlisted files are excluded from execution. Task 01's `ActivationPlan` describes the selected revision and files, never a platform rename operation. Task 02/03 own crash-consistent publication. Running sessions retain old handles until closed; new sessions use the new revision. Firmware OTA is a distinct platform concern.

### Generic screen model, never authored product screens

Define `ScreenDefinition` with required `schema_version`, `id`, `root`; optional `title`, `theme`, `variants`, `initial_focus`, `state_defaults`, `on_enter`, `on_leave`, `extensions`. `root` is a `NodeDefinition` with required stable `id` and `kind`, optional `layout`, `style`, `visible_when`, `enabled_when`, `a11y`, `bindings`, `events`, and kind-specific fields. First-release primitives are `container`, `text`, `image`, `icon`, `button`, `value`, `progress`, `toggle`, `number_input`, `text_input`, `list`, `canvas`. Lists expose bounded windowed items, stable keys and selection; they do not impose menu semantics. Canvas consumes bounded declarative draw primitives and cannot execute scripts.

Node IDs are unique/stable within a screen. Text is plain UTF-8, never HTML; media uses package paths, never remote URLs. Icons use licensed packaged vectors/bitmaps; framework chrome may use Tabler. Task 01 validates primitive records; platforms own font measurement, rasterization, decoding and physical input.

`Action` is a discriminated union: `navigate{target,mode:"push"|"replace"}`, `back{}`, `set_state{scope:"screen"|"session",key,value}`, `run_plugin{plugin_id,entry,payload?}`, `machine_request{intent:MachineIntent}`, `play_sound{asset?,tone?}`, `show_dialog{dialog:DialogDefinition}`, `close_dialog{dialog_id,result?}`. `DialogDefinition` is bounded framework data with text, input specification and explicit result choices, not pre-authored product flow. Machine actions always reach Task 05 policy; content cannot send raw transport bytes. Plugin-created screens use this same node/action model and permissions; no independent navigation engine.

Navigation mechanics: push preserves the previous screen's instance state/focus/scroll; replace destroys the replaced instance; back destroys the top instance and restores the previous one; empty back is a typed `at_root` result with no machine effect. Maximum stack depth defaults 32; a failed load never destroys the visible current screen. Enter/leave actions execute once per corresponding lifecycle transition, with reentrancy guards. A plugin view is scoped to its plugin session and cannot outlive disposal. Deep-link availability is an engine API accepting a validated content path, not a chosen menu hierarchy. No actual navigation routes are provided in this grant.

### Bindings, layout, rendering and input

Bindings use a parsed data-expression grammar, never JavaScript, eval or native code. Permit literals, named lookups (`screen.*`, `session.*`, `machine.*`, `capabilities.*`), comparison, boolean operators, arithmetic with finite-result checks, coalesce, and explicit number/text/unit formatting. Ban assignment, loops, arbitrary calls, dynamic property prototypes and arbitrary file/network access. Depth and operation limits apply. Missing/invalid data produces an explicit unknown value that renderers distinguish from zero/false; disabled actions include an accessible reason.

Layout is a documented flex-like subset, not full CSS: row/column, grow/shrink, fixed/percentage/auto basis, min/max, padding/gap, align/justify, wrap, scroll viewport and overflow clipping. Logical dimensions are independent of device pixel ratio. Resolve flex line allocation in source order; distribute remaining integer rounding units in source order. Measurement callbacks provide text/image intrinsic bounds. Use fixed-point 1/64 logical-pixel geometry internally where practical, saturating checked arithmetic, and explicitly round final device bounds at the adapter. Publish exact measure/layout/rounding order so both implementations agree. Text font metrics may differ, but decisions, visibility, focus and action semantics must not.

`Viewport` has width, height, scale, shape (`rect` or `round`), safe_insets, density, orientation. Round shape means a rectangular layout space with a documented inscribed safe rectangle plus circular clipping; callers may opt specific decorative nodes into the outer circle. No inaccessible interactive targets outside the safe region by default. `variants` select by declared min/max size, shape and density; rank by explicit priority then declaration order, do not merge multiple winners. Layout and focus recompute atomically on resize/density change while retaining stable node IDs.

`ThemeTokens` define colors, text roles, spacing, radii, border widths, focus, disabled/busy/error states, sound preferences and optional sizing scales. Task 01 supplies token-only defaults in `themes/light.yaml`, `themes/material-dark.yaml`, `themes/cyberpunk-dark.yaml`, `themes/blueprint-dark.yaml`; these are permitted theme assets, not screen files. Token inheritance is acyclic and bounded. Local user overrides layer over package theme over selected default; invalid override falls back with a diagnostic. Theme change never changes actions or navigation.

`InputEvent` kinds: pointer_down/move/up/cancel (id,x,y), focus_next/focus_previous, activate, back, adjust (signed delta), key (key,pressed,modifiers), text (text), composition_start/update/end, joystick (x,y,pressed). Include source, timestamp and repeat flag. Platforms normalize devices and debounce hardware; core owns hit-testing, focus, activation, disabled/hidden filtering, modal capture, scroll selection and adjustment semantics. Never replay an activation across screen/session changes. Lost focus/device disconnect synthesizes cancellation, not a stuck press. Explicit safety controls must not depend solely on pointer hover or long-press.

`RenderFrame` is immutable with revision, viewport, ordered `RenderNode[]`, dirty_regions and accessibility/focus metadata. `RenderNode` includes stable id, primitive kind, bounds, clip, resolved style, rendered value/text, asset reference, interaction state and optional draw primitives. Draw primitives are rect/rounded_rect, line/polyline, circle/arc, text, image; every collection and coordinate is bounded and finite. Clip stack is balanced; host memory pointers never appear. Task 01 owns scene construction and invalidation; Tasks 02/03 own rendering, decoded asset caches, font handles, device-pixel mapping and release after a frame is retired.

### Public constructors, files and event boundaries

TypeScript public exports are `create_runtime(config: RuntimeConfig): Result<Runtime>`, `create_machine_service(config: MachineConfig): Result<MachineService>`, `create_plugin_service(config: PluginConfig): Result<PluginService>`. `Runtime`, `MachineService`, `PluginService` expose their typed `dispatch` and `dispose` above; `Runtime.get_snapshot(): RuntimeSnapshot` returns immutable state. Native factories in namespace `smoothie_control` use the same names and records, return `Result<std::unique_ptr<Runtime>>` and equivalent service types; dispatch takes a const event reference and returns an owned bounded vector of effects. Factories accept only validated configuration and non-owning interfaces with explicit lifetimes, not platform globals. Platform ports can be owned in the composition root and remain alive until all services are disposed.

Contracts export `common.ts`, `content.ts`, `scene.ts`, `input.ts`, `core.ts`, `machine.ts`, `plugins.ts`, `platform.ts` through `index.ts`; native records mirror them. Task 01 owns records; Tasks 04/05 own behavior and propose compatible additions.

Core events include `start{package_revision,entry_screen}`, `content_loaded{key,path,bytes}`, `content_failed{key,error}`, `input{event}`, `viewport_changed{viewport}`, `theme_changed{tokens}`, `machine_snapshot{snapshot}`, `machine_completed{key,result,delivery_state}`, `plugin_scene{session_id,screen}`, `plugin_finished{key,result}`, `plugin_action{key,plugin_session_id,action}`, `plugin_state_request{key,plugin_session_id,operation,state_key,value?}`, `plugin_scope_retired{plugin_session_id,reason}`, `sound_completed{key,result}`, `measurements_changed{generation}`, `dialog_result{key,dialog_id,result}`, `tick{now_ms}`, `shutdown`. Core effects include `read_content{key,path,max_bytes}`, `render{frame}`, `machine_request{key,intent,origin}`, `plugin_request{key,request}`, `sound_request{key,request}`, `platform_dialog{key,dialog}`, `cancel{key}`, `request_completed{key,result}`, `plugin_input{plugin_session_id,scene_revision,event}`, `diagnostic{error}`. Layout measurement is a synchronous bounded read-only `MeasurementPort` in RuntimeConfig, never an asynchronous effect; native/browser metrics need not be identical. No core event performs disk or hardware I/O directly.

Machine records: `MachineConfig{profile,limits,telemetry_policy,authorization_port}`; `MachineProfile{id,family:"smoothieware",firmware_generation:"v1"|"v2"|"unknown",firmware_version?,transport,capabilities,axis_map,units}`. Unknown is genuinely unknown, never automatically treated as v1. `MachineIntent` kinds are connect, disconnect, refresh_status, query{query_kind}, home{axes}, jog{axis,delta,feed_rate}, set_output{output_id,value,unit}, job_list, job_select{path}, job_start, job_pause, job_resume, job_cancel, stop, console_command{text}. `MachineRequest{key,intent,origin,grant_ref}` is host-only. Serialized content/guest data carries only MachineIntent; reject claimed origins, grants, confirmations or transport handles. Platform composition derives identity from the live owner and mints opaque session-scoped HostGrantRef through local policy. Task 05 calls the injected `AuthorizationPort.authorize(grant_ref,origin,intent,now_ms)->Result<AuthorizationDecision>` at admission and before a mutating write. Missing/revoked/mismatched grants deny. Console remains privileged; authorization permits an attempt, not a safety claim. Requests not evidenced for the selected firmware/profile return unsupported.

`MachineSnapshot` includes session_id, connection state, machine state, timestamp, capabilities, axes, outputs, temperatures, job and alarms. Every measurement is `{value,unit,observed_at,validity:"known"|"unknown"|"stale"}`; absent evidence is not idle/zero/safe. `MachineEvent` includes request, cancel_request{key}, transport_opened, transport_data (Bytes), transport_write_completed{key,accepted_bytes,delivery_state}, transport_response (HTTP/WebSocket metadata and Bytes), transport_closed, transport_error, tick, shutdown. `MachineEffect` includes open_transport, write_bytes, http_request, websocket_send, close_transport, request_completed{key,result,delivery_state,acknowledged_meaning?}, snapshot_changed, diagnostic. Task 05 alone serializes commands and interprets board replies. Tasks 02/03 only execute these transport effects and return bounded typed completions.

Transport ports share `TransportConfig` discriminants `serial`, `http`, `websocket` and operation keys. Serial data is a byte stream with arbitrary chunking, never presumed to be a line. HTTP response carries status, headers allowed by the adapter, bounded body and a delivery classification. Write completion means local transport acceptance, never machine execution. `DeliveryState` is `not_sent`, `partially_sent`, `sent_unacknowledged`, `acknowledged`, `outcome_unknown`. `TransportLimits` cap bytes, queue count, connection/read/write timeouts and receive work per turn. Task 05 sets protocol policy; platform adapters enforce resource/permission constraints. No automatic retransmission of possibly delivered machine mutations.

Plugin records: `PluginConfig{limits,capability_policy,engine_options}`; `PluginRequest` kinds load, start, event, stop, unload, host_response. `PluginEvent` includes request, guest_request, execution_finished, execution_trapped, deadline_expired, tick, shutdown. `PluginEffect` includes read_plugin_asset, execute_guest, terminate_guest, scene_changed, core_action, state_request, machine_request{key,intent,origin}, sound_request, dialog_request, retire_scope{session_id,pending_keys,dialog_ids}, request_completed, diagnostic. Task 04 is responsible for interpreting execute/terminate internally through its engine adapter; composition receives only effects that cross into core/machine/platform ownership. Plugin adapters return engine completions through the serialized plugin service, never directly mutate a scene or machine. Task 04 specifies the guest wire mapping for these exact semantic operations.

### Package coordinator and cross-service completion

Export `create_package_coordinator(config:PackageConfig):Result<PackageCoordinator>` from both core libraries; native returns `Result<std::unique_ptr<PackageCoordinator>>` with const config reference. The coordinator exposes `dispatch(PackageEvent)->Result<PackageEffect[]>` and `dispose()`. `PackageConfig{limits,available_capabilities}` uses the same immutable limits. `PackageEvent` variants: begin{key,revision,previous_revision?,manifest_bytes}, file_inspected{key,path,byte_length,sha256,document_bytes?}, inspection_failed{key,path,error}, publication_result{key,result}, abort{key}, recover{key,revision,manifest_bytes,publication_verified}, tick{now_ms}, shutdown. `PackageEffect`: inspect_file{key,path,max_bytes,include_document_bytes}, publish{key,plan:ActivationPlan}, activation_completed{key,result}, diagnostic{error}. All keys identify the candidate transaction; file replies also identify path. Duplicate/conflicting results fail the candidate.

Platforms read/hash bounded bytes; the coordinator validates manifests, referenced YAML bytes, inventory and capabilities. Exclude package.yaml from its own digest inventory; all referenced screens/assets/Wasm must be listed. `ActivationPlan{revision,previous_revision?,package_id,package_version,manifest_digest,files}` is immutable. Only successful durable publication/readback selects the candidate. Recovery revalidates inventory and requires publication_verified before reporting selected; no guessed pointer or partial package succeeds. Failure/abort retains the previous revision. Sessions pin old revisions; new sessions receive the selected revision explicitly.

Platform correlation is `{source_service,source_key,child_service,child_key,terminal}`. Route plugin core_action/dialog_request to plugin_action; scene_changed to plugin_scene; state_request to plugin_state_request (get/set, host-derived namespace); retire_scope to plugin_scope_retired and cancellation of unsent children. Core owns state and completes these requests through request_completed, routed to PluginRequest.host_response. Core plugin_input becomes PluginRequest.event. Machine request_completed routes once to core machine_completed or plugin host_response with truthful delivery_state. Sound/dialog/asset outcomes preserve the same parent key; core sound_completed and keyed dialog_result settle its requests. Retiring a plugin removes every owned view/modal, including suspended stack entries, without erasing possibly delivered machine operations.

### Guest ABI minimum, owned by Task 04

The exact imports, exports, memory ownership, statuses and ten operations in Task 04's ABI sections are normative day-one contracts. Use `smoothie_control_v1`, wasm32, little-endian values, strict UTF-8 JSON, no WASI and exported `memory`. Guest request_id=0 asks the host for a positive ID; acceptance means local queuing, not authoritative permission or completion. Push and pull are exclusive; pull `sc_on_event(0,0)` is only a wake-up. Binary asset arrays are the bounded JSON-ABI exception; platform Bytes remain buffers. Task 01 materializes canonical semantic payload types; Task 04 owns the wire mapping and SDKs.

Plugin limits cap module bytes, memory pages, stack, guest calls, event bytes, queue depth, handles, assets and scene nodes. Browser Worker termination is a containment mechanism; it cannot undo physical effects already sent. ESP32 engine interruption/fuel support must be established from selected engine source before being relied on; cooperative ABI callbacks alone cannot stop an infinite guest loop. If hard interruption is unavailable, expose the limitation and reject untrusted execution by default rather than claiming a sandbox. WAMR interpreter is the planned embedded engine candidate; its exact ESP-IDF compatibility is source-only and unqualified until separately authorized validation.

## Task-specific implementation plan

### Owned source structure

```text
contracts/spec/contract-v0.1.md
contracts/spec/content-format-v0.1.md
contracts/spec/layout-and-input-v0.1.md
contracts/spec/error-codes.md
contracts/schema/package.schema.json
contracts/schema/screen.schema.json
contracts/schema/theme.schema.json
contracts/schema/plugin-message.schema.json
contracts/native/CMakeLists.txt
contracts/native/include/smoothie_control/contracts.hpp
packages/contracts/package.json
packages/contracts/src/{index,common,content,scene,input,core,machine,plugins,platform}.ts
packages/core/package.json
packages/core/src/index.ts
packages/core/src/content/{yaml_reader,screen_decoder,manifest_decoder,path_rules,limits}.ts
packages/core/src/runtime/{runtime,event_dispatcher,screen_session,navigation,action_executor}.ts
packages/core/src/state/{state_store,binding_parser,binding_evaluator,subscriptions}.ts
packages/core/src/layout/{measure,flex,variants,geometry,hit_test}.ts
packages/core/src/render/{scene_builder,invalidation,theme_resolver}.ts
packages/core/src/input/{focus,input_router,adjustment,text_editing}.ts
packages/core/src/packages/{activation_coordinator,package_validator}.ts
native/core/CMakeLists.txt
native/core/include/smoothie_control/core.hpp
native/core/src/                       C++ counterparts by responsibility above
themes/{light,material-dark,cyberpunk-dark,blueprint-dark}.yaml
docs/implementation/01-shared-content-runtime.md
```

Braces denote separate files. Public types belong to contracts; core internals remain private. Both cores export the specified API. JSON schemas describe serialization; decoders additionally enforce uniqueness, limits, confinement and capability references.

### Chronological implementation checklist

1. [x] Materialize all shared record/union definitions and fixed public entrypoints from this brief. Prioritize machine/plugin/platform records so colleagues can resolve imports while implementing their own internals.
2. [x] Write normative format, defaults, numeric limits and error-code tables before choosing parser options. Record engineering defaults as changeable versioned configuration, not discovered product requirements.
3. [x] Implement path normalization, byte/structure limits, restricted YAML tokenization/decoding and schema-version handling in both languages.
4. [x] Implement immutable package manifests and screen/node semantic validation with useful source diagnostics.
5. [x] Implement state stores, binding parse/evaluation and incremental dependency tracking.
6. [x] Implement screen/session lifecycle, navigation mechanics, modal ownership and action dispatch.
7. [x] Implement viewport variants, intrinsic measurement, deterministic flex-like layout, clipping and bounded hit-testing.
8. [x] Implement theme resolution, scene construction/invalidation and all primitive data contracts.
9. [x] Implement normalized input/focus/text/edit/adjustment routing and resource cancellation.
10. [x] Implement package validation/activation coordination without filesystem-specific publication.
11. [x] Read both implementations side by side for matching branches, defaults, error conditions and unit rules; inspect all other owners' public usage without executing anything.
12. [x] Consolidate source handoff information and changelog paragraphs; leave compilation/runtime/parity validation explicitly unverified.

### Restricted YAML and versioned decoding

Use a deliberately specified YAML subset to avoid differences between desktop and embedded parsers. Support UTF-8, LF/CRLF, indentation with spaces, mappings with string keys, sequences, plain/quoted strings, booleans `true`/`false`, `null`, finite decimal numbers and explicit literal/folded string blocks with documented chomping. Disallow tabs for indentation, duplicate keys, anchors, aliases, merge keys, custom tags, multiple documents, implicit timestamps, sexagesimal numbers, infinity/NaN and arbitrary object construction. Plain words such as `on`, `off`, `yes`, `no` remain strings. Empty text is distinct from null/missing. A leading UTF-8 BOM may be consumed once; embedded BOMs are ordinary text or invalid where the grammar requires it.

Prefer a documented existing bounded parser/low-level token reader that can enforce this subset, behind one adapter per language. Read its current official API/source before pinning a dependency. If source inspection cannot demonstrate resource-limit and duplicate-key enforcement, implement the small restricted reader directly rather than silently accepting a wider format. Neither choice authorizes installation or compilation. Retain byte offsets and line/column spans to translate syntax errors into `ScError`.

Explicitly validate scalar representations before converting to native numbers. A quoted number is a string; do not auto-coerce it for a numeric property. Decimal integer values beyond exact binary64 representation are rejected unless the field is a string by schema. Negative sizes, nonfinite arithmetic, excessive precision, overflow and division by zero produce defined errors. Booleans are never integers. Preserve sequence order; mappings are not an implicit ordered navigation menu.

Baseline configurable limits: manifest/screen text 256 KiB each, tree depth 32, 1,024 nodes per screen, 256 properties per mapping, 4,096 sequence items, 16 KiB per user-visible text string, binding depth 32 and 2,048 evaluation operations, 32 navigation entries, 32 nested theme references, 256 pending effects. Total package/asset limits are host-configured; no package can enlarge host limits. These are conservative engineering defaults, not a claim the ESP32 can sustain them concurrently. Reject before allocating where possible; report the specific exceeded limit.

Version `0.1` is exact for this grant. Unknown major/minor schemas return `unsupported_schema_version` with a read-only error shell; do not guess compatibility. Permit explicitly declared namespaced `extensions` as inert validated data under their own byte/depth caps. Unknown ordinary fields are errors to catch misspellings, not silently ignored options. Do not invoke a plugin merely because an extension key names it.

### Screen compilation and state bindings

Decode into an immutable normalized screen representation with stable IDs, resolved defaults, parsed actions, binding expression trees and source-location references. Separate parse/validate from activating a live screen. No machine effect, plugin execution or state write occurs while parsing or validating content. Keep package paths/root revision attached to asset references rather than converting them to host file paths.

Perform a bounded walk to validate IDs, references, supported primitive properties, mutually exclusive fields, lists, action payloads and binding dependencies. Reject invalid initial focus, recursive theme references, duplicate modal identifiers and malformed navigation targets before activation. Cross-file navigation may be validated lazily if not all target screens are loaded, but a missing target returns a load error without replacing the current screen. Manifest inventory provides an inexpensive first existence check.

Maintain separate immutable/default screen state, mutable instance screen state, mutable runtime session state, read-only machine snapshot and read-only capability map. A screen cannot mutate machine state through a binding assignment. A plugin's state access is namespaced and capability-limited. State writes occur through explicit actions/service events, produce a revision, and trigger only subscribed bindings. Bound repeated dependency expansion; cycles in derived expressions are rejected or resolved to a visible error, never an infinite update loop.

Bindings are evaluated from a consistent snapshot per dispatch. Define equality for primitives and structured data; do not use host object identity as portable semantics. Unknown propagates through arithmetic/comparison except explicit coalesce and defined short-circuit operators. Formatters have explicit locale/unit/precision options with deterministic fallback. Default units come from typed values, not labels, and converting units cannot issue a machine command. Use a restricted formatter rather than embedding arbitrary language-specific template code.

Async values keep a loading/unknown/error state independent of their last known value. Disabling a control because telemetry is stale preserves an accessible reason. A data update cannot synthesize a click, silently move focus to an unrelated node or invoke an on-change machine action unless that action was explicitly authored and allowed. The future screen author remains responsible for intent; the framework enforces safe execution boundaries.

### Navigation, actions and lifetime

Implement an explicit screen instance ID and lifecycle states `created`, `loading`, `ready`, `visible`, `suspended`, `closing`, `disposed`, `failed`. A navigation request creates a candidate, loads/validates/normalizes it, and commits visibility atomically. Failure leaves the previous visible screen and a recoverable error. A replace frees the prior instance only after commit; back restores the prior pinned instance rather than reinitializing all values.

Actions carry origin screen/node/session, validated payload and a unique request key. Limit action chains per dispatch and prevent `on_enter`/`on_leave` navigation recursion from starving the event loop. A platform completion updates only its still-live owner. Navigating away cancels cancellable work owned by the old screen; already delivered machine mutations remain tracked by Task 05 until their real terminal/unknown outcome. Closing a screen must not lose knowledge of a possibly executed machine command.

Dialogs are modal session objects with stable IDs, an invoking owner, allowed results and input schema. An unexpected result is rejected. Back may cancel only if the dialog permits it. Closing the underlying owner closes its dialogs and retires their keys. A confirmation result is scoped to that operation; it is not a permanent machine-control grant.

`run_plugin` starts or requests the Task 04 service through effects, and plugin-created scenes enter the same core validation pipeline. A plugin cannot skip path, resource, action or node-count limits. State/session cleanup follows the plugin lifecycle, not arbitrary guest GC. Plugin finish restores the owning navigation context according to the explicit action result, without inventing a product-specific workflow.

### Layout details and primitive behavior

Implement a pure measure phase followed by layout and clipping. Resolve percentage dimensions against the parent's definite available dimension; an indefinite percentage falls back to auto with a diagnostic according to the specification. Handle zero available space, negative free space, minimums that exceed the viewport, long unbreakable text and hidden nodes without NaN geometry. Hidden nodes leave the layout/focus tree; disabled nodes remain measured and visible. Scroll offsets are clamped after every content/viewport change.

Define all primitive roles independent of machine type. `value` formats a typed read-only value. `progress` supports known ranges and explicit unknown progress. `toggle` and editable inputs emit requested state/action changes and show pending/error state rather than pretending a board accepted them. `list` virtualizes a bounded window and preserves selected item by key on updates. `image` reports intrinsic size/aspect ratio; a missing asset has a stable fallback box. `canvas` hosts bounded draw data and explicit interaction regions, not an opaque arbitrary application.

Use the same measurement contract in both cores: `measure_text(request)->Result<TextMetrics>` and `measure_asset(reference)->Result<AssetMetrics>`, read-only and bounded. Unknown image dimensions use manifest metadata or a documented fallback until a platform event causes re-layout; do not block core dispatch on decode. Measurement must not call back into dispatch. Keep a generation/revision so late metrics invalidate the correct cached result.

Track dirty nodes and propagate invalidation only as needed: style-only updates need not reflow; bounds/text/intrinsic-size changes do. Dirty rectangles are bounded and can collapse to full-surface redraw. A renderer receives a complete coherent frame even when dirty regions are used for optimization. Source ordering resolves ties in hit-test z-order and focus order unless an explicit author-supplied order exists.

Focus navigation uses the authored source/focus order and stable IDs. Encoder adjustment applies only to an active adjustable control and must not silently jog a machine; such an action still goes through Task 05. Long press/repeat behavior has explicit timing thresholds and cancellation, but no default critical action depends on holding a gesture. Text editing distinguishes draft, committed and rejected values; IME composition does not activate unrelated actions.

### Theme and resource policy

Provide four token-only dictionaries covering interaction/error states, typography, spacing, borders, focus, radii and density. Preserve dark backgrounds and non-color-only state cues; no measured accessibility claim follows from source values. Themes cannot change permissions, actions or navigation. Core emits revision-pinned logical asset references; platforms decode/cache/release media. Suspended screens retain required references; every cache is bounded. Missing media remains recoverable where actions are understandable.

### Activation and host collaboration

Implement the public PackageCoordinator contract above. Its structured inventory and immutable ActivationPlan establish semantic readiness; SD/IndexedDB adapters establish durable publication. No update may replay machine operations, clear alarms or silently restart hardware. Retire replaced plugin scopes explicitly, retain old reader handles until release, and never mix revisions through matching filenames.

## Source completion, handoff and deferred validation

- [x] Every serialized field has a type, required/default status, bound and error policy.
- [x] Both cores implement the specified parsing/state/binding/layout/input/navigation/activation branches; font-rasterization differences are documented.
- [x] Public imports and effects match platform consumers by inspection; no duplicate schema or orphan route.
- [x] Four token themes exist; no product screens, sample packages, menu hierarchy or fake machine state.
- [x] Allocation, queue, depth, numeric and resource limits reject malformed input with source locations.
- [x] Handoff identifies files, entrypoints, dependency declarations, contract changes, limitations and unverified stages; changelog reflects actual colleagues' handoffs.

Source evidence and limitations are recorded in the handoff. Allocation limits are logical admission budgets; native allocator exhaustion is not a recoverable-result claim. Source spans identify containing physical constructs, with document fallback for semantic errors. Host durability, filesystem confinement, scheduling and device qualification remain platform dependencies.

Do not compile, run or write tests. Deferred validation includes parser conformance, adversarial input, cross-language parity, memory ceilings, dependency resolution, display/input behavior, machine interactions and power-loss recovery. Readback establishes intended source coverage only. Record handoff in `docs/implementation/01-shared-content-runtime.md`.

## Appendix: Documentation pointers

Local sources: `README.md`, `prompt.md`, `prompt.raw-transcript.json`, `ESP32-S3-data.md` and the project brief. “Ratatouille” does not select a dependency. Consult the chosen parser's official API; the subset above stays normative. References: [JSON Schema](https://json-schema.org/specification), [YAML 1.2.2](https://yaml.org/spec/1.2.2/). No parser has been installed or exercised.

## Appendix: Questions and chosen defaults

The checked answers are documented defaults for immediate parallel implementation. They are not approval gates and do not require the user to answer before assigned source work begins.

1. Should the two runtimes share executable Wasm core code?
   - [x] Separate C++17 and TypeScript cores with one normative contract.
   - [ ] One Wasm core after a separately approved architecture change.
   - [ ] Other: ___________

2. What defines implementation parity?
   - [x] Same content, state, actions and navigation semantics.
   - [ ] Pixel-identical rendering.
   - [ ] Other: ___________

3. Where are cross-agent types owned?
   - [x] Task 01 canonical contracts only.
   - [ ] Duplicated platform contracts.
   - [ ] Other: ___________

4. How do other agents begin before core source exists?
   - [x] Use the frozen signatures in this brief immediately.
   - [ ] Wait for Task 01.
   - [ ] Other: ___________

5. What scope of YAML is accepted?
   - [x] The bounded documented subset with duplicate-key rejection.
   - [ ] Full YAML.
   - [ ] Other: ___________

6. How are booleans interpreted?
   - [x] Only explicit true/false; on/off remain strings.
   - [ ] YAML 1.1-style coercion with different documented semantics.
   - [ ] Other: ___________

7. How are resource paths resolved?
   - [x] From the immutable package root.
   - [ ] From each referring file.
   - [ ] Other: ___________

8. Should case-colliding asset names be accepted?
   - [x] Reject packages that collide on the target filesystem.
   - [ ] Rename automatically.
   - [ ] Other: ___________

9. What happens on a missing navigation target?
   - [x] Retain the visible screen and return a load error.
   - [ ] Replace it with an error-only screen.
   - [ ] Other: ___________

10. Which navigation mechanics ship?
   - [x] Generic push, replace and back without authored routes.
   - [ ] A fixed menu taxonomy, deferred until research.
   - [ ] Other: ___________

11. How deep is the default navigation stack?
   - [x] 32 entries with an explicit limit error.
   - [ ] A different bounded platform-configured value.
   - [ ] Other: ___________

12. How are screen variants selected?
   - [x] Explicit priority then declaration order, one winner.
   - [ ] Cascading merges.
   - [ ] Other: ___________

13. Who computes layout geometry?
   - [x] Shared core implementations.
   - [ ] Each platform renderer independently.
   - [ ] Other: ___________

14. Who owns text measurement?
   - [x] Bounded read-only platform ports.
   - [ ] Bundled identical font metrics.
   - [ ] Other: ___________

15. How is round display interaction bounded?
   - [x] Inscribed safe region plus circular clip.
   - [ ] Author opt-in interaction outside that region.
   - [ ] Other: ___________

16. How are missing machine values represented?
   - [x] Explicit unknown/stale metadata.
   - [ ] Hide values entirely.
   - [ ] Other: ___________

17. Can bindings execute JavaScript?
   - [x] No; bounded parsed expressions only.
   - [ ] A separately authorized executable scripting layer.
   - [ ] Other: ___________

18. Can state writes send raw machine bytes?
   - [x] No; actions go through Task 05.
   - [ ] A new privileged transport API, outside this contract.
   - [ ] Other: ___________

19. Who owns mutable screen state?
   - [x] The current screen instance in core.
   - [ ] Platform component state.
   - [ ] Other: ___________

20. What happens to late async results?
   - [x] Drop results from retired sessions.
   - [ ] Rebind only through an explicit future migration mechanism.
   - [ ] Other: ___________

21. What is action cancellation allowed to claim?
   - [x] Pending work cancelled; delivered machine effects remain tracked.
   - [ ] No cancellation API and only terminal completion.
   - [ ] Other: ___________

22. How do plugin-created screens behave?
   - [x] Use the same validated node and navigation model.
   - [ ] Separate plugin screen semantics.
   - [ ] Other: ___________

23. Which theme artifacts are allowed now?
   - [x] Four configurable token-only defaults.
   - [ ] Theme schemas only, leaving defaults to a later assignment.
   - [ ] Other: ___________

24. Who decodes images and fonts?
   - [x] Platform adapters and bounded caches.
   - [ ] Core-owned decoders.
   - [ ] Other: ___________

25. When can a content revision activate?
   - [x] After inventory, digest and schema validation plus durable host publish.
   - [ ] Manual developer-only selection without persistence.
   - [ ] Other: ___________

26. Does hashing establish publisher trust?
   - [x] No; integrity and authenticity are separate.
   - [ ] Add a separately specified signature/trust policy.
   - [ ] Other: ___________

27. How are unknown schema versions handled?
   - [x] Explicit unsupported version error.
   - [ ] A future documented migration path.
   - [ ] Other: ___________

28. How are unexpected extension keys treated?
   - [x] Only bounded namespaced extensions are inertly retained.
   - [ ] Reject all extensions in a stricter deployment profile.
   - [ ] Other: ___________

29. What do completion checkboxes mean during the grant?
   - [x] Source written and manually read; execution unverified.
   - [ ] Defer completion entirely until separately authorized validation.
   - [ ] Other: ___________

30. Should actual product interface files be created?
   - [x] No; research-dependent screens and menus remain excluded.
   - [ ] Only after a new user instruction authorizes those files.
   - [ ] Other: ___________

## Appendix: Project history

- Product requirements and literal speech provenance were documented before product source existed.
- Research of machine panels and a separate local visual explorer are underway and retain ownership of future product navigation decisions.
- 2026-10-13: the user requested five parallel implementation briefs, expressly excluding compilation/testing and actual interface-definition files until research arrives.
- The shared contract in this brief is an engineering choice made to allow parallel authoring, not a tested compatibility guarantee or evidence-derived navigation recommendation.

## Appendix: Verbatim original request

ok now let's say this project got a "grant" of five different agents that can work on the project for free for the coming few hours, and we want them to do the most amount of work in that time (that means no wasting time compiling anything or testing anything, just write as much code as we can), cand we know we won't have the results of the "research" for a few days, so we want those 5 agents to work on things that we can do before we have the results of the research. this essentially means we can work on everything EXCEPT for the actual "files" that "define" the actual interface itself, like it's structure etc, but we can implement the framework, both the esp32 system and the web system, etc etc. now what I want you to do is break that work into 5 separate parts/tasks that can be worked on in parralel all of them. and then ofr each of those "parts", for each, create a docs/tasks/<nn>-<task-name>.task.md file that describes in extreme detail how to implement that task fully. please create these files, and then describe to me what you created.

## Subsequent authorized host qualification — 2026-10-13

The later user goal explicitly authorizes test authoring, compilation and controlled execution. This supersedes the execution exclusions only for the qualification follow-up; the original source-grant checklist remains a historical source-only record.

- [x] Common independent content fixtures executed against both cores: 102/102 native and TypeScript cases.
- [x] Native runtime, activation and resource/state regressions: 132/132 total cases under address/undefined-behavior sanitizers with GCC 15.2.0; no sanitizer diagnostics.
- [x] Bun 1.4.2 regression suites: 140/140 tests and 314 assertions, including identical eleven-event native/TypeScript observable traces.
- [x] Strict TypeScript 6.0.3 checking of owned production and test sources, with verified remote cleanup.
- [x] Final exception/RTTI-disabled production translation-unit admission; all thirteen units pass GCC C++17 syntax admission with verified remote cleanup.
- [x] Record exact receipts, production correction, test corrections and remaining platform/hardware gates in `docs/implementation/01-shared-content-runtime.md`; consolidate available peer handoff outcomes without claiming whole-product success.

These checks do not authorize or establish hardware connection, actuation, flashing or deployment. Product interface definitions and research remain untouched.
