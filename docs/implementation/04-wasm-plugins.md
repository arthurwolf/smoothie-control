# Wasm plugins and guest SDK — source handoff

2026-10-13. The original source-writing deliverable was **not compiled, tested or run at handoff**. Separately authorized software qualification is recorded below; hardware qualification remains unperformed. This section records Task 04's original source-only deliverable. No generated modules, installed dependencies, running Workers, firmware activation, machine outcomes or sandbox qualification are claimed. Research and authored product screen/menu content were preserved.

## Source coverage and public exports

| Owned area | Substantive source |
|---|---|
| `packages/plugins/src/abi/` | Strict duplicate-aware UTF-8 JSON codec, bounded writer, status mapping, current-memory span/copy/call/free ownership, instruction/import/export admission and partial UTF-8 asset handling. |
| `packages/plugins/src/service.ts`, `limits.ts`, `policy.ts`, `operations.ts`, `scene_bridge.ts` | Serial lifecycle and request ownership, intersected per-instance budgets, capability registry/rechecks, initialization staging, all ten operations, canonical core screen/path decoding, terminal results and retirement. |
| `packages/plugins/src/browser/` | Dedicated Worker execution, closed identity/generation/sequence protocol, local acceptance ledger, serialized exports, push/pull delivery, host timers, logging and hard Worker termination. |
| `native/plugins/src/` | Matching C++ codec, admission, policy, effects and lifecycle; WAMR interpreter-only adapter with current-memory validation, retained writable module storage, execution ownership and cooperative teardown. |
| `sdk/c/`, `sdk/cpp/` | C11 ABI exports/imports, fixed arena/allocation/pending ledgers, strict JSON, all operations, owned result/event callbacks; C++ move-only owners and receiver bridge over the same ABI. |
| `sdk/rust/` | `no_std`/`alloc` binding, bounded wire serialization, owned typed terminal errors/events, all operations, narrow raw-pointer module, guarded six-export application macro. |
| `sdk/assemblyscript/` | Tagged JSON/UTF-8 binding, exact imports, pinned allocation ledger, all operations and abstract application lifecycle; explicit post-link runtime-start/table normalization source. |

The exact wire reference is [`sdk/abi-v1.md`](../../sdk/abi-v1.md). Authoring, compiler intent and guest ownership are in [`sdk/README.md`](../../sdk/README.md). Ordinary TypeScript runs the browser host; **AssemblyScript is a distinct supported guest language subset, not arbitrary TypeScript-to-Wasm**.

TypeScript package `@smoothie-control/plugins` exports `create_plugin_service`, `SerialPluginService`, `bind_browser_engine`, `BrowserWorkerEngine`, `ABI_STATUS`, `DEFAULT_BUDGETS`, and types `BrowserEngineOptions`, `EnginePort`, `EnqueuePluginEvent`, `GrantSnapshot`, `PluginHostContext`, `PluginDiagnostics`.

Native header `<smoothie_control/plugins.hpp>` exports `create_plugin_service`, `bind_wamr_engine`, `set_plugin_context`, `set_plugin_capabilities`, `complete_plugin_asset`, `plugin_diagnostics`, and their context/capability/asset/options/engine records. Canonical service/event/effect records remain Task 01's contracts; no alternative public schema is introduced.

## ABI and operation reconciliation

Namespace `smoothie_control_v1` admits exactly `host_request(i32,i32)->i32`, `host_read_event(i32,i32)->i32`, `host_log(i32,i32,i32)->i32`, `host_now_ms()->f64`. Required guest exports are `memory`, `sc_abi_version()->i32`, `sc_alloc(i32)->i32`, `sc_free(i32,i32)->void`, `sc_init(i32,i32)->i32`, `sc_on_event(i32,i32)->i32`, `sc_shutdown()->i32`.

Both hosts and all four bindings use request ID zero on submission; hosts allocate positive monotonic IDs. Positive acceptance is local reservation, followed by one keyed terminal result or session retirement. Negative synchronous statuses are invalid `-1`, buffer-small `-2`, unsupported `-3`, denied `-4`, exhausted `-5`, state `-6`, identity `-7`, retired `-8`, unavailable `-9`, internal `-10`. Guest application exports return zero or negative, never positive success.

