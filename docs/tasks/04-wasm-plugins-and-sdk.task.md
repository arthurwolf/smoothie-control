# Task 04 — General-purpose Wasm plugin hosts and guest SDKs

Status: source completion checklist satisfied on 2026-10-13. Source written and inspected; not compiled, type-checked, tested, executed or hardware-qualified. Platform/toolchain/runtime qualification remains deferred.

## Objective and authorized result

Write the production source for one general-purpose WebAssembly plugin system, with a browser Worker host and an ESP32 host using the
WAMR interpreter candidate. A plugin can present themed interface primitives, create temporary screens, request navigation and user
input, inspect permitted state, request authorized machine operations, read permitted package assets and request sounds. Both hosts
implement one versioned ABI and the same observable request, event, capability and lifecycle semantics.

Deliver production handlers and integration interfaces for the frozen Task 01 contract. The other four agents work simultaneously;
missing source during parallel work does not justify waiting, placeholder success or duplicate modules.

The user's grant is source-only. Do not compile, build, install packages, run or write tests, execute type checking or linting, launch
a server or simulator, run a guest, flash a device, deploy software or operate a machine. Do not execute downloaded code. Source
inspection and official documentation reading are permitted. Every handoff must state that compiled behavior, runtime behavior,
physical containment and hardware compatibility remain unverified.

Do not create product YAML screens, screen packages, dashboards, menus or navigation designs. Research owns that content. Implement
generic mechanisms and SDKs without authoring an interface.

This session creates documentation only. When assigned, the newer grant supersedes older research-first sequencing. It grants no
research launch, Git mutation/remote command, publication, paid inference, purchase, account change, external message or machine
actuation.

## Read first, without expanding scope

Read `README.md`, `CLAUDE.md`, the applicable project/global instructions and `docs/tasks/01-shared-content-runtime.task.md`. Task 01's
frozen shared contract is normative for this task. Consult the literal requirement in `prompt.md` when a requirement appears ambiguous;
preserve the distinction between the browser runtime being TypeScript and a guest language being compiled to Wasm.

Read Tasks 02, 03 and 05 at their composition/plugin/machine boundaries. “Ratatouille” remains literal ambiguous wording, possibly a
Ratatui-like analogy; it selects no crate or second UI model.

Inspect official source for the exact WAMR version and ESP-IDF configuration selected. Source inspection does not establish build
compatibility, memory fit or interruption behavior; record those unknowns.

## Exclusive ownership and simultaneous integration

Own only the production trees `packages/plugins/**`, `native/plugins/**` and `sdk/**`. Own this task's checklist/history and
`docs/implementation/04-wasm-plugins.md` when implementation begins. Preserve concurrent work; read a file immediately before changing
it, and never revert another agent's edits.

| Area | Owner and contract |
|---|---|
| Shared records, screens, actions, paths, limits and error primitives | Task 01, `contracts/**` and `packages/contracts/**`; propose additions to that owner rather than creating parallel definitions |
| Browser package | This task, `@smoothie-control/plugins`, public `src/index.ts` |
| Native component | This task, `sc_plugins`, public `<smoothie_control/plugins.hpp>` |
| Browser composition, content storage, dialogs, sound and physical I/O | Task 03; no plugin code obtains Web Serial, fetches a board or opens a permission prompt directly |
| Firmware composition, SD, display, sound and physical I/O | Task 02; no plugin code drives UART, GPIO, network sockets or board peripherals |
| Machine policy, command encoding, delivery and telemetry | Task 05; every plugin machine operation passes through its service |
| Core navigation, layout, focus, bindings and scene construction | Task 01; a plugin-created screen is a canonical screen, never a second UI language |

Own local manifests only. Task 03 owns root Bun/TypeScript configuration; Task 02 registers `native/plugins` in firmware CMake. Do not
edit their manifests, fabricate lockfiles or generate compiled artifacts.

Create `packages/plugins/package.json` and `native/plugins/CMakeLists.txt` with the fixed names and explicit dependencies. Keep WAMR
registration/configuration confined to the native component. Export `create_plugin_service(config: PluginConfig):
Result<PluginService>` from the TypeScript entrypoint and the matching `Result<std::unique_ptr<PluginService>>` factory in namespace
`smoothie_control` from the native header.

Each `PluginService` exposes serial `dispatch(PluginEvent) -> Result<PluginEffect[]>` and `dispose() -> void`. It owns logical plugin
state; engine adapters own execution instances. Async completions reenter the serialized service. Neither adapter may call core or
machine state directly or recursively dispatch while a guest export is running.

Tasks 02/03 integrate firmware/browser source. Supply exact wiring instructions and a changelog paragraph; Task 01 consolidates the
root changelog. No sixth integration agent is assumed.

## Production file map

Use this responsibility map; splitting a large module further inside an owned directory is allowed when the public entrypoints remain
fixed.

