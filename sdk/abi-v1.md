# Smoothie Control plugin ABI v1

Status: source written and inspected; not compiled, type-checked, tested, executed or hardware-qualified. This reference describes the source in `packages/plugins`, `native/plugins` and these SDKs. The canonical service records remain owned by Task 01. AssemblyScript is a separate language with a TypeScript-like syntax; arbitrary TypeScript, npm applications and browser APIs are not guest targets.

## Module admission and symbols

The module is Wasm v1, wasm32, little-endian, with one exported linear memory named `memory`. Memory has a declared maximum of at most the host's admitted page count. A page is 65,536 bytes. No memory import, shared memory, threads, memory64, multiple memories, WASI, host filesystem, sockets or dynamic linking are available. A binary start section is rejected before instantiation. Initialization belongs to `sc_init`.

Only function imports in namespace `smoothie_control_v1` are accepted. An unused import may be absent; extra imports and incorrect signatures are rejected.

| Import | Wasm signature | Behavior |
|---|---|---|
| `host_request` | `(i32, i32) -> i32` | Copy strict UTF-8 JSON, locally validate and reserve an accepted request ID, or return a negative immediate status. |
| `host_read_event` | `(i32, i32) -> i32` | Peek event size with `(0,0)` or consume one complete pull event. |
| `host_log` | `(i32, i32, i32) -> i32` | Level 0–4 and bounded UTF-8 text; optional platform diagnostic sink, never commands. |
| `host_now_ms` | `() -> f64` | Monotonic milliseconds in the injected host clock domain, not wall-clock time. |

| Export | Wasm signature | Contract |
|---|---|---|
| `sc_abi_version` | `() -> i32` | Exactly `1`; no application side effects. |
| `sc_alloc` | `(i32) -> i32` | Writable guest allocation; zero means failure. |
| `sc_free` | `(i32, i32) -> ()` | Free the exact allocation pointer and byte count. |
| `sc_init` | `(i32, i32) -> i32` | One initialization envelope. |
| `sc_on_event` | `(i32, i32) -> i32` | One push envelope, or a pull wake `(0,0)`. |
| `sc_shutdown` | `() -> i32` | Cooperative application cleanup; host release does not depend on its success. |

Initialization, event and shutdown statuses are zero for acceptance, negative for guest failure, and never positive. The version and allocator have their separate contracts. Hosts reject Wasm instruction extensions outside the admitted numeric, control, funcref and bulk-memory subset, including SIMD, threads, garbage collection, exceptions and tail calls. Internal tables must be bounded funcref tables, at most one and at most 4,096 elements. The engine still performs full bytecode validation; the admission inspector is not a full Wasm validator.

## Bytes, ownership and JSON

Pointers and lengths are unsigned wasm32 values even though the Wasm signature uses i32. Check `ptr <= memory_length` and `len <= memory_length - ptr` against current memory. A zero length does not make an invalid pointer valid. Only the defined `(0,0)` peek/wake has special meaning.

The host serializes allocate, copy, application export and exact free. It reacquires current memory after guest calls; memory growth never legitimizes a cached host view. `host_request`, `host_read_event` and `host_log` are unavailable during allocator/free/version execution; the read-only monotonic clock remains available. Requests copy guest bytes before returning. No raw guest pointer survives that import. Host event buffers are valid only during their export; applications must copy retained values. C callbacks own their copied envelope and release it once; Rust and AssemblyScript return owned parsed values.

JSON is strict UTF-8 with scalar Unicode, duplicate decoded key rejection, no trailing data, finite numbers and integers within ±9,007,199,254,740,991. Nesting is at most 24, mappings at most 256 properties, and each envelope at most 65,536 encoded bytes. Keys are case sensitive; property order has no meaning. Operation payloads are closed mappings. Unknown operations and ordinary unknown fields fail; canonical `extensions` remain governed by the core decoder. No accessors, JS objects or managed AssemblyScript object addresses cross the ABI.

## Initialization and asynchronous envelopes

Initialization contains `abi_version`, `instance_id`, `session_id`, pinned `package_revision`, `entry`, initial `payload`, effective `capabilities`, admitted `limits`, and `delivery_mode`. Host-set `locale`, `theme_id` and canonical `viewport` are null when the composition root has not supplied a context. Null is unknown metadata, not a fabricated display configuration.

