# Task 03 — Browser application, rendering and platform services

Status: browser-owned source and authorized executable host qualification complete, 2026-10-13. Source written, compiled, tested and run in isolated Chromium; hardware/deployment remain unverified. Exact evidence and limitations are in [the browser handoff](../implementation/03-browser-platform.md).

## Executable qualification continuation

The subsequent user goal authorizes browser tests, dependency installation, remote compilation and controlled execution. Source-only exclusions below describe the completed authoring grant. Hardware connections and deployment remain excluded.

- [x] Regression tests executed and reproduced browser failures repaired (34/34 passing, including WebSocket failure/retirement coverage).
- [x] Root dependencies locked; strict browser TypeScript and Vue production build pass remotely.
- [x] Desktop/390 px real-browser shell, package import, persistence and failure recovery verified (14 real Chromium assertions; screenshots inspected).
- [x] Executed evidence and remaining limits reconciled in the browser handoff (automatic-review retry authorized; final strict production check passes).

## Assignment

Build the browser side of Smoothie Control as a TypeScript application that loads future SD-style content packages, runs the shared interpreter, displays its resolved scenes, hosts the shared plugin service, and connects the machine service to browser-permitted transports. The browser is a real peer runtime, not a remote screenshot of the ESP32. The content, actions, navigation semantics and plugin API must agree with the ESP32 even when fonts and pixels differ.

Read [Task 01](01-shared-content-runtime.task.md), particularly **Frozen shared contract, version 0.1**, before writing source. That text is available immediately and is the interface specification; do not wait for Task 01's implementation to finish. Task 02 owns ESP32, Task 04 owns plugins, Task 05 owns the machine domain. Those files may appear while you work. Import the fixed public interfaces; never copy their code into the browser lane to get ahead.

The repository currently holds requirements, transcripts, hardware notes and a separate research viewer. There is no production web runtime to extend. `docs/research/panel-research/` is research-owned: do not reuse its viewer as production, alter its toolchain, consume its unfinished navigation graphs as product screens, or overwrite its assets. Earlier instructions postponing product implementation are superseded only for an explicitly assigned source-writing grant; writing this brief does not itself start implementation.

## Explicit rules and exclusions

- Write production source, dependency declarations and explanatory implementation notes. Do not compile, build, transpile, install dependencies, generate a lockfile, run tests, write tests or fixtures, typecheck, lint, launch a server, open a running application, exercise a browser API, request device permission, connect to a machine or actuate anything. No browser verification is performed during this grant.
- Source readback and cross-file signature inspection are permitted. Keep a separate **unverified** list for package installation, compilation, actual browser behavior, hardware communication, accessibility measurements and behavioral parity. No “working,” “passed,” or “production ready” claim follows from written source alone.
- Do not create actual screen YAML, menu trees, machine pages, sample content packages, fake telemetry, example dashboards or a preferred interface navigation model. The host shell may provide package selection, connection setup, appearance preferences, diagnostics, missing-content and failure recovery. These are platform operations, not a replacement product interface.
- Use Bun for future TypeScript tooling, Vue 3 for the shell, PrimeVue where a documented component fits, Pinia for shell presentation state, and Dexie for persistent browser state. Read the local TypeScript/Vue guides and relevant current official APIs before writing unfamiliar calls. No Node/ts-node/tsx instructions. Use Tabler icons where helpful. Exact version declarations must come from current upstream metadata, not guessed compatibility.
- Preserve dark mode and useful contrast. Semantic links navigate; buttons perform actions. Do not put implementation internals in ordinary user flows. Technical transport errors can be expanded in diagnostics while the user sees a concrete recovery instruction.
- You are one of five simultaneous writers. Do not revert other agents' changes or edit their production roots. No Git state changes, external messages, publishing, account changes, paid services or unrelated cleanup is authorized.

## Ownership, file tree and entrypoints

Own `web/**`, `packages/browser-platform/**`, root `package.json`, root `tsconfig.json`, root `bunfig.toml`, and additive `.gitignore` entries for the product. Own `docs/implementation/03-browser-platform.md` as the source handoff. Root package metadata must leave research scripts and any concurrently added legitimate work intact.