| Path | Responsibility |
|---|---|
| `packages/plugins/src/index.ts` | Public exports and service factory; no automatic worker creation at import time |
| `packages/plugins/src/service.ts` | Serialized lifecycle, request bookkeeping, event queues and cross-service effects |
| `packages/plugins/src/abi/codec.ts` | Strict envelope decoding/encoding and operation/result validation |
| `packages/plugins/src/abi/memory.ts` | Current-memory bounds checks, copies and allocation/free guards |
| `packages/plugins/src/abi/errors.ts` | Stable ABI status mapping to canonical errors |
| `packages/plugins/src/policy.ts` | Capability intersection, per-operation checks and revocation handling |
| `packages/plugins/src/limits.ts` | Validated budgets, overflow accounting and bounded work |
| `packages/plugins/src/browser/worker_host.ts` | Main-thread Worker ownership, generation matching, deadlines and termination |
| `packages/plugins/src/browser/worker_protocol.ts` | Typed messages with runtime validation and transferable ownership |
| `packages/plugins/src/browser/worker_entry.ts` | Worker bootstrap, Wasm loading, import binding and sequential export execution |
| `packages/plugins/src/scene_bridge.ts` | Canonical screen/action checks and immutable scene effects |
| `native/plugins/include/smoothie_control/plugins.hpp` | Stable native API, lifetime rules and opaque implementation ownership |
| `native/plugins/src/service.cpp` | Native counterpart of service state and effects |
| `native/plugins/src/abi_codec.cpp` | Bounded JSON envelope codec and operation validation |
| `native/plugins/src/abi_memory.cpp` | Checked guest ranges and owned copies |
| `native/plugins/src/capability_policy.cpp` | Native policy counterpart |
| `native/plugins/src/wamr_engine.cpp` | WAMR-specific module, instance, execution environment and native-import handling |
| `native/plugins/src/wamr_imports.cpp` | Only the four ABI imports and their validated forwarding |
| `native/plugins/src/scene_bridge.cpp` | Canonical scene forwarding and lifecycle cleanup |
| `sdk/abi-v1.md` | Guest wire reference, ownership, errors, limits and source-only support status |
| `sdk/c/include/smoothie_control_plugin.h` | C guest declarations, records and operation entrypoints |
| `sdk/c/src/` | Bounded C codec, SDK queue/callback helpers and allocation contract |
| `sdk/cpp/include/` | Thin C++ convenience layer over the same C ABI, without exceptions/RTTI requirements |
| `sdk/rust/` | Rust guest bindings, owned error/result types and `no_std`-compatible core where practical |
| `sdk/assemblyscript/` | AssemblyScript guest bindings with explicit exported allocator and UTF-8 conversion |
| `sdk/README.md` | Authoring support matrix, source-only build configuration documentation and known restrictions |

Use C++17 and TypeScript for the hosts. Reference reviewed dependency versions; add no generated `.wasm`, vendor source copies or demo
screen packages.

## ABI v1: exact imports, exports and compatibility

Materialize Task 01’s frozen ABI in `sdk/abi-v1.md` and both hosts. No host pointers, JS object imports or native-only protocol may
bypass it.

Use namespace `smoothie_control_v1`, wasm32, little-endian memory and UTF-8 JSON. Reject shared memory, threads, memory64, multiple
memories, dynamic linking, sockets/filesystem syscalls and unsupported imports before initialization.

| Guest imports | Meaning |
|---|---|
| `host_request(ptr:u32,len:u32)->i32` | Copy and validate one request; return its positive accepted ID or a negative error |
| `host_read_event(ptr:u32,capacity:u32)->i32` | Pull one event, or inspect its byte length without dequeueing |
| `host_log(level:u32,ptr:u32,len:u32)->i32` | Submit bounded structured diagnostic text; never a command channel |
| `host_now_ms()->f64` | Return the monotonic host time described by the canonical contract |

| Guest exports | Meaning |
|---|---|
| `sc_abi_version()->i32` | Return exactly `1` |
| `sc_alloc(size:u32)->u32` | Allocate a writable guest span; zero means failure |
| `sc_free(ptr:u32,size:u32)` | Release the exact corresponding host-to-guest allocation |
| `sc_init(ptr:u32,len:u32)->i32` | Receive one validated initialization envelope |
| `sc_on_event(ptr:u32,len:u32)->i32` | Receive one push event, or the documented pull wake-up |
| `sc_shutdown()->i32` | Perform bounded cooperative shutdown; resource release must not depend on its success |

Validate exact export signatures and memory named `memory`; reject unexpected imports before any guest call. Initialization errors
leave no scene, subscriptions or machine requests.

For `sc_init`, `sc_on_event` and `sc_shutdown`, return `0` means accepted, a negative value is a guest error, and a positive status is
invalid. The version and allocator exports keep their separate return contracts. Trap and ABI errors are separate: preserve the
original engine diagnostic in bounded non-secret details while returning a stable canonical category. Never expose raw host addresses.

Serialize allocate/copy/export/free as one engine operation. Reacquire and validate memory after every guest call that could grow it;
never retain stale typed-array views or unchecked WAMR addresses.

Use checked range arithmetic: `ptr <= memory_length` and `len <= memory_length - ptr`, with wasm32 range checks before conversion to
host sizes. A zero-length span does not validate an otherwise invalid pointer, except the explicitly defined `(0,0)` probe/wake-up
operations. Decode UTF-8 strictly; replacement characters must not silently repair malformed envelopes.

Guest-to-host requests copy bytes before the import returns. Host-to-guest event buffers remain guest-owned allocations only for the
duration of the export call and are freed afterward. SDK authors must copy values they retain. An accepted request does not retain a
guest pointer, host pointer or JS object reference.