| Operation | Outbound route | Required return/retirement route |
|---|---|---|
| `scene.present` | `scene_changed` → core plugin-scene event with key/revision and decoded screen | Core adoption completion → `host_response`; success commits revision. Core owns scoped node identities and old-scene retirement. |
| `navigation.request` | `core_action` with closed navigate/back action | Keyed core completion → `host_response`; core owns stack and target loading. |
| `dialog.open` | `dialog_request` with session-scoped ID | Actual submit/cancel/failure → `host_response`; display acknowledgement alone does not complete the request. |
| `dialog.close` | `core_action` close of a live owned ID | Core closure completion; original open independently settles. IDs cannot be reused during a session. |
| `state.get`, `state.set` | `state_request` with host-derived package/plugin namespace | Core session-state completion → `host_response`; no durable storage is implied. |
| `machine.request` | `machine_request` with host-derived origin and canonical intent | Task 05 policy/adapter completion → `host_response`, preserving delivery state; no direct protocol or actuation path. |
| `sound.play` | `sound_request` with pinned asset or bounded tone | Platform sound result → `host_response`; failure/unavailability remains an error. |
| `asset.read` | `read_plugin_asset` with pinned revision, path, offset, length and **encoding** | Real verified bounded `Bytes` → `host_response`; host converts to byte-array or complete UTF-8 prefix plus trailing bytes. |
| `lifecycle.finish` | Host-owned acknowledgement queue | Deliver acknowledgement, settle parent once, emit scope retirement and shut down safely. |

Every platform-created child key must retain a link to its originating plugin key. `retire_scope` carries pending keys and dialog IDs; composition cancels unsent linked operations, closes modality, retires scene/input state and releases package pins only when ownership permits. Machine delivery already attempted remains separately tracked by Task 05; retirement cannot undo bytes or motion. Late completions are ignored and counted. Full queues retire ownership instead of silently losing terminal machine results.

## Platform composition instructions

### Browser lane

1. Create the service with explicit admitted `PluginConfig`; bind `bind_browser_engine(service,{worker_url,enqueue,now_ms,worker_factory?,log?})` before load. The worker URL points to the bundled `packages/plugins/src/browser/worker_entry.ts`. The package includes separate `tsconfig.worker.json` using WebWorker libraries; the DOM application's source configuration excludes that entrypoint.
2. `enqueue` is a bounded, nonthrowing, FIFO platform callback. It must never dispatch synchronously from a Worker callback. Queue failure triggers out-of-band host shutdown/retirement; it cannot pretend acceptance succeeded. Engine timers enqueue the canonical deadline event. `now_ms` is monotonic in one host domain.
3. Read the immutable manifest-listed module, verify digest and byte count, and return `host_response` with real Bytes, `integrity_verified`, host-owned trust/package/delivery metadata. Load completion waits for Worker readiness and ABI-version validation. Do not issue start merely because asset bytes arrived.
4. After successful load, set optional `SerialPluginService.set_context(session,{locale,theme_id,viewport})`, then `set_grants` with increasing revision. User/machine grants start empty. Missing context is explicit null metadata. Start only after these calls and canonical load completion.
5. Route effects through the operation table. Forward adopted scene revision with plugin input. Dispatch shutdown, consume retirement effects, then dispose service/engine. Hard Worker termination ends execution without promising guest cleanup callbacks.

### Embedded lane

1. Register `native/plugins` as `sc_plugins` beside `sc_contracts` and `sc_core`; firmware supplies the **one** restricted WAMR target/ESP-IDF port and `WAMR_ROOT`. The dual CMake manifest does not fetch sources or compile upstream a second time. Select reviewed tag `WAMR-2.4.4`.
2. Configure interpreter only before upstream target creation; disable AOT/JIT/fast JIT, WASI/builtin libc imports, multi-module, threads/shared memory, memory64, SIMD and GC. Propagate upstream `WASM_ENABLE_*` definitions to the plugin translation units, including `WASM_ENABLE_INTERP=1`; the header deliberately fails closed without them. The WAMR public API header alone does not supply those configuration definitions.
3. Create the canonical service with explicit portable limits. Bind `bind_wamr_engine(service,WamrOptions)` with a platform-owned fixed runtime arena, bounded nonthrowing FIFO `enqueue`, monotonic `now_ms` and optional bounded diagnostic sink. This adapter owns the global WAMR runtime exclusively; unrelated WAMR users cannot share it implicitly.
4. Supply verified module Bytes through `complete_plugin_asset` or canonical `PluginHostResponse`. Integrity and trusted authorship are different decisions. **Untrusted native guests are rejected.** Trusted guests also require `allow_cooperative_trusted=true`; engine availability does not grant machine authorization.
5. Apply `set_plugin_context` and `set_plugin_capabilities` before start. Run `PluginEngine::pump()` on the dedicated firmware execution task, outside service/platform locks. Dispatch effects/results on the serial owner. Never call another service from an import callback.
6. Stop retires admissions and cross-service scope immediately. If execution is active, `terminate`/`dispose` cannot free it and `dispose()` reports false. Retain engine, execution-task ownership and runtime arena until that guest call actually returns. A timeout does not prove an infinite loop stopped. No forced task deletion or free-under-execution route is provided.