Submit `{abi_version:1,request_id:0,operation,payload}`. Zero asks the host to allocate a local ID. Positive submitted IDs are invalid. A positive import return in 1…2,147,483,647 means local copy, validation and queue reservation, **not** external authorization or completed work. IDs increase within the session and are never reused. The composition FIFO may later deny the accepted request after checking current policy.

Terminal success: `{abi_version:1,request_id,ok:true,result}`.

Terminal failure: `{abi_version:1,request_id,ok:false,error:{code,message,retryable,details?}}`.

Unsolicited event: `{abi_version:1,request_id:0,event,sequence,payload}`. Sequence increases independently of scene revision. `input` carries canonical input or an explicit canonical JSON event. `capabilities_changed` carries `{capabilities:[...],active:boolean}`. Terminal envelopes are not unsolicited events. SDKs reject unknown/duplicate terminal IDs and stale event sequences. Every accepted request gets one terminal response while runnable, or terminal local retirement through SDK shutdown when the entire session is cancelled. Hard Worker termination cannot run guest callbacks; host-side retirement remains authoritative.

Push is the default. The host removes one FIFO head when assigning it to `sc_on_event(ptr,len)` and never retries effects after a trap. In pull mode the host assigns one event then wakes `sc_on_event(0,0)`. A successful wake must consume its assigned event within the work budget; failure to consume retires the guest as invalid state rather than spinning. The SDK drains at most the configured bounded work count and returns.

`host_read_event(0,0)` peeks without dequeueing and returns size or zero. A valid nonzero buffer consumes exactly one full event in pull mode. Too-small capacity returns `-2` and preserves the head. Push mode permits the size probe but rejects consumption with `-6`. No export waits for external work or repeatedly reads an empty queue.

## Operations and terminal ownership

| Operation | Closed payload | Completion owner and semantics |
|---|---|---|
| `scene.present` | `{screen:ScreenDefinition}` | Canonical decoder validates the whole screen, including themed primitives/canvas. Core adopts `{session_id,key,scene_revision}` and returns its actual outcome. Only success commits the revision. One adoption may be pending. |
| `navigation.request` | `{action:{kind:"back"}}` or `{action:{kind:"navigate",target,mode:"push"|"replace"}}` | Core owns navigation and stack policy; normalized package-root target. |
| `dialog.open` | `{dialog:DialogDefinition}` | Core/platform owns modality; terminal result waits for actual user submission, cancellation or failure, rather than display acknowledgement. |
| `dialog.close` | `{dialog_id,result?}` | Only a live dialog in this session; core confirms closure. Guest IDs are scoped by the host and never reused in a session. |
| `state.get` | `{key}` | Core session state; key is `[A-Za-z0-9_.-]{1,128}`. Host derives `package_id/plugin_id/key`. |
| `state.set` | `{key,value}` | Same session namespace; no durable store, machine state write or arbitrary filesystem access. |
| `machine.request` | `{intent:MachineIntent}` | Task 05 authorizes and executes. Host constructs origin; platform attaches host-only grant reference. Guest authority fields are rejected. |
| `sound.play` | Exactly `{asset:path}` or `{tone:{frequency_hz,duration_ms}}` | Platform policy and user preferences; 20…20,000 Hz and 1…10,000 ms. Result reports adapter outcome, not guaranteed audible sound. |
| `asset.read` | `{path,offset,length,encoding:"bytes"|"utf8"}` | Immutable, manifest-listed pinned content; 1…1,024 bytes per chunk. Platform transfers real Bytes; the guest sees bounded JSON. |
| `lifecycle.finish` | `{result?}` | Host queues terminal acknowledgement, delivers it, then settles the parent and retires the scope once. |

The wire field is `encoding` consistently in both hosts and every SDK. Task 04's prose once called this `format`; no alias or second operation schema exists.

A byte asset result is `{offset,next_offset,bytes:[0..255,...]}`. A text result is `{offset,next_offset,text,trailing_bytes:[...]}`. `text` is a strict complete UTF-8 prefix; only a genuinely incomplete final scalar is retained in `trailing_bytes`. Invalid interior encoding fails. `next_offset` advances by actual source bytes, including trailing bytes. To join chunks, prepend retained trailing bytes to the next chunk before decoding, or restart the next read at `next_offset-trailing_bytes.length`. Empty Bytes is a valid end-of-file result. SDK offset helpers expose u32; the wire permits safe nonnegative integer offsets where storage can address them.