## Request identity, envelopes and event delivery

Guest requests have the envelope `{abi_version:1, request_id:0, operation, payload}`. Zero requests host allocation; positive IDs in a
submitted request are rejected in v1. The host allocates and returns `1..2147483647` after syntax, locally known capability and local queue checks
pass; external authoritative admission may still deny asynchronously. Preserve the returned ID in the SDK until its one terminal response arrives.

Request IDs are local to a plugin session and mapped to canonical `RequestKey` plus instance identity. Guests cannot choose host
session IDs. Never reuse outstanding IDs; exhaustion requires an explicit fresh session.

A response carries `{abi_version:1, request_id, ok, result}` or `{abi_version:1, request_id, ok:false, error}`. Include a typed event
envelope for unsolicited events with `request_id:0`, `event`, `payload` and host sequence. Shared event payloads reuse canonical input,
machine snapshot, scene and lifecycle records. A response cannot be both successful and erroneous.

Match JSON spelling, finite-number checks, nesting and duplicate-key rejection across hosts. Reject unknown operations/fields except
declared extensions. Deterministic diagnostic serialization must not make property order semantic.

Select exactly one event delivery mode in initialization: `push` or `pull`. Push is the default. Push removes the queue head only when
it is assigned to a pending `sc_on_event` call; completion or trap retires that delivery once, without retrying application effects. It
passes a nonempty JSON envelope in an allocated guest buffer.

In pull mode, the host schedules `sc_on_event(0,0)` solely as a wake-up. The SDK drains `host_read_event` within the configured
event/work budget and returns; that zero-byte wake-up is not a second application event. Coalesce wake-ups while one is queued or
running. Do not spin until external I/O completes, and do not recursively wake a guest during an import.

`host_read_event(0,0)` returns the next encoded event length, or `0` when empty, without dequeueing. A nonzero valid buffer consumes
exactly one complete event on success. Insufficient capacity returns `-2` and preserves the queue head. Push-mode calls may inspect the
next length for diagnostics but cannot consume application events; return the documented invalid-state error for a consume attempt.

Keep application event ordering FIFO per instance. Prioritize host shutdown/revocation state outside the guest application queue so
queue saturation cannot defeat disposal. Coalesce only explicitly replaceable telemetry updates; never coalesce request completion,
user submission, input activation, permission changes or terminal lifecycle events.

Host policy denial at import time returns a negative ABI status and does not allocate a request ID. Failure after acceptance produces
exactly one terminal response for that ID. A guest may receive a pending acknowledgement event only when the operation schema
explicitly defines one; it never substitutes for the terminal response.

## Stable immediate ABI status codes

Keep these codes consistent across every SDK and engine adapter. Map detailed reasons to canonical errors in logs and terminal
envelopes; do not introduce engine-specific positive success codes.

| Code | Stable meaning |
|---|---|
| `-1` | Invalid pointer, length, encoding or envelope |
| `-2` | Output buffer too small; queued event remains available |
| `-3` | Unsupported ABI version, operation, feature or import |
| `-4` | Capability or policy denied |
| `-5` | Resource/queue budget exhausted |
| `-6` | Invalid lifecycle state or wrong event-delivery mode |
| `-7` | Request identity exhausted or invalid |
| `-8` | Instance disposed, stopped or generation retired |
| `-9` | Host adapter unavailable or operation cannot currently be scheduled |
| `-10` | Internal host failure translated at a guarded boundary |

Expose stable errors and bounded diagnostic text. Unknown negative codes remain errors; logging cannot replace the original failure.
Never throw across C/native public boundaries.

## General-purpose operations and ownership boundaries

Implement all ten frozen operations using canonical types. Validate payload, capability, lifecycle and budgets before emitting a typed
effect to its owning service.

| Operation | Required behavior and owner |
|---|---|
| `scene.present` | Validate a complete canonical `ScreenDefinition`, node count and asset references; emit `scene_changed`; core owns layout/focus/rendering |
| `navigation.request` | Accept canonical navigate/back intent or request presentation of the plugin's scoped view; core applies its stack semantics and policy |
| `dialog.open` | Request a canonical bounded dialog; platform/core owns modality, accessibility and actual user interaction |
| `dialog.close` | Close only a dialog owned by this plugin session unless an explicit capability says otherwise |
| `state.get` | Read permitted namespaced plugin/session state or an explicitly exposed read-only canonical snapshot |
| `state.set` | Set validated values only in the permitted plugin/session namespace; never mutate raw machine state |
| `machine.request` | Forward validated `MachineIntent` with host-derived origin; platform attaches the host-only grant before Task 05 |
| `sound.play` | Forward a bounded sound/tone request through platform policy and global user sound preferences |
| `asset.read` | Read bounded portions of immutable package assets through platform content effects and canonical root-relative paths |
| `lifecycle.finish` | Settle the plugin's parent request once, release its temporary view/resources and enter terminal lifecycle |

Subscriptions/cancellation use canonical `PluginRequest` events and documented payload options, not undeclared imports. Propose missing
records to Task 01 and continue independent source work.