## Budgets, policy and containment

Portable defaults: one instance; 524,288 module bytes; 32 memory pages (2 MiB); 32 KiB interpreter stack; 65,536 JSON bytes/depth 24/256 mapping properties; 32 pending requests and event depth; 256 KiB combined pending/staged/event payload credit per ledger; 256 scene nodes; 128 lifetime dialog IDs; 1,024-byte asset chunks; eight calls per turn; 1,000 ms deadline; 20 log messages/s of at most 1,024 bytes. Host configuration may reduce portable ceilings; explicit stack/call/deadline overrides are bounded to 1 MiB/32/30,000 ms. Native runtime-pool admission is separate from guest linear-memory bounds and can reject a module that otherwise fits the declared Wasm maximum. No ESP32 memory-fit claim is made.

`load.declared_limits` uses canonical names `max_module_bytes`, `max_memory_pages`, `max_stack_bytes`, `max_guest_calls`, `max_event_bytes`, `max_queue_depth`, `max_handles`, `max_asset_bytes`, `max_scene_nodes`, `execution_timeout_ms`. Both services reject unknown/nonpositive/nonintegral limits and intersect valid values with host ceilings. Per-instance limits govern module admission, engine state, JSON, operations, queues and initialization. The native size_t asset route rejects offsets its platform cannot represent rather than truncating them.

Capability names are `scene`, `navigation`, `dialogs`, `state`, `assets`, `sound`, `machine.observe`, `machine.movement`, `machine.homing`, `machine.output`, `machine.console`, `machine.job`, `machine.connection`. Dotted operation names are not capability names. Unknown enabled host capabilities fail configuration. Snapshot grants cannot expand configured host policy. `lifecycle.finish` needs an active session and no additional capability. Effective authority intersects declaration, configured/current host policy, user authorization and machine capabilities. Guest payloads cannot supply grant references or override origin; platforms attach host-only machine authorization and Task 05 rechecks it.

Source diagnostics expose saturating rejection/late-callback counters and bounded pending/event/payload high-water values through `SerialPluginService.diagnostics()` and native `plugin_diagnostics(service)`. These are ledger observations, not a measured allocator/device benchmark.

Both admission inspectors reject binary start sections, undeclared import namespaces/signatures, shared/imported/unbounded memory, unsupported instruction families and unbounded/oversized tables. Engine validation is still required; admission is not a complete Wasm validator. Worker interruption is a browser-host containment mechanism, not an operating-system sandbox certification. WAMR interruption support is explicitly false: deadlines retire admission but do not preempt interpreter execution or guarantee bounded latency for trusted guest code.

## Original source inspection and deferred qualification

Readback followed the ten payload encodings across both routers and all SDK operation wrappers, four imports/six function exports, ownership/copy/free paths, initialization staging, late-result filtering, dialog/scene correlations, capability revocation, queue exhaustion, repeated stop/unload and retained native execution. Canonical Task 01 extensions consumed include module Bytes/trust metadata, declared limits, asset offset/encoding, scene completion keys/revisions and expanded input fields. No source readback is an execution test.

Platform composition remains owned by Tasks 02/03 and must satisfy the contracts above. Source readback notified those owners about stale operation-named capability policy, unknown lifecycle capability, native default limits above portable ceilings, and required WAMR configuration propagation. This lane does not overwrite their files. Its source has no intentionally empty success adapters or mock telemetry; unavailable operations and unsupported engine features fail explicitly.