```text
package.json                         Bun private workspace declaration
tsconfig.json                        shared strict browser/ES module settings
bunfig.toml                          only needed Bun settings; no secret values
packages/browser-platform/
  package.json
  src/index.ts
  src/composition/create_browser_application.ts
  src/composition/effect_router.ts
  src/composition/event_pump.ts
  src/composition/session_registry.ts
  src/render/scene_renderer.ts
  src/render/node_reconciler.ts
  src/render/text_measurement.ts
  src/render/asset_cache.ts
  src/render/canvas_primitives.ts
  src/render/accessibility_bridge.ts
  src/input/pointer_adapter.ts
  src/input/keyboard_adapter.ts
  src/input/composition_adapter.ts
  src/input/gamepad_adapter.ts
  src/content/file_list_source.ts
  src/content/directory_source.ts
  src/content/http_package_source.ts
  src/content/package_repository.ts
  src/content/activation_store.ts
  src/storage/browser_database.ts
  src/storage/settings_repository.ts
  src/storage/diagnostic_repository.ts
  src/transport/serial_transport.ts
  src/transport/http_transport.ts
  src/transport/websocket_transport.ts
  src/transport/transport_registry.ts
  src/platform/audio_service.ts
  src/platform/visibility_service.ts
  src/platform/capability_inventory.ts
web/
  package.json
  index.html
  vite.config.ts                     configuration source only; never run it
  src/main.ts
  src/App.vue
  src/application.ts                 concrete composition, no domain rules
  src/components/RuntimeSurface.vue
  src/components/PackagePicker.vue
  src/components/ConnectionSetup.vue
  src/components/AppearanceSettings.vue
  src/components/DiagnosticsView.vue
  src/stores/shell.ts
  src/styles/tokens.css
  src/styles/shell.css
docs/implementation/03-browser-platform.md
```

Split files further by responsibility when useful; do not create parallel implementations with names like `new` or `v2`. A renderer or transport class may own resources and lifecycle. Do not introduce wrappers for every primitive value.

The workspace exports `@smoothie-control/browser-platform` from `src/index.ts`. Consume `@smoothie-control/contracts`, `@smoothie-control/core`, `@smoothie-control/machine`, `@smoothie-control/plugins`; each library owns its own package manifest. The root workspace lists `packages/*` and `web`, is private, and does not reparent the research directory. `web` consumes the browser-platform package through a workspace dependency. Do not generate or hand-invent a dependency lockfile.

Expose `create_browser_application(config: BrowserApplicationConfig): Result<BrowserApplication>` as this lane's public constructor. Its source API provides `mount(surface: HTMLElement)`, `select_package(selection)`, `request_connection(selection)`, `dispatch_input(event)`, `get_host_snapshot()`, and idempotent `dispose()`. Asynchronous public platform operations return a promise of `Result<T>`; translate those completions into portable service events through the event pump. Never return an unhandled promise from a component event handler. `mount` returns an unsubscribe/dispose resource, and repeated mounting first releases the previous surface.

`BrowserApplicationConfig` injects DOM window/document access, monotonic clock, browser API facades, storage repository and configured limits. Browser globals stay in adapters, not imported into portable core or machine modules. Browser-specific types live in this package; shared record types come from Task 01. Direct DOM listeners and observers have one owner and one cleanup path.

## Implementation order

1. [x] Read the frozen contract and claim only this lane's owned roots. Inspect current manifests immediately before editing.
2. [x] Write workspace declarations, browser-platform exports, typed configuration and service construction imports. Keep package scripts declarative; do not execute them.
3. [x] Implement the serial event pump, keyed effect routing and lifetime registry, with typed failure events for every adapter.
4. [x] Implement content-source adapters, bounded reads, repository storage, transactional activation and recovery.
5. [x] Implement text/image measurement, scene reconciliation, clipping, asset ownership, primitives and accessibility metadata consumption.
6. [x] Implement pointer, keyboard, text-composition and optional gamepad normalization and cleanup.
7. [x] Implement browser-capability inventory and serial/HTTP/WebSocket transport adapters; route requests only from the machine service.
8. [x] Connect plugin service/Worker integration, asset responses, scene updates, dialogs and audio through shared routing.
9. [x] Implement shell surfaces and preference persistence without inventing product screen files.
10. [x] Write lifecycle, visibility, disconnection, storage exhaustion and disposal handling; finish desktop/narrow-width CSS source.
11. [x] Read all owned source and neighboring public signatures. Resolve source-level wiring mismatches without compiling or launching anything.
12. [x] Write the source-only handoff with files, decisions, cross-lane dependencies, changelog paragraph and explicit deferred validation.

## Application composition and event routing