`scene.present` replaces the plugin's whole scoped scene revision atomically after validation. Never mutate the visible scene while
decoding a partial request. Keep the previous valid revision on an invalid submission. Use canonical canvas draw primitives for custom
graphics; no direct LVGL object, DOM element, CSS string, font pointer or framebuffer access crosses the ABI.

Scope unique scene node IDs by instance/session. Core owns focus, modality, hit-testing and navigation. Deliver input only after core
routing and reject stale scene revisions so replacement screens cannot receive old actions.

Use bounded monotonic handles with internal generation and ownership checks. Disposed/foreign handles return typed errors; do not reuse
them while old callbacks can arrive.

`state.get` and `state.set` use a plugin namespace derived by the host from package ID and plugin ID. A plugin cannot supply its own
security namespace. State is session-scoped by default. Durable user data and persistence remain a platform/core concern; v1 does not
silently create a second plugin database or arbitrary filesystem writer.

`machine.request` accepts MachineIntent only; the platform creates host-only MachineRequest{key,intent,origin,grant_ref} and injects AuthorizationPort into Task 05. Reject guest-supplied authority fields. It never accepts guest-supplied authorization evidence as trusted. Reconstruct origin, plugin identity, current grant
and request correlation in the host. Pass the operation to the machine service even after plugin capability admission; machine-profile
capabilities, stale telemetry, transport restrictions and policy can still reject it. Privileged console access is separately denied
unless explicitly granted.

An accepted machine request can outlive the guest's interest if bytes were already delivered. Stopping a plugin cancels unsent requests
when the owner confirms cancellation and detaches late results safely. It does not imply reversal, motion stop or rollback. Preserve
`DeliveryState`, especially `outcome_unknown`, rather than converting termination into success or safe idle.

`asset.read` accepts normalized manifest-listed package paths, offset, maximum byte count and `encoding:"utf8"|"bytes"`. For ABI v1 only,
a binary chunk is an explicit bounded JSON integer array with elements 0..255, at most 1024 bytes; text reads return strict UTF-8 with
explicit byte offsets and incomplete-boundary handling. Platform storage and Worker transfers continue using real byte buffers.

The bounded integer-array representation is a deliberate exception at this JSON-only guest ABI, not a default platform byte encoding.
Large files require separate bounded reads and backpressure. Scene images reference package paths directly so routine rendering does
not copy pixels through JSON. No remote URL, traversal, unlisted file, host path or writable asset handle is accepted.

`sound.play` respects duration/volume limits and sound-disabled preferences; unsupported hardware returns unsupported. Completion
describes the platform outcome, not guaranteed audible output.

## Capability policy and machine safety

Represent capabilities as a small typed registry with structured operation scope. Initial capability families cover scene presentation,
navigation, dialogs, plugin state, package assets, sound, machine observation and machine mutation. Separate machine mutation classes
such as movement, homing, job control, output control and privileged console; do not collapse them into “machine access.”

Effective capabilities are the intersection of manifest declaration, host policy, current user/platform authorization, selected machine
profile and active session state. Declaring a permission in YAML grants nothing on its own. The browser and firmware may expose
different available capabilities, but the denial reason and meaning remain equivalent.

An initialization snapshot tells the guest its effective capabilities and limits. A later revocation takes effect before any newly
queued host operation. Recheck at dispatch/use time because a grant, machine connection or package revision can change after parsing.
Deliver a typed capability-change event where the instance is still runnable; cleanup does not wait for guest cooperation.

Platforms own permission dialogs. Do not reprompt every denied call; preserve denied, unavailable and permission-required outcomes for
framework explanation.

Execute only manifest-listed bytes from the pinned revision. A matching SHA-256 proves manifest integrity, not trusted authorship;
trust classification remains explicit.

No allow-all default, raw G-code bypass, arbitrary fetch/filesystem/process access or direct hardware access. Bundled guests still
require machine authorization.

## Lifecycle and resource ledger

Implement explicit states `unloaded`, `loading`, `validated`, `initializing`, `running`, `stopping`, `stopped`, `failed`, `disposed`.
These are plugin-internal states, not machine states. Keep instance identity and package revision immutable through a live session.
Load/start/event/stop/unload/host_response requests have a documented accepted state and typed rejection elsewhere.

Loading obtains manifest-listed bytes through `read_plugin_asset`, enforces module-byte limits, verifies expected digest via the
platform-provided result and inspects required imports/exports. A failed load releases bytes and engine module state. Do not execute a
start function before import, capability and trust admission are established; engine instantiation can itself execute a Wasm start
section.

Reject Wasm start sections in v1 before instantiation; initialization runs through `sc_init`. Implement a bounded module-section
inspector and document this restriction in every SDK configuration.

Initialization calls version validation and `sc_init` once. Its envelope includes instance/session identity, immutable package
revision, configured entry name and initial payload, capabilities, limits, delivery mode, selected locale/theme metadata and viewport
information exposed by canonical records. Do not send secrets or raw transport handles.

Running processes one export call at a time. Guest imports enqueue effects and return immediately; they never block for a dialog,
network response, SD read or machine acknowledgement. Completion events wait behind the current export and are delivered only after it
returns. Reentrancy flags are reset on every trap and error path.

Stop retires event admission and pending wake-ups, marks outstanding owned operations for cancellation, and attempts bounded
cooperative `sc_shutdown` only when execution control makes it safe. Unload releases the compiled/loaded module after every
instance/execution environment using it is released. Disposal is idempotent and remains possible after partial initialization.