At the original source-only handoff, deferred work required separate authorization: compile/type-check/link both hosts and all SDKs; confirm compiler exports/imports/features and AssemblyScript finalizer output; qualify floating-point JSON edges and C numeric formatting across compilers; exercise malformed payloads, allocation failures, memory growth, queue stress, late callbacks, teardown and infinite loops; verify browser bundling/deadline behavior; qualify WAMR port/configuration, C++17 floating `from_chars`/`to_chars`, pool fit and device latency; validate real machine policy, delivery and physical outcomes. Rust application allocator/panic policy and compiler transitive dependencies are explicit consumer dependencies. Exception-enabled native boundaries translate C++ failures to canonical errors/import statuses and retire active engine ownership on pump failure. Exception-disabled allocator exhaustion remains a platform fault; the adapter does not promise recovery from process-level out-of-memory or a callback violating its nonthrowing FIFO contract. No runtime result or hardware safety guarantee is available from this grant.

## Changelog paragraph

Added source-only general-purpose Wasm plugin hosts for dedicated browser Workers and a restricted, trusted-only WAMR interpreter candidate; a shared bounded ABI with capability-checked asynchronous scene, navigation, dialog, state, asset, sound and machine-service operations; explicit lifecycle/retirement and diagnostics; and C, C++, Rust and AssemblyScript guest bindings with ownership and authoring documentation. Embedded preemption, SDK interoperability and all compilation/runtime/device qualification remain unverified.

## Executable qualification follow-up — 2026-10-13

The subsequent user goal authorized test authoring, dependency setup, remote compilation and controlled execution. The source-only record above describes the earlier grant. No physical flashing, machine connection, deployment or actuation occurred. Synthetic guests exercise framework operations without defining product screens or inventing telemetry.

### Verified software coverage

- Bun 1.4.0: **41 tests / 308 assertions**, five plugin suites; strict JSON/UTF-8, closed envelopes, bounds, memory spans, module admission, capability intersection/revocation, lifecycle staging/retirement, all ten operation routes and real Workers. Run `bun run test` inside `packages/plugins`.
- SDK finalizer: **6 tests / 8 assertions**, including malformed binaries, table ceiling, idempotence and post-transformation byte-budget overflow. Run `bun test sdk/test/finalize-unit.test.ts` from the root.
- Compiled C, C++, Rust and AssemblyScript bindings: **24 interoperability cases**, ten accepted requests and terminal callbacks per case. Each language runs push/pull delivery under success, typed host error and shutdown retirement. The harness validates all ten operation payloads through the canonical router; checks duplicate terminal rejection, grant revocation/replay, repeated shutdown and allocation-ledger reclamation; and reproduces the accepted AssemblyScript artifact from raw compiler output with the current finalizer. Run `bun --tsconfig-override packages/plugins/tsconfig.json sdk/test/verify-guests.ts COMPILED_GUEST_DIRECTORY` with all four modules and `assemblyscript-raw.wasm` present.
- Linked WAMR 2.4.4: **eight lifecycle cases**, all four compiled languages in push/pull delivery. Each accepts ten operations, settles the parent once and retires nine external request keys plus one owned dialog. Real interpreter tests also reject untrusted guests and trusted guests lacking explicit cooperative admission. Native codec/load-failure cleanup and C codec checks pass; C codec has twelve assertions. These are Linux x86-64 host executions, not ESP32 evidence.
- TypeScript **6.0.3** with @types/bun **1.4.3**: strict DOM, WebWorker and SDK qualification-source checks pass; browser bundles produced. Receipt `6140ab5001d14468831335968db9fca2` has verified remote cleanup. TypeScript 7.0.2 host/Worker checks also passed earlier. AssemblyScript source is intentionally excluded from ordinary TypeScript checking.
- Isolated headless **Chrome 155.0.8059.39**: **eleven cases passed**—normal lifecycle, actual Wasm trap, infinite-export Worker termination, and all four compiled SDK guests in push/pull delivery through the real Worker protocol. Run `bun packages/plugins/src/test/qualify-chrome.ts BUNDLE_DIRECTORY TASK_PROFILE_DIRECTORY /usr/bin/google-chrome COMPILED_GUEST_DIRECTORY`. The runner owns an ephemeral loopback server, isolated profile and Chrome process, and closes them in finally. No existing browser session is used.

All compilation ran as isolated whole jobs through `ni-build` on `ni-vm`; no local compiler or global dependency installation was used. Successful dispatcher receipts report verified remote cleanup. The generic dispatcher labels these as ARM GCC jobs; actual native qualification used host **g++ 15.2.0**, CMake **3.31.8**, and Linux x86-64 WAMR. Guest C/C++ used **wasi-sdk 27.0 / Clang 20.1.8**, targeting `wasm32-unknown-unknown` without WASI imports. Rust used task-local **1.96.1** plus the wasm32 target and serde_json **1.0.154**; AssemblyScript used **0.28.20** and the explicit finalizer. Qualification scripts and CMake source live in `native/plugins/test`, `packages/plugins/src/test` and `sdk/test`; Rust's synthetic application is in `sdk/rust/qualification`.