Construct the content repository and measurement port first; then core, machine and plugin services; then render/input/transport adapters. If construction fails, dispose previously created resources in reverse order and show a host-shell error. Services expose the Task 01 constructors and typed `dispatch`/`dispose`; do not invent browser-only mutations of their internal state.

All callbacks enqueue a typed event. The pump invokes one service at a time, gathers its ordered effects, then routes them. No callback recursively calls another dispatch in the same stack. Use a bounded queue with a fixed per-turn processing budget and yield with a browser scheduling primitive. Coalesce resize, pointer movement and replaceable telemetry updates by key; preserve activation, cancellation, completion, alarm and disconnect ordering. If a non-droppable queue fills, fail the originating operation visibly instead of silently losing it.

Maintain request routing records `{service_kind, origin_key, child_key, session_generation, terminal}`. A plugin machine request reaches Task 05 with the plugin capability context; machine completion returns to that plugin request, not to an unrelated core action with the same numeric ID. A core machine action returns `machine_completed{key,result,delivery_state}`. `snapshot_changed` updates the core and interested plugin subscribers through distinct events. Task 05 owns interpretation of delivery state.

Handle core `read_content` by reading the pinned package revision and returning `content_loaded` or `content_failed`. Handle core `render` through the renderer, `plugin_request` through Task 04, `machine_request` through Task 05, and `sound_request` through audio. Dialog effects use an accessible shell overlay and return the exact origin key. A dialog itself does not grant broader machine capabilities.

Map machine `open_transport`, `write_bytes`, `http_request`, `websocket_send`, `close_transport` to this lane's raw adapters. Return `transport_write_completed{key,accepted_bytes,delivery_state}` for local serial/WebSocket acceptance separately from received protocol data. Return `transport_data` for bytes and `transport_response` for HTTP metadata/body. Callers must distinguish browser API acceptance from a board acknowledgement and physical execution. A thrown API error always becomes `transport_error` with truthful delivery uncertainty.

Task 04 owns Worker creation and guest execution within its package. This lane supplies browser host services and integrates plugin effects; do not create a second Worker protocol or instantiate untrusted guests on the UI thread. Route `scene_changed` to core as `plugin_scene`, respecting package/plugin session identity. Route machine, sound, dialog and asset effects to their owners. Stop/dispose a plugin when its owner/session is retired; a late Worker message cannot revive a closed screen.

Do not start a plugin, connect a board or activate a package on page load solely because a saved preference exists. Restore display preferences and selected-package metadata; show an explicit pending selection/connection. Existing browser-granted handles can be listed without treating their existence as intent to actuate a machine.

Construct Task 01's exported PackageCoordinator and route its exact PackageEvent/PackageEffect unions. File inspection returns bounded bytes/digests; publication_result follows the IndexedDB transaction and durable readback. The manifest is excluded from its own digest inventory.

Only MachineIntent crosses content/guest boundaries. Derive actor identity from the live owner, mint/revoke an opaque host grant reference through local policy, and inject AuthorizationPort into Task 05. Reject serialized claims of grants, origin or confirmation. Plugin core_action/dialog_request routes to core plugin_action, state_request to plugin_state_request, and retire_scope to plugin_scope_retired plus cancellation of unsent children. Core request_completed/plugin_input route to plugin host_response/event. Sound/dialog/asset results retain their parent keys. Dispatch shutdown and drain effects before dispose; package retirement cannot erase an in-flight machine operation.

## Package acquisition and root confinement

Support three real input paths through the same `ContentSource` abstraction: user-selected file lists/directory trees, a previously stored validated package, and an explicitly configured HTTP(S) package root. Directory-handle APIs are optional enhancements behind feature detection; ordinary file input is the baseline. Do not imply a browser file picker provides unrestricted access to the physical SD card. File handles may be absent or revoked after reload.

Use the Task 01 path normalizer before indexing files. Strip only the explicitly selected directory's common root prefix; never flatten subdirectories. Reject duplicate paths, filesystem case collisions, traversal, NUL and unexpected absolute/URL paths. Respect exact Unicode filenames and package-relative resolution. A chosen file outside the package index cannot be read through a guessed path. Archive import is not required; accepting an unimplemented archive format returns unsupported instead of silently unpacking it elsewhere.

Read `package.yaml`, validate it through core contracts, and verify listed file lengths and SHA-256 digests before activation. Impose limits before full buffering; stream where the browser API and digest implementation permit it, otherwise reject oversized files before allocating. Digesting is a production implementation feature to write, not a validation job to run during this grant. Reject unlisted executable modules; retain source-relative diagnostic paths.