Track every instance resource in one ownership ledger: module bytes, engine module, engine instance, execution environment, memory,
buffers, guest allocations, Worker/message ports, pending requests, dialogs, state namespace, scene revision, subscriptions, asset
reads, log budget and timer/deadline registrations. Each acquisition has one release path and an explicit terminal owner.

Release cross-service resources by typed effects carrying the retiring session. The core removes plugin-owned temporary
screens/dialogs; machine service handles cancellation according to delivery status; platforms release reads/audio/dialog adapters. Late
callbacks from a retired session are dropped and counted once without touching a replacement instance.

Scene adoption is transactional: emit validated immutable data and release the prior revision only after receiving ownership is
established. Traps use canonical diagnostics, not new product screen designs.

## Limits and backpressure

Validate limits, report platform overrides to guests and reject reservations exceeding platform admission. These defaults are
unmeasured engineering starting points, not board capacity claims.

| Budget | Initial portable default and behavior |
|---|---|
| Active plugin instances | 1; additional starts return resource-exhausted unless host policy explicitly raises it |
| Module bytes | 512 KiB maximum, checked before engine allocation |
| Linear memory | 32 Wasm pages maximum, 2 MiB; require a declared bounded memory maximum |
| Native interpreter stack | 32 KiB starting configuration, subject to engine/source restrictions and later qualification |
| Request/event JSON | 64 KiB each maximum; reserve space before encoding or copying |
| Queue depth | 32 events and 32 outstanding requests; aggregate queued payloads capped at 256 KiB |
| JSON nesting | 24 levels; reject before recursive allocation can exhaust host stack |
| Scene nodes | 256 nodes per submitted scene, additionally constrained by canonical limits |
| Handles | 128 live scoped handles per instance |
| Binary asset chunk | 1024 bytes in the ABI-v1 JSON integer-array representation |
| Log budget | 20 messages per second, 1024 UTF-8 bytes each, with a summarized dropped count |

Effective limits are the stricter of platform, canonical schema, package declaration and host policy. Use checked
addition/multiplication for byte accounting. A failed reservation releases earlier reservations. Do not rely on catching out-of-memory
exceptions as the normal admission mechanism.

Cap guest export calls and event deliveries per scheduling turn. Tick/deadline processing uses monotonic time and never elapsed
wall-clock assumptions. Queue-full handling returns a precise immediate error or one terminal result; it never drops machine-request
completion silently. Replaceable telemetry may coalesce to its latest revision while preserving ordering of nonreplaceable events.

Reserve an out-of-band path for host termination and resource retirement, separate from the bounded guest event queue. A full queue
must not keep a Worker alive forever or prevent WAMR instance retirement once execution has returned. Record high-water marks and
rejected admissions as bounded diagnostics, not unbounded logs.

## Browser Worker host

The browser host owns one dedicated Worker per live plugin instance by default. The main thread retains authoritative lifecycle,
capability policy and cross-service effects. Worker code owns Wasm execution and guest memory only. Treat every Worker message as
untrusted structured input even though the worker entrypoint is bundled with the application.

Worker messages carry protocol version, instance/session generation, request key, sequence and typed kind. Validate every message and
document transferred buffer ownership. Require neither shared memory nor synchronous cross-thread RPC.

Create the Worker only on an explicit load/start operation, never at module import. Resolve the worker module URL through a documented
bundler-compatible factory; permit Task 03 to inject a worker factory so application packaging owns deployment paths. Do not
manufacture root build configuration inside this task.

Transfer a copied immutable module buffer from authorized content storage, then instantiate with exactly the allowed import object.
Never instantiate a URL supplied by the guest. Feature validation precedes execution and rejects unsupported imports, shared memory and
start-section policy violations. Catch compile/instantiate/trap failures and translate them without leaking raw engine objects.

Guest imports inside the Worker use locally replicated validated grants and budget data to perform immediate checks, then send typed
requests to the main thread. The main thread rechecks current authoritative policy before producing effects. A revoked grant arriving
during a guest call cannot authorize newly processed work merely because the Worker used an older snapshot.

The main thread owns deadlines and can call `Worker.terminate()` without waiting for a guest loop to return. Retire the generation
first, then terminate, settle outstanding host requests consistently and release ports/listeners/timers. Worker termination cannot undo
already delivered machine commands, and it does not prove an embedded equivalent.

Handle startup failure, invalid ready message, worker error, messageerror, unexpected exit/termination, loading cancellation, double
stop and browser page disposal. Do not restart a failed mutating plugin automatically. A user or host explicit restart creates a new
session with no automatic replay of pending actions.

Keep DOM, Web Serial, file pickers, IndexedDB, board I/O and audio APIs in Task 03. Emit canonical diagnostics; the plugin host owns no
application shell.

For browser imports, a positive host_request return proves only local copy/validation, local queue reservation and ID allocation. Main-thread authorization and queue admission occur later; denial becomes exactly one terminal error for that accepted ID. Immediate negative statuses describe only synchronously known failures. No blocking cross-thread round trip or SharedArrayBuffer is required. Native imports preserve the same accepted-then-terminal semantics even when local policy is immediately authoritative.