Machine terminal success preserves `{result,delivery_state}` when delivery metadata is available. Machine terminal failure preserves `error.details.delivery_state`. States include `not_sent`, `partially_sent`, `sent_unacknowledged`, `acknowledged`, and `outcome_unknown`. Plugin retirement cannot undo delivered bytes, stop motion or imply rollback.

## Capabilities, lifecycle and limits

Effective authority intersects manifest declaration, host policy, current user authorization, selected machine capabilities and active session. Available names: `scene`, `navigation`, `dialogs`, `state`, `assets`, `sound`, `machine.observe`, `machine.movement`, `machine.homing`, `machine.output`, `machine.console`, `machine.job`, `machine.connection`. `lifecycle.finish` needs an active session but no separate privileged capability. Grants start with empty user/machine sets. A host snapshot must explicitly enable them. Revocation updates authoritative policy before guest notification and cannot be blocked by a full application queue. Task 05 always rechecks machine policy.

States are unloaded/loading/validated/initializing/running/stopping/stopped/failed/disposed. Load obtains verified immutable Bytes and finishes only when the engine has loaded and checked the version export. Start is valid after that completion. Initialization requests are staged and cannot emit cross-service effects until initialization returns success. Input is admitted only while running, with the adopted scene revision. Stop retires admission and cross-service scope, settles the parent, and attempts cooperative shutdown when safe. Unload releases an idle instance, or marks it for release after execution returns. Late results cannot resurrect a retired session. Stop is idempotent; there is no automatic replay or restart of mutating work.

| Portable ceiling/default | Amount |
|---|---|
| Live instances | 1 |
| Module bytes | 524,288 |
| Linear memory | 32 pages / 2 MiB |
| Interpreter stack default | 32 KiB; explicit admitted override at most 1 MiB |
| JSON / depth / mapping properties | 64 KiB / 24 / 256 |
| Event depth and outstanding requests | 32 each |
| Aggregate queued payload credit per ledger | 256 KiB |
| Scene nodes / lifetime dialog handles | 256 / 128 |
| Asset chunk | 1,024 bytes |
| Application export work default | 8 per native pump; configured maximum 32 |
| Deadline default | 1,000 ms; configured maximum 30,000 ms |
| Diagnostic rate | 20 messages/s, 1,024 UTF-8 bytes/message |

Composition must separately admit platform queues and total host memory. Limits are unmeasured engineering settings; this is not an ESP32 fit claim. Exceeding a portable ceiling is a typed configuration failure rather than an implicit allocation increase. Whole-request/event overflow retires a session when an already accepted terminal result cannot be safely queued. Shutdown and engine retirement are outside that queue.

## Stable immediate statuses

| Value | Meaning |
|---|---|
| `-1` | Invalid pointer, length, UTF-8, envelope or payload |
| `-2` | Output too small; queue head preserved |
| `-3` | Unsupported ABI/operation/module feature |
| `-4` | Capability or policy denied |
| `-5` | Resource/queue exhausted |
| `-6` | Invalid lifecycle/delivery state |
| `-7` | Invalid or exhausted identity |
| `-8` | Retired/stopped/disposed session |
| `-9` | Adapter unavailable or unschedulable work |
| `-10` | Guarded internal host failure |

Unknown negative statuses remain failures. Engine traps use stable canonical categories with bounded diagnostics; raw host objects/addresses are never wire values. Browser Worker termination provides a host-controlled execution boundary, without reversing external effects. The WAMR candidate reports `hard_interruption_supported=false`: untrusted execution is denied; trusted execution additionally requires explicit cooperative-only host policy. A deadline is a stop intent, not proven native preemption. Resources remain owned while a guest has not returned.

Manifest `declared_limits` uses the canonical PluginLimits names (max_module_bytes, max_memory_pages, max_stack_bytes, max_guest_calls, max_event_bytes, max_queue_depth, max_handles, max_asset_bytes, max_scene_nodes, execution_timeout_ms). Unknown/nonpositive/nonintegral keys fail admission; valid values reduce host ceilings per instance. Native asset offsets must also fit the platform size_t representation and fail instead of truncating. Diagnostic snapshots report bounded ledger high-water values and saturating rejection/late-callback counters; they do not measure whole-engine memory usage.