HTTP package acquisition uses a user-selected origin/root and an allowlisted manifest inventory. Resolve paths with URL APIs only after logical normalization, then recheck origin and root path; preserve percent encoding correctly. Reject redirects that escape the selected trust/root policy. Set bounded request timeouts, cap response bytes, and translate CORS, offline, HTTP and digest failures separately where the browser exposes evidence. Never leak configured machine credentials to a package host.

Do not promise that opening `index.html` through `file:` permits fetching sibling files or machine endpoints. The code supports picker-based content or future approved localhost/HTTPS hosting; launching that host is outside this grant. No automatic service worker is necessary. If one is later authorized, it must not cache mutable machine command responses or replay writes.

## Browser storage and activation

Use Dexie as a repository adapter with explicit plain records, not Vue proxies. Define stores for package metadata, immutable revisions, file blobs, activation records, settings and bounded diagnostics. Put compound primary keys and schema version declarations in one module. Serialize only selected primitive fields/arrays/blobs; do not deep-clone arbitrary reactive objects or persist live file/port/plugin handles as ordinary JSON.

Stage imported files under a new revision ID. Check all hashes and schema results before marking the revision ready. The activation transaction updates the current pointer and revision state atomically within IndexedDB; on failure, leave the old revision active. Never delete the previous revision before the pointer commits. Keep reference counts for live readers in memory; cleanup is explicit storage policy and does not remove a revision still pinned by a screen or plugin.

On startup, inspect incomplete staging records and treat them as inactive. A committed activation pointing at missing/corrupt files fails closed and offers the previous verified revision when available; it does not silently select arbitrary content. Schema migration is explicit and transactional, preserves user settings, and never reseeds an evolved database. A blocked upgrade exposes a close-other-tabs instruction without forcibly closing another page.

Handle storage quota, denied access, private browsing, eviction, transaction abort and unsupported persistent-storage APIs. A storage grant failure is not content corruption. Keep an ephemeral in-memory mode with a clear “not saved” status only if the complete bounded package fits configured memory; never claim persistence in that mode. Do not auto-delete arbitrary older user packages to make space. Provide explicit recoverable removal in a later user-driven management flow if implemented; this writing session does not delete real data.

Settings use versioned keys and defaults for theme, density, sound, selected package metadata and connection profiles. Never store passwords or authorization tokens in plain diagnostics. Toggle/select preferences save immediately; text/number preferences save after 600 ms, with saving/error state and explicit flush on orderly disposal. A failed save leaves the visible error until acknowledged or retried; optimistic UI state is not a durability receipt.

## Scene renderer and measurement

Render the immutable `RenderFrame` produced by core. The browser renderer must not run its own flex algorithm, evaluate bindings, select variants, determine action permissions or maintain a second navigation stack. Those are Task 01 responsibilities. Use positioned scene elements whose bounds come from core; CSS flex is acceptable for the host shell only.

Reconcile nodes by stable ID and kind. Reuse resources when compatible; replace kind changes atomically and release the old node's listeners/assets. Apply frame revision checks so a slow image decode from an old frame cannot replace a current image. A missing image produces a bounded placeholder and diagnostic; it does not shift focus unexpectedly or invent replacement imagery.

Use actual DOM text/input controls where they preserve semantic accessibility and the core interaction contract. Apply exact supplied bounds, overflow and clipping. Route edits as canonical text/input events, with the final committed value accepted by core. Avoid duplicate activations from native click plus translated pointer-up. Values and disabled states are read from the core frame, not inferred from element appearance.

For `canvas` draw nodes, implement the bounded declarative primitive set from Task 01 in a Canvas2D adapter. Save/restore clip state deliberately; reject nonfinite geometry and unsupported image/font handles. Use devicePixelRatio for backing resolution while preserving logical coordinates. On resize, retain the last complete frame until a new frame is available; never mix two frame revisions' transforms.

Text measurement uses resolved font/style and stable cache keys containing font role, text, wrapping width, scale and locale. Font loading invalidates measurement caches and requests a core relayout, rather than silently stretching positioned text. Missing fonts fall back predictably with a diagnostic. Text remains plain text; never inject package strings as HTML. Package vector graphics must be a restricted trusted representation or a safe decoder path; do not insert arbitrary SVG markup with scripts/event handlers into the DOM.