Route core_action/dialog_request through CoreEvent.plugin_action, state_request through plugin_state_request, and retire_scope through plugin_scope_retired. Core request_completed becomes PluginRequest.host_response; core plugin_input becomes PluginRequest.event. Machine request_completed includes delivery_state and uses the parent/child key table. All terminal asset/sound/dialog results carry the original key. Retirement closes owned visible/suspended scenes and modals but preserves possibly delivered machine outcomes. Shutdown returns these effects before local dispose; never free a still-executing instance.

## ESP32 WAMR candidate adapter

Pin a source-reviewed WAMR version and ESP-IDF configuration in metadata. Keep engine details private so replacement preserves
`PluginService` and the guest ABI.

Disable JIT, AOT execution, WASI, threads, sockets and unsupported extensions in the intended configuration. Restrict native symbol
registration to the four ABI imports. Do not expose convenience libcs, system calls or host exports simply because an engine sample
registers them. Prevent duplicate global runtime initialization and make global engine lifetime ownership explicit.

Inspect the selected WAMR import signature grammar, module/instance cleanup APIs, exception retrieval, linear-memory validation APIs,
configurable allocator and execution-environment APIs in upstream source. Use their actual signatures in production code. Do not invent
an interrupt, instruction-fuel counter or heap limit based on another engine's API.

Keep ESP-IDF scheduling private. Serialize service state and guest calls; cross-task records return through the composition queue.
Never call LVGL, ports or machine services under engine locks or in import callbacks.

Provide a documented allocator configuration seam. Account separately for loaded module structures, instance metadata, interpreter
stack, guest linear memory, JSON buffers and host event queues. External PSRAM availability does not imply all allocations or engine
stacks may safely reside there. The firmware owner supplies platform memory admission policy.

Source-inspect hard-interruption support for the selected version and target. If a reliable stop/fuel mechanism cannot be established,
explicitly report `hard_interruption_supported:false`, reject untrusted plugin execution by default and require an explicit host policy
decision for cooperative-only trusted execution. Do not label a watchdog reset, a deadline flag or an import callback a proven sandbox.

Do not free an instance or execution environment while a guest task might still execute it. Stop can mark intent immediately, but
destruction waits for a confirmed engine return/termination mechanism. If a nonreturning guest cannot be safely interrupted, retain
accurate `stopping`/containment-unavailable state and let platform policy report the limitation; never pretend resources were
reclaimed.

Implement the candidate source path and guarded admission now; defer runtime qualification. Missing preemption evidence does not
justify abandoning the embedded source or restarting hardware.

## SDKs and guest authoring support

All SDKs provide typed operations, errors, request bookkeeping, event parsing, capabilities and lifecycle helpers over the same ABI.
They contain no separate renderer or machine protocol.

The reference C binding uses fixed-width types, explicit lengths, strict UTF-8, checked allocation and owned callback/result records.
C++ adds typed wrappers and RAII without changing the ABI or requiring exceptions.

Rust confines raw imports and foreign-memory assumptions to a narrow unsafe module; safe wrappers validate sizes and own buffers.
Provide `no_std`-compatible core where practical and explicitly document `alloc`/JSON requirements.

The AssemblyScript SDK is explicitly TypeScript-like, not arbitrary TypeScript. Define wasm32 numeric types and UTF-8 encoding/decoding
explicitly. Its runtime allocator/export configuration must satisfy `sc_alloc`/`sc_free`, and host buffers must not be interpreted as
managed string/object addresses. Document managed-runtime pinning/unpinning needs internally without adding engine-specific ABI
imports.

AssemblyScript support does not cover arbitrary npm, DOM, Node or existing TypeScript applications. Ordinary TypeScript remains the
browser-host language. Every SDK is uncompiled source until later qualification.

Provide unexecuted toolchain manifests/configuration for all SDKs: Wasm target, exports, memory maximum, no start section and no WASI.
Confirm flags in official documentation or label them unresolved.

SDK handlers return promptly. Model async operations as pending records resolved by later events; never block in exports or busy-read
an empty queue. Stop/failure drains bookkeeping with terminal reasons.

Document operation signatures and lifecycle skeletons only; no executable samples, product screens, fixtures, test harnesses or Wasm
binaries.

## Ordered implementation checklist

Follow dependent steps in order; SDK/adapter work can continue during contract reconciliation. Mark completion only after source and
ownership inspection.

- [x] Read the canonical contract and create the public package/header exports and local manifests using fixed names.
- [x] Write the ABI reference with exact symbols, statuses, memory ownership, request allocation and delivery mode.
- [x] Implement strict bounded envelope validation, operation routing and error translation in both host languages.
- [x] Implement lifecycle, resource ledgers, request tables, queue accounting, generation retirement and idempotent disposal.
- [x] Implement capability intersection, per-operation admission and use-time rechecks, including machine authorization forwarding.
- [x] Implement all ten operation handlers and cross-service effects without direct platform or machine-protocol access.
- [x] Implement scene replacement, scoped handles, input/result delivery and teardown through canonical core records.
- [x] Implement the browser Worker transport, guest engine adapter, export serialization, deadlines and termination handling.
- [x] Implement the native WAMR candidate adapter using source-confirmed APIs and explicit containment availability.
- [x] Implement C and C++ SDK bindings with checked byte ownership and nonblocking event bookkeeping.
- [x] Implement Rust SDK bindings with a narrow unsafe boundary and explicit allocator/runtime requirements.
- [x] Implement AssemblyScript bindings with the documented supported subset and allocator/UTF-8 contracts.
- [x] Write source-only authoring/configuration documentation and the exact platform composition handoff.
- [x] Read back every owned source file and reconcile exports, imports, lifecycle releases, error mappings and ABI spellings.
- [x] Write `docs/implementation/04-wasm-plugins.md` with completed source, unresolved dependencies, limitations and changelog paragraph.