Successful build receipts: native interpreter `678fc92d76874bd89cec14af3d545fd5`; C/C++/AssemblyScript `8de7fb6d301e49629dfa2bcdab77a1ce`; final Rust guest `c7340dfba55f40adac05b4b9ef05dcf1`. Receipts identify build inputs; runtime assertions above were separately executed. Returned native artifacts lacked their executable bit; restoring that bit on the exact task-owned binary enabled execution on the executable build mount.

### Reproduced defects and corrections

Worker readiness leaked load-only fields into its closed protocol; headers now select only wire identity fields. Signed completion validation now enforces the full i32 interval. Both admission inspectors require matching function/body counts. Failed engine loads previously scheduled guest shutdown before initialization; both services retain the loading state and retire without calling an unloaded guest (browser fail-before/pass-after and native regression). Native scene bridging now includes its required algorithm header. C++ receivers have a protected nonvirtual destructor, avoiding hidden deleting-destructor runtime imports. AssemblyScript explicitly imports its abort alias. Strict indexed-access/narrowing corrections preserve validation rather than weakening compiler settings. The finalizer now checks output size even without a runtime start section; its regression failed before and passes after the correction.

### Limits and remaining integration

Worker termination is qualified as a browser-host mechanism, not operating-system sandbox certification. WAMR remains trusted/cooperative-only: no fuel, hard interruption, infinite-loop recovery or bounded embedded response latency is claimed. Native arena fit, ESP32 port behavior, stack headroom, scheduling, device latency, sound output, real asset media, machine policy/delivery and physical outcomes remain platform/device qualification work. No plugin gets a transport or bypasses Task 05 policy. Platforms must implement every keyed return/retirement route in the operation table above; this lane's synthetic completion sinks do not establish those real adapters.

Rust applications still own allocator/panic policy; its test allocator is bounded fixture infrastructure, not a production allocator recommendation. Native exception-disabled allocator exhaustion remains a platform fault. Floating-point formatting extremes and exhaustive compiler numeric equivalence are not proven by the codec examples. No benchmark, sanitizer result for this plugin lane or hardware safety certification is claimed. Bun emits an internal directory-mismatch warning with the isolated TypeScript override while the test command exits zero; Rust emits an unstable target-feature warning for atomics. These warnings are disclosed, not converted into passing checks.

### Qualification changelog paragraph

Added executed Wasm host and SDK qualification: bounded ABI/ownership regressions, four compiled guest languages, all ten operations across success/error/retirement, real Worker trap/deadline containment and native WAMR lifecycle checks. Fixed protocol readiness, signed status admission, malformed module admission, failed-load cleanup, freestanding C++ receiver linkage, AssemblyScript abort resolution and finalizer output-budget enforcement. Embedded execution remains trusted/cooperative-only and physical platform qualification remains separate.

Firmware integration follow-up: the target owner forwarded warning-as-error failures from receipt `6426ffd8e9014fe691cf6ebfe3ebb897`. Plugin statements were separated at the reported misleading-indentation sites, and machine-intent field traversal now uses named arrays instead of initializer-list temporaries. Fresh native build receipt `a181d48240ca40f7b83e418fc5dac666` passes with `-Wall -Werror=misleading-indentation -Werror=dangling-reference`, verified remote cleanup, native/C codec checks and all four guest languages in push/pull lifecycle runs. Upstream WAMR still emits one unused-variable warning. Xtensa/ESP-IDF verification remains with the firmware lane.

## Wave 6 machine intents and plugin policy — 2026-10-15

The Wave 6 machine intents are reachable from a guest through `machine.request` and are gated by the existing grants: `set_override`, `set_z_offset`, `set_tool` and `set_work_offset` need `machine.output`, and `set_babystep` needs `machine.movement`. A plugin-owned authored view still cannot start or cancel timers, set state or issue machine requests (`permission_denied`). Source: `packages/plugins/src` (policy), test `packages/plugins/src/test/036-wave6-intents-unit.test.ts`. The grant table and the intent semantics are in `05-machine-services.md`.