Asset cache keys include package revision and content digest, not only filename. Bound decoded pixel memory as well as compressed bytes. Revoke object URLs, close ImageBitmaps and release canvases/listeners after their last reference. A disposed frame cannot retain the entire package through an accidental closure. Image decoding cancellation means the result is discarded safely even when the underlying decoder cannot be interrupted.

Apply circular clipping for round viewport previews, with core-supplied safe bounds. Do not round the host shell itself unless the selected surface shape asks for it. Density, scale and resize changes become `viewport_changed`; the renderer does not select a research-derived default arrangement.

## Accessibility and input

Consume core accessibility metadata to set roles, labels, descriptions, values, disabled reasons and focus indication. Keep DOM and core focus synchronized through explicit focus events; hidden/disabled scene nodes cannot remain keyboard targets. A modal dialog captures focus and restores it to a still-existing invoking node when closed, otherwise to core's next valid target.

Pointer handling includes pointer capture, multi-pointer IDs, cancellation, lost capture and coordinate transforms. Translate viewport-relative client coordinates to logical scene coordinates using the current surface transform. A pointer down in one screen cannot activate a newly navigated screen on pointer up. Coalesce move events, preserve terminal events, and suppress redundant browser gestures only within the runtime surface and when necessary.

Keyboard adapter maps navigation keys to focus/activate/back/adjust according to the shared contract. Do not hijack text-editing keys while a text field or IME composition owns them. Implement composition_start/update/end and avoid issuing a machine-affecting activation for an intermediate composing Enter. Handle paste as text, not commands or HTML. Reject impossible/oversized text input with a visible reason.

Touch comes through Pointer Events; there is no separate uncoordinated touch action path. Wheel and joystick/gamepad inputs are optional adapters that emit normalized focus/adjust events with dead zones and bounded repeat rates. Gamepad polling, if implemented in production source, is owned by a requestAnimationFrame lifetime that stops on hidden/disposed surfaces; writing it does not authorize running it now. Hardware encoder behavior is represented by focus/adjust events, allowing later browser-connected devices without changing core.

Host shell CSS must describe both desktop and narrow 390 px layouts, keyboard reachability, scrolling and focus. These are source requirements; do not claim actual rendering or accessibility compliance before the deferred browser validation. Keep controls readable without fixed panel assumptions and respect prefers-reduced-motion.

## Browser transport adapters

### Capability inventory and consent boundaries

Feature-detect secure context, Web Serial, File System Access, IndexedDB, Worker, WebAssembly, audio and optional gamepad support. Explain unavailable capabilities rather than hiding them silently. A browser-supported API does not prove the particular machine endpoint is compatible. Store capability observations separately from board capabilities reported by Task 05.

`navigator.serial.requestPort()` must be initiated by a user gesture in the connection shell; `getPorts()` lists only already granted ports. Keep this code in a platform adapter that receives the gesture request, not deep inside an effect callback after the activation window is gone. Queue the user's intent, acquire the handle, then give Task 05 an opaque transport configuration/handle token. The token is process-local and cannot be supplied by a plugin or package.

The grant writes permission-handling source only. Do not actually request a port, microphone, filesystem directory or any new browser permission. No microphone feature is required for sound playback.

### Serial

Open only the explicitly selected port, using profile-provided settings. Do not guess universal baud rate, USB filter or board reset signals. Acquire one reader and one writer; maintain ownership through close/cancel/releaseLock paths. Forward chunks unchanged to Task 05; the browser transport never splits into G-code responses or assumes one read equals one line.

Bound transmit queue length and bytes. Write completion reports local acceptance of the requested bytes; if an exception leaves delivery uncertain, say so. Abort/disconnect does not imply the board failed to receive prior bytes. Task 05 decides whether any operation may be retried. Do not toggle DTR/RTS or reset the board implicitly on reconnect.

Clean up on disconnect, explicit close, visibility policy and application disposal. Browser page unloading may prevent graceful closure; on next load, show that the prior operation outcome is unknown. Never replay the prior session's command queue automatically.

### HTTP and WebSocket

Implement bounded fetch with AbortController, response status/body limits, optional profile-approved headers and exact HTTP method/path/body supplied by Task 05. WebSocket lifecycle forwards open/message/error/close with session generation; bound bufferedAmount and message size before enqueueing. Task 05 owns documented endpoint names, framing limits and firmware generation differences.