## Source inspection and completion evidence

Read source without executing it. Trace an accepted guest request through its typed effect and terminal event, then inspect denial,
cancellation and late-result branches. This establishes source coverage, not runtime correctness.

Inspect every public export, operation handler, SDK status mapping and resource release. Check Worker generation filtering and native
no-free-while-executing logic. Report missing source; never insert empty success returns.

Compare TypeScript and C++ semantics by reading the contract and both implementations: request allocation, delivery ordering, JSON
validation, resource accounting, capability rechecks and scene replacement. Review malformed input, unsupported import, failed
allocation, trap, overflow, full queue, repeated stop, disposed handle and retired session paths. Do not write fixtures or execute
them.

Supply public symbols, effect routing, dependency versions, trust/interruption availability, unsupported features, memory defaults and
paths so Tasks 02/03 can compose the source directly.

State “source written and inspected; not compiled, type-checked, tested, executed or hardware-qualified.” Name the untrusted-execution
policy. Source inspection establishes no production-readiness or sandbox guarantee.

List deferred SDK/ABI compilation and interoperability, memory stress, runaway-loop containment, teardown, device latency and physical
outcomes as limitations requiring later authorization, not work to execute in this grant.

## Nonblocking questions and recorded defaults

Checked answers are nonblocking implementation defaults. Change them only for a documented canonical-contract or evidence requirement;
continue independent work.

| Question | Recorded default | Alternative | Other |
|---|---|---|---|
| 1. API count? | [x] One shared ABI | [ ] Separate future APIs | [ ] Document compatible choice |
| 2. Embedded engine? | [x] WAMR interpreter candidate | [ ] Evidence-backed replacement | [ ] Document compatible choice |
| 3. Browser isolation? | [x] Dedicated Worker | [ ] Same-thread future policy | [ ] Document compatible choice |
| 4. System imports? | [x] No WASI | [ ] Restricted future extension | [ ] Document compatible choice |
| 5. Machine access? | [x] Task 05 service only | [ ] Disable machine capability | [ ] Document compatible choice |
| 6. Scene language? | [x] Canonical screen/draw types | [ ] Future coordinated extension | [ ] Document compatible choice |
| 7. Request IDs? | [x] Host allocates; guest sends zero | [ ] Future guest allocation | [ ] Document compatible choice |
| 8. Acceptance meaning? | [x] Queued; terminal result follows | [ ] Distinct synchronous operation | [ ] Document compatible choice |
| 9. Event delivery? | [x] Push by default | [ ] Explicit pull selection | [ ] Document compatible choice |
| 10. Pull wake-up? | [x] sc_on_event(0,0) | [ ] Future added export | [ ] Document compatible choice |
| 11. Pointer lifetime? | [x] Copy; never retain asynchronously | [ ] Future pinned-buffer contract | [ ] Document compatible choice |
| 12. Binary assets? | [x] Bounded integer-array chunks | [ ] UTF-8-only host restriction | [ ] Document compatible choice |
| 13. Asset source? | [x] Pinned manifest-listed package | [ ] Future network permission | [ ] Document compatible choice |
| 14. Digest and trust? | [x] Integrity is not authorship | [ ] Verified publisher policy | [ ] Document compatible choice |
| 15. Permission authority? | [x] Intersect declarations and host grants | [ ] Stricter host policy | [ ] Document compatible choice |
| 16. Capability checks? | [x] Admission and use time | [ ] Additional engine checks | [ ] Document compatible choice |
| 17. Console access? | [x] Separately privileged | [ ] Entirely disabled | [ ] Document compatible choice |
| 18. Stop semantics? | [x] No physical rollback claim | [ ] Separately authorized stop | [ ] Document compatible choice |
| 19. TypeScript guests? | [x] AssemblyScript subset only | [ ] Defer incomplete binding | [ ] Document compatible choice |
| 20. Reference SDK? | [x] C ABI plus C++/Rust/AssemblyScript | [ ] Different documentation lead | [ ] Document compatible choice |
| 21. Navigation owner? | [x] Core owns stack | [ ] Future scoped primitive | [ ] Document compatible choice |
| 22. Scene updates? | [x] Atomic validated replacement | [ ] Future revisioned patches | [ ] Document compatible choice |
| 23. Durable state? | [x] Session state only | [ ] Explicit platform persistence | [ ] Document compatible choice |
| 24. Disposal priority? | [x] Out-of-band host control | [ ] Additional reserved capacity | [ ] Document compatible choice |
| 25. Telemetry queues? | [x] Coalesce replaceable snapshots only | [ ] No coalescing | [ ] Document compatible choice |
| 26. Instance default? | [x] One with admitted overrides | [ ] Higher browser capacity | [ ] Document compatible choice |
| 27. Embedded containment? | [x] Reject untrusted if interruption unproven | [ ] Later qualified fuel | [ ] Document compatible choice |
| 28. Start sections? | [x] Reject; use sc_init | [ ] Future bounded admission | [ ] Document compatible choice |
| 29. Grant execution? | [x] Source inspection only | [ ] Later authorized qualification | [ ] Document compatible choice |
| 30. Completion report? | [x] Source-written; unverified stages named | [ ] Exact partial handoff | [ ] Document compatible choice |