## Wasm plugins on the ESP32-S3 panel — 2026-11-24

A guest built with the C SDK (`sdk/c/test/hello.c`, built by `sdk/test/compile-hello.sh`, `-mcpu=mvp`, 32 KiB stack, memory 6 pages initial and 32 maximum) loads by digest, draws, handles touch, retires and reloads on the round Waveshare ESP32-S3-Touch-LCD-1.85 and in QEMU.

### Start path

- The trust list is a digest allowlist: `CONFIG_SC_DEBUG_TRUSTED_PLUGIN_PACKAGE`, `_ID` and `_SHA256` name one package, plugin and module digest per firmware image. Every other module is refused with "Untrusted native execution denied" and nothing runs. On hardware the package (`demos/plugin-hello`) lives on the panel's SD card and is written through MTP; it is not embedded in the image. The emulator stages `demos/plugin-hello` only for the plugin scenario.
- The module is read from the package by path, checked against `max_module_bytes` (524288) and the declared memory pages, then instantiated by WAMR 2.4.4 (interpreter) in a 512 KiB PSRAM arena. Guest calls run on a dedicated worker thread (`sc_guest`, 32 KiB stack; the measured free stack after init and input is about 11.3 to 12.7 KiB).
- Unload (not Stop) erases the engine instance. `synchronize_lifetimes()` unloads active plugin scopes when the navigation stack depth drops back to the depth recorded at plugin start, and `plugin_start` prunes retired scopes and records before the 64/64/16 retention check. Before this change retired scopes accumulated until the retention limit refused new starts.

### Hang protection

A guest that never returns would stall the cooperative scheduler. The execution timeout (default 1 s on hardware, 20 s in QEMU) makes the host log `containment_unavailable` and stop the guest, but a pure interpreter loop cannot be interrupted. `Application::turn()` therefore watches `pump_busy_since_ms_` (set around `engine_->pump()`): after 25 s it logs "Guest worker busy for more than 25 s: restarting to recover" and calls `esp_restart()`. Verified in QEMU (log evidence) and on the panel (guest looped on a "previous" input; detection after about 25 s, back at the interface about 15 s later with no manual action).

### Denial path (verified on hardware and in QEMU)

The test guest asks for a sound tone and a read-only `machine.request` refresh without holding `sound` or `machine.*`. Both calls return `SC_DENIED` (-4) synchronously, the scene shows `sound:e4 machine:e4`, nothing is played and the machine is never contacted. The S3 local-only image keeps machine capabilities off regardless of SD content.

### Measurements on the round panel (dev image, local-only mode)

| Item | Result |
| --- | --- |
| Load/retire cycles | 98 of 100 clean, twice; PSRAM free flat across cycles (about 5.68 MB at boot, about 5.06 MB with a plugin loaded, which is the 512 KiB arena plus the module and scene) |
| Guest worker stack | 32 KiB; about 11.3 to 12.7 KiB free |
| Touch to frame (input admitted to frame finished) | about 18 ms for a press, about 24 ms for a release (debug trace ring, 256 records) |
| Looping guest | recovered with no manual reset (see above) |
| Oversized module (633,806 B) | refused cleanly (`core:content_too_large`), panel stays on the home screen and up; the next load attempt was refused ("One native plugin at a time") and the panel restarted itself a few seconds later (cause undetermined); after the restart the real module loaded normally |
| Memory growth | each page takes 64 KiB from the PSRAM heap; the device's own boot diagnostics after a crash reported `prev_stage=scheduler_allocation_failed`, `failed=1769480`, `atfail_free=3710336`, `atfail_largest=1671168`: the 27th page needed a contiguous 1.69 MiB while the largest free block was 1.59 MiB, so a fragmented heap can refuse well below the 32-page budget |

### Known limits and open items

- Rare self-restart every 35 to 66 load/retire cycles: cause not found (unverified; the S3 console is UART, so USB captures no panic output).
- A guest allocation the heap cannot satisfy was fatal for the whole device: the global allocation-failure boundary latched it. The guest pump now runs inside `OptionalAllocationScope` so that the refusal returns to the runtime. It is unverified on hardware: later images carrying it also carried other uncommitted work and never started their console, so the panel's last confirmed image does not contain the change (see the plan file).
- Development flashing needs the supervised confirm (`rescue_client.py supervise --seconds 60`, then `boot`); a restart before confirmation rolls the trial back.