Cross-origin fetch needs the server's applicable CORS response. WebSocket uses an Origin handshake and server policy, not fetch CORS response semantics. HTTPS/mixed-content and browser local-network policy can independently block either route. A failed fetch often cannot reveal the precise reason: report the observed browser error and possible configuration checks without inventing a successful connection or exact diagnosis. `mode:no-cors` does not provide usable readable command responses; never use it to hide a failure. Do not disable browser security, accept invalid certificates, inject permissive headers into an unknown controller or proxy through a public service.

A local bridge/server is outside these five owned production roots and is not silently added as a sixth subsystem. Direct Web Serial and browser-permitted HTTP/WebSocket are implemented. Where the board/origin policy prevents browser networking, return an explicit transport capability limitation and preserve a future `TransportAdapter` extension seam. Do not label blocked HTTP access as a completed working HTTP connection. Firmware Task 02 can use the same profile through its native network adapter without browser CORS constraints.

Smoothieware generations differ materially. A profile may support only a subset of serial/HTTP/WebSocket operations; Task 05 reports unsupported operations. This lane must not turn a V1 telnet command into an invented HTTP endpoint, or assume V2 WebSocket command endpoints exist on V1. Avoid opportunistic simultaneous transports that violate the selected board's documented limits.

## Sound, dialogs, diagnostics and host shell

Sound playback requires a browser audio context that may be suspended until a user gesture. Queue only bounded current requests or return a recoverable `audio_gesture_required`; do not replay a backlog of obsolete alerts when sound becomes available. Support package-root sound assets and bounded tone descriptions with volume/duration limits. Mute affects playback, not alarm state. Dispose nodes and decoded buffers; no microphone permission is requested.

The host shell starts with an honest no-package state and a package picker. After content is selected, the core entry screen determines the interface. Connection setup configures named transport/profile settings and explicit connect/disconnect actions. Appearance settings select theme/density/sound; no product machine features are hardcoded into App.vue. A diagnostics view shows timestamped bounded records with human meaning, operation IDs, redacted context and recovery suggestions.

Structured diagnostic fields include component, operation, code, severity, session ID, request ID, monotonic time and optional package path. Preserve a small ring buffer and optional bounded persistent subset. Never log arbitrary command payloads, passwords, full file contents or raw guest memory by default. Repeated failures can be grouped without losing first/last occurrence and affected operation count. Export, if implemented, is an explicit user action producing a local download; no telemetry endpoint is part of this task.

On hidden pages, stop expensive rendering/gamepad work and throttle nonessential UI updates. Machine-service deadlines still use monotonic elapsed time and are re-evaluated on resume. Do not assume browser timers run reliably in the background or claim that the page provides real-time safety. Show stale telemetry when deadlines have elapsed. A physical emergency stop remains outside the browser.

`dispose()` retires sessions, unsubscribes listeners/observers, cancels readers/fetches/timers, closes transports owned by this application, disposes plugins, revokes assets and releases storage references. It must not close unrelated browser tabs, user devices owned by another app or another agent's development server. Failures in cleanup are captured without skipping remaining cleanup steps.

## Source completion and deferred validation

All checked items below mean **written and manually read**, not executed:

- [x] Root workspace and package manifests consistently reference the five declared packages without changing research tooling.
- [x] Every effect variant has a handler or a deliberate typed unsupported response; every async branch has success, failure, cancellation and disposal paths.
- [x] Machine mutation delivery uncertainty reaches Task 05; no transport adapter fabricates acknowledgements or retries uncertain mutations.
- [x] Content paths, revisions and activation records preserve confinement and old live readers; storage errors cannot silently corrupt active content.
- [x] Browser and firmware share core semantics; the renderer consumes core geometry rather than implementing a second layout/navigation engine.
- [x] No authored product screen package, fake machine data, test, build output or dependency installation was added.
- [x] Handoff lists exact source entrypoints, versions selected, unresolved external limits, other-lane imports and a root-changelog paragraph for Task 01.

Deferred after separate authorization: dependency resolution, compilation/type checking, browser startup, desktop/390 px visual checks, keyboard/IME/screen-reader checks, storage reload/eviction/upgrade behavior, Worker limits, real Web Serial and board-network behavior, and cross-target parity. Record these as unverified; do not run them during the source-writing grant. If source cannot support a required browser endpoint because of origin policy, make that limitation visible in the handoff rather than reducing it to an untracked TODO.