## Source references and version caveats

- WAMR upstream project and feature overview: <https://github.com/wasm-micro-runtime/wasm-micro-runtime>.
- WAMR ESP-IDF integration guide: <https://github.com/wasm-micro-runtime/wasm-micro-runtime/blob/main/product-mini/README.md#esp-idf>.
- WAMR component target/version metadata: <https://github.com/wasm-micro-runtime/wasm-micro-runtime/blob/main/idf_component.yml>.
- WebAssembly portability and host imports: <https://webassembly.org/docs/portability/>.
- TypeScript type erasure and JavaScript output: <https://www.typescriptlang.org/docs/handbook/2/basic-types.html#erased-types>.
- AssemblyScript language positioning: <https://www.assemblyscript.org/introduction.html> and numeric/runtime type differences: <https://www.assemblyscript.org/types.html>.
- Browser cross-origin isolation constraints for shared memory: <https://developer.mozilla.org/en-US/docs/Web/API/WorkerGlobalScope/crossOriginIsolated>.

Read the selected upstream revision before engine-specific coding. ESP32 metadata establishes a candidate route, not this panel’s
compatibility, memory budget or interruption behavior. No engine, SDK or board execution is established.

## Handoff and task history

2026-10-13: Completed the owned source-writing grant after reading the frozen shared contract and additive owner-provided extensions. Both hosts, all ten ABI operations and C/C++/Rust/AssemblyScript bindings contain substantive source with bounded ownership, async completions, policy intersection and explicit retirement routes. The native candidate rejects untrusted guests and requires explicit cooperative trusted admission; no preemption guarantee is made. Public exports, platform wiring, reviewed dependency pins, source inspection, remaining consumer assumptions and deferred qualification are in `docs/implementation/04-wasm-plugins.md`; exact wire and SDK authoring references are `sdk/abi-v1.md` and `sdk/README.md`. Checklist marks source coverage only. No compilation, builds, installations, tests/test authoring, typechecks, lint, benchmarks, servers, browser sessions, hardware, deployment, Git mutations, advisors or subagents occurred.


Write `docs/implementation/04-wasm-plugins.md`: owned files, symbols, operation coverage, ABI/dependency decisions, containment
posture, SDK support, platform wiring, inspection result, deferred validation and changelog paragraph. Separate unsupported behavior
from incomplete source.

2026-10-13: Created the Wasm plugin and SDK assignment as one of five simultaneous pre-research framework tasks. It fixes the guest ABI
against Task 01, assigns browser/native hosts and four guest-language bindings to one owner, and excludes product screen definitions
and all execution-based verification.

## Original user request — verbatim

ok now let's say this project got a "grant" of five different agents that can work on the project for free for the coming few hours, and we want them to do the most amount of work in that time (that means no wasting time compiling anything or testing anything, just write as much code as we can), cand we know we won't have the results of the "research" for a few days, so we want those 5 agents to work on things that we can do before we have the results of the research. this essentially means we can work on everything EXCEPT for the actual "files" that "define" the actual interface itself, like it's structure etc, but we can implement the framework, both the esp32 system and the web system, etc etc. now what I want you to do is break that work into 5 separate parts/tasks that can be worked on in parralel all of them. and then ofr each of those "parts", for each, create a docs/tasks/<nn>-<task-name>.task.md file that describes in extreme detail how to implement that task fully. please create these files, and then describe to me what you created.

## Separately authorized executable qualification — 2026-10-13

The later user goal authorizes tests, remote compilation and controlled execution, superseding the original source-only exclusions for this follow-up. Product screen definitions, research, hardware actuation and deployment remain excluded.

- [x] Plugin ABI/policy/service/Worker regressions: 41 tests, 308 assertions.
- [x] SDK finalizer regressions: 6 tests, 8 assertions; output-size failure reproduced and corrected.
- [x] Compile C/C++/Rust/AssemblyScript and execute all ten operations under success, host error and retirement: 24 interoperability cases.
- [x] Strict TypeScript DOM/Worker/SDK qualification sources and browser bundles.
- [x] Real Chrome lifecycle/trap/infinite-loop termination and four-language push/pull bridge: eleven cases.
- [x] Linked WAMR desktop interpreter, native/C codec and four-language lifecycle/retirement: eight interpreter cases.
- [x] Forwarded firmware warning corrections confirmed in remote native compile with both warning categories promoted to errors; public composition handoff updated. Xtensa/device qualification remains with firmware.

Exact versions, receipts, public composition routes and remaining embedded/device limitations are in `docs/implementation/04-wasm-plugins.md`. Source written, compiled, tested and run in controlled host environments during this follow-up; no hardware or deployment qualification.