## Appendix: Documentation and source evidence

- Local requirements: `README.md`, `prompt.md`, `prompt.raw-transcript.json`, `CLAUDE.md`; shared implementation contract: Task 01; platform peer: Task 02; Wasm host: Task 04; machine policy: Task 05.
- Web Serial requires explicit browser permission and supplies stream/port primitives; it is not a machine protocol: [Web Serial specification](https://serial.spec.whatwg.org/) and [Chrome's Web Serial guide](https://developer.chrome.com/docs/capabilities/serial).
- URL and origin behavior, including opaque origins, constrain file-based package loading: [URL Standard origin](https://url.spec.whatwg.org/#origin) and [HTML browser/origin model](https://html.spec.whatwg.org/dev/browsers.html).
- Cross-origin failures are distinct from controller protocol failures: [MDN CORS non-HTTP origins](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/CORS/Errors/CORSRequestNotHttp) and [same-origin storage access](https://developer.mozilla.org/en-US/docs/Web/Security/Defenses/Same-origin_policy#cross-origin_data_storage_access).
- No SharedArrayBuffer requirement is introduced; its isolation requirements are not assumed: [Worker crossOriginIsolated](https://developer.mozilla.org/en-US/docs/Web/API/WorkerGlobalScope/crossOriginIsolated).
- Before writing unfamiliar framework APIs, read the selected versions' official [Vue](https://vuejs.org/guide/introduction.html), [PrimeVue](https://primevue.org/introduction/), [Pinia](https://pinia.vuejs.org/core-concepts/), [Dexie](https://dexie.org/docs/), [Bun workspaces](https://bun.sh/docs/install/workspaces) and [Vite](https://vite.dev/guide/) documentation. These links identify documentation to consult; no installed compatibility is established in this planning session.

## Appendix: Questions and chosen defaults

These are recorded implementation assumptions, not questions that block the five agents. Checked choices apply unless the user later changes them; do not pause for routine confirmation.

1. Which browser shell stack is used?
   - [x] Vue 3, PrimeVue, Pinia and Dexie with Bun tooling.
   - [ ] A later explicitly approved alternative stack.
   - [ ] Other: ___________

2. Does the browser run the same core semantics?
   - [x] Yes, the Task 01 TypeScript implementation.
   - [ ] Remote ESP32 screen streaming as an additional future mode.
   - [ ] Other: ___________

3. Who owns root workspace metadata?
   - [x] Task 03, preserving research tooling.
   - [ ] A coordinated ownership transfer documented before edits.
   - [ ] Other: ___________

4. What is the baseline package input?
   - [x] User-picked files plus validated stored packages.
   - [ ] Directory handles only, narrowing supported browsers.
   - [ ] Other: ___________

5. Must the app work through arbitrary file URLs?
   - [x] No unsupported sibling-fetch promise; use picker or approved hosting.
   - [ ] A separately specified packaged desktop wrapper.
   - [ ] Other: ___________

6. How are package paths resolved?
   - [x] Through the shared root-relative normalizer.
   - [ ] File-relative paths after coordinated contract revision.
   - [ ] Other: ___________

7. What database data is persisted?
   - [x] Explicit plain records and blobs with versioned schemas.
   - [ ] Memory-only mode, visibly marked unsaved.
   - [ ] Other: ___________

8. What if browser storage is denied?
   - [x] Explicit error or bounded visibly ephemeral mode.
   - [ ] Stop package loading until storage is available.
   - [ ] Other: ___________

9. How is a revision activated?
   - [x] Atomic database pointer switch after full validation.
   - [ ] A manually selected nonpersistent session revision.
   - [ ] Other: ___________

10. Should older packages be deleted automatically for space?
   - [x] No; report quota and preserve user data.
   - [ ] An explicit later user-configured retention policy.
   - [ ] Other: ___________

11. Who calculates node positions?
   - [x] Task 01 core; renderer consumes geometry.
   - [ ] Browser-native CSS layout, requiring parity redesign.
   - [ ] Other: ___________

12. How are canvas primitives rendered?
   - [x] Bounded Canvas2D adapter within core-provided boxes.
   - [ ] A later WebGL backend behind the same renderer interface.
   - [ ] Other: ___________

13. Can content insert arbitrary HTML or SVG markup?
   - [x] No; text and restricted asset representations only.
   - [ ] A separately reviewed trusted-content policy.
   - [ ] Other: ___________

14. Who owns Wasm Worker internals?
   - [x] Task 04; Task 03 supplies and routes host services.
   - [ ] A coordinated ownership transfer, never duplicate workers.
   - [ ] Other: ___________

15. Is SharedArrayBuffer required?
   - [x] No; copied/transferred messages suffice.
   - [ ] Optional later optimized transport with isolation requirements.
   - [ ] Other: ___________

16. When may a serial chooser open?
   - [x] Only from an explicit user gesture.
   - [ ] A previously granted handle may be explicitly selected instead.
   - [ ] Other: ___________

17. Should saved preferences auto-connect to a board?
   - [x] No; restore selection but require intent to connect.
   - [ ] A separately authorized managed-kiosk policy.
   - [ ] Other: ___________

18. Can the adapter infer successful machine execution from write completion?
   - [x] No; return local delivery evidence to Task 05.
   - [ ] Require protocol acknowledgement before a domain completion.
   - [ ] Other: ___________

19. What if HTTPS or CORS blocks board HTTP?
   - [x] Return an honest capability limitation.
   - [ ] A separately authorized local bridge, outside this grant.
   - [ ] Other: ___________

20. Should a public proxy be used for board requests?
   - [x] No; no third-party relay is introduced.
   - [ ] A separately reviewed deployment architecture.
   - [ ] Other: ___________

21. Which owner chooses firmware endpoints?
   - [x] Task 05 version-specific profiles.
   - [ ] A manually supplied profile validated by the same service.
   - [ ] Other: ___________

22. What happens on page resume after timer throttling?
   - [x] Recompute deadlines and stale telemetry from monotonic time.
   - [ ] Disconnect and require explicit reconnection.
   - [ ] Other: ___________

23. Can background browser timers provide emergency safety?
   - [x] No; expose limits and preserve physical safety separation.
   - [ ] Disable machine control whenever the page is hidden.
   - [ ] Other: ___________

24. How should text composition be handled?
   - [x] Explicit IME lifecycle without intermediate activation.
   - [ ] Read-only text inputs until a platform supports composition.
   - [ ] Other: ___________

25. How should resize affect a held pointer?
   - [x] Preserve session identity and cancel invalid captures.
   - [ ] Cancel all active pointers on every viewport change.
   - [ ] Other: ___________

26. What may App.vue hardcode?
   - [x] Host package/connection/preferences/diagnostics shell only.
   - [ ] Additional product pages only after research and authorization.
   - [ ] Other: ___________

27. How does audio become available?
   - [x] User-gesture-aware audio service with explicit blocked state.
   - [ ] Muted-only deployment profile.
   - [ ] Other: ___________

28. Should machine telemetry be sent to an external service?
   - [x] No telemetry endpoint in this task.
   - [ ] A separately authorized opt-in diagnostics service.
   - [ ] Other: ___________

29. What viewport source requirements are included?
   - [x] Desktop and narrow 390 px layouts with accessible input handling.
   - [ ] Additional sizes through the same responsive rules.
   - [ ] Other: ___________

30. What confirms this task is complete in the grant?
   - [x] Source and ownership readback; runtime validation remains unverified.
   - [ ] Later executed acceptance after separate authorization.
   - [ ] Other: ___________

## Appendix: Project history

- Requirements describe two runtimes reading common content; no product browser runtime currently exists.
- Panel-interface research and its local viewer are separate ongoing work, preserved by this assignment.
- 2026-10-13: the user requested five parallel source-writing briefs before research completion, explicitly excluding compilation/testing and actual interface-definition files.
- Browser permissions, origin policy and storage limits are evidence-backed constraints; successful source authoring must not be described as real connection or rendering proof.

## Appendix: Verbatim original request

ok now let's say this project got a "grant" of five different agents that can work on the project for free for the coming few hours, and we want them to do the most amount of work in that time (that means no wasting time compiling anything or testing anything, just write as much code as we can), cand we know we won't have the results of the "research" for a few days, so we want those 5 agents to work on things that we can do before we have the results of the research. this essentially means we can work on everything EXCEPT for the actual "files" that "define" the actual interface itself, like it's structure etc, but we can implement the framework, both the esp32 system and the web system, etc etc. now what I want you to do is break that work into 5 separate parts/tasks that can be worked on in parralel all of them. and then ofr each of those "parts", for each, create a docs/tasks/<nn>-<task-name>.task.md file that describes in extreme detail how to implement that task fully. please create these files, and then describe to me what you created.
