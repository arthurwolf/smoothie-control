# Task 02 — ESP32 platform, hardware adapters and firmware integration

Status: source grant and separately authorized software qualification complete; later circular-panel follow-ups are compiled, tested and flashed. Latest input correction passes167 sanitizer checks and13 SDK cases, with independent immutable-image digest verification. Hardware cached startup presents home at5.491seconds without SD. Physical navigation after the short-click correction and final text appearance remain unverified; documented touch address does not acknowledge. No machine connection or actuation is qualified. Historical source-only exclusions below apply to the original grant; authorized follow-ups are recorded at the end. Exact evidence and remaining limits are in [the implementation handoff](../implementation/02-esp32-platform.md).

## Assignment and source-only boundary

Write the ESP32 platform: board profiles, rendering, inputs, SD access, settings, transports, audio, content/firmware updates and native composition. It must interpret later interface packages without baking their menus into firmware.

When assigned, write production source only. Do not compile, build, install dependencies, generate binaries, run or write tests, type-check, lint, start servers/simulators, flash, connect to controllers, actuate machines or deploy. Do not replace installed tools. Read source/API documentation and inspect source wiring; report unexecuted stages.

Creating this brief is documentation-only. When assigned, the newer source-only grant supersedes older sequencing that deferred product source until research. It does not authorize research launch, publishing, purchases, account changes, external messages, Git mutations, branches or unrelated cleanup.

Do not author actual screen YAML, populated manifests, machine menus, navigation taxonomies, demo dashboards or screen bundles. Research determines those later. A built-in boot/error shell may identify the device and offer framework recovery, without becoming a proposed machine-control interface.

Use [Task 01's frozen shared contract](01-shared-content-runtime.task.md#frozen-shared-contract-version-01) immediately; this assignment starts alongside the other four. Missing library files are integration dependencies: continue owned source without copying their responsibilities.

## Existing evidence and important limits

The repository currently contains requirements and panel research, not a product firmware baseline. Read `README.md`, `CLAUDE.md`, `ESP32-S3-data.md`, `prompt.md` and the shared contract before writing. Preserve the existing research tree, its tooling and any concurrent edits.

The hardware note describes a Waveshare ESP32-S3 1.85-inch round 360 × 360 display, advertised 16 MB flash/8 MB PSRAM and optional touch. Exact purchased SKU, revision, touch fitment and schematic remain unverified.

Original non-touch, original touch and 1.85B boards differ. Original touch uses SD SPI/expander chip select; B uses four-bit SDMMC and different reset wiring. Profiles are not interchangeable. [Original touch](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85), [1.85B](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B).

The panel provides Wi-Fi, not an established wired Ethernet PHY. It can reach the controller's Ethernet HTTP service through the local network; future wired panel hardware needs a separate profile.

The current official V1 table lists Ethernet as optional on 3X/4X and standard on 5XC; confirm actual fitment. Task 05 owns protocol capabilities. [Smoothieboard V1 Ethernet specification](https://smoothieware.org/smoothieboard-v1-specifications#ethernet).

## Ownership and parallel integration

Own `firmware/**`, this task's checklist/history and `docs/implementation/02-esp32-platform.md`. Other agents write concurrently: reread before edits, preserve their changes and do not cross lane boundaries.

| Owner | Files consumed by firmware | What this task must not duplicate |
|---|---|---|
| Task 01 | `contracts/native/**`, `native/core/**`, `themes/**` | Contract types, YAML parser, validation, bindings, layout, navigation, focus policy, activation policy |
| Task 03 | Browser platform and workspace metadata | Browser implementation or root Bun/TypeScript configuration |
| Task 04 | `native/plugins/**` | Wasm engine integration, guest ABI, capability interpretation, guest execution |
| Task 05 | `native/machine/**` | Smoothieware framing, G-code, protocol profiles, machine state and action policy |
| Task 02 | `firmware/**` | All ESP-IDF setup, hardware/OS adapters and firmware composition |

Register ESP-IDF components `sc_contracts`, `sc_core`, `sc_plugins`, `sc_machine` from the existing relative paths specified in Task 01. Their public headers are `<smoothie_control/contracts.hpp>`, `<smoothie_control/core.hpp>`, `<smoothie_control/plugins.hpp>` and `<smoothie_control/machine.hpp>`.

Call native factories `smoothie_control::create_runtime`, `create_machine_service` and `create_plugin_service`; each returns its documented `Result<std::unique_ptr<...>>`. Services expose serial `dispatch(const Event&)` and `dispose()`. Do not introduce a second public factory naming scheme or platform-specific copies of canonical records.

Task 02 integrates all three services, queues, configuration and shutdown; no sixth integrator is assumed. Propose missing contract fields to their owner while continuing other work; never change shared contracts silently.

Own firmware root/component manifests, `sdkconfig.defaults`, `Kconfig.projbuild`, partitions and documentation. Library owners maintain their own manifests. Do not invent generated lockfiles.

## Intended file organization

Use this responsibility split; refine private filenames where implementation needs it without moving ownership boundaries.

| Path | Required responsibility |
|---|---|
| `firmware/CMakeLists.txt` | ESP-IDF project and explicit external native-component registration |
| `firmware/sdkconfig.defaults` | Documented source defaults, target constraints, bounded resource configuration |
| `firmware/Kconfig.projbuild` | Board selection, feature gates and operational limits |
| `firmware/partitions/` | Named 16 MB partition candidate and its rationale, no flashed artifacts |
| `firmware/main/` | `app_main`, dependency construction, service scheduler and lifecycle |
| `firmware/components/sc_platform/include/` | Platform-private adapter interfaces and ownership records |
| `firmware/components/sc_platform/board/` | Hardware profiles, resource validation, bus ownership and pin reservations |
| `firmware/components/sc_platform/display/` | Display bus, LVGL adapter, measurement, fonts, image decode and caches |
| `firmware/components/sc_platform/input/` | Touch, buttons, encoder and joystick normalization |
| `firmware/components/sc_platform/storage/` | SD mount, root confinement, immutable revisions and settings store |
| `firmware/components/sc_platform/transport/` | UART, HTTP and WebSocket I/O only |
| `firmware/components/sc_platform/audio/` | Bounded sound playback and board-specific output drivers |
| `firmware/components/sc_platform/update/` | Content publication, firmware OTA staging and boot confirmation |
| `firmware/components/sc_platform/system/` | Clock, structured diagnostics, power and shutdown |
| `firmware/docs/` | Hardware source references, configuration, resource ledger and integration notes |

Do not add a `screens/` directory with examples. Do not embed an imagined product package inside a C++ string to circumvent that exclusion. Public documentation may describe schema fields and adapter behavior without instantiating a product screen.

## Implementation order

- [x] Establish source manifests, board/profile records and the fixed native imports; declare component versions without installing them.
- [x] Implement bounded platform primitives: owned buffers, operation keys, fixed queues, monotonic clock, cancellation and error translation; physical allocation-failure boundaries and retained fault ownership inspected.
- [x] Implement hardware resource validation and startup/teardown for shared buses, display, inputs and SD; checked teardown retains failed handles and dependent owners.
- [x] Implement immutable content reads, settings persistence and recovery records around the canonical content contract.
- [x] Implement LVGL rendering and synchronous measurement for every canonical primitive; normalize every required input family, UTF-8 composition and owner-tagged editor commits.
- [x] Implement serial/HTTP/WebSocket adapters and resource-aware audio without protocol or machine-policy duplication.
- [x] Implement content update publication and firmware-update staging/activation source behind explicit configuration gates.
- [x] Wire runtime, machine and plugin services into the real firmware composition root and all completion routes. Package coordinator also assembled; publication/cancellation/deadline, dialog and administration correlations inspected.
- [x] Read back owned source, manifests and cross-lane signatures; write the source-only handoff and changelog paragraph.

These steps order this lane only. Implement production behavior, not empty adapters. Reject operations lacking verified hardware configuration while completing their surrounding transport, storage and lifecycle code.

## 1. Platform baseline and dependency decisions

Use ESP-IDF/C++17 and LVGL 9.2 APIs. Waveshare's original touch tutorial uses IDF 5.5.2 and requires at least 5.3.1. Pin dependencies from upstream metadata; source compatibility remains unbuilt. [Waveshare guide](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85/ESP-IDF), [LVGL display contract](https://docs.lvgl.io/9.2/porting/display.html).

Read required API/source without package installation, vendor-example execution, CMake/IDF invocation or toolchain downloads. Preserve copied-source licenses and distinguish borrowed drivers from project adapters.

Select `esp32s3`; profile flash/PSRAM mode and capacity explicitly. Compare detected resources with configured limits and report mismatches before enabling machine transports.

Reserve NVS, OTA metadata and two app slots using selected-IDF alignments/reservations. Document partition arithmetic; content stays on SD. An unbuilt image's fit remains unknown.

Use no public C++ exceptions or RTTI requirements. Translate `esp_err_t` at adapter boundaries to canonical `ScError` with a stable code, operation context and bounded diagnostic values. A low-level driver failure is not an automatic device restart.

## 2. Board profiles and shared hardware ownership

Define internal `BoardProfile`: SKU/revision, source links, SDK baseline, flash/PSRAM, display geometry/rotation/color order, buses, touch, SD, audio, input pins and power controls. Optional devices distinguish `present`, `absent`, `unknown`.

Pins record role, direction, active level, pulls, interrupts and conflicts. Buses record one owner and attached devices. Validate duplicates against actual sharing rules: shared I2C is legitimate; conflicting chip selects are not.

Default to `unconfigured`: no guessed GPIOs or machine connection. Selectable profiles require schematic/driver evidence. Reject incomplete profiles as `board_profile_incomplete`, naming missing fields before initialization.

Implement the original touch profile from its schematic and give B a distinct ID. Never clone wiring under another name. Missing primary evidence leaves that profile explicitly unsupported while shared-driver work continues.

Original touch lists ST77916, CST816, TCA9554 and SD SPI GPIO14/17/16 with EXIO3 chip select; B lists SDMMC GPIO12–17. Confirm each role before encoding it. [Original resources](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85/Resources-And-Documents), [B documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B).

Define bus acquisition/disposal order; never hold locks during service dispatch, network waits, whole-image decode or user callbacks. Serialize expander read-modify-write operations so devices cannot clobber one another's bits.

UART GPIO43/44 are documented on the original touch board but compete with its UART Type-C connection. Reserve the selected UART exclusively for the controller; keep debug logging off that stream. USB CDC and hardware UART are separate adapters with distinct wiring and configuration, not interchangeable names.

Do not add a hardware emergency-stop claim. A physical input can request a machine-service stop, but software transport and its panel are not a safety-rated stop circuit. Actual electrical interlock design lies outside this source assignment.

## 3. Composition root, scheduling and operation ownership

`FirmwareApplication` owns adapters, services, pinned packages and scheduler. Inject ports with explicit longer lifetimes; destroy services before their ports.

Startup order: validate configuration, allocate platform, display shell, recover settings, mount SD, recover/discover packages, construct services, activate selected package. Missing content leaves recovery usable and machine actions disabled; never invent or arbitrarily select a package.

One serialized loop dispatches `CoreEvent`, `MachineEvent`, `PluginEvent`. Tasks/interrupts/callbacks enqueue typed copied/transferred completions; they never dispatch or mutate services directly.

Respect the frozen FIFO rule: already-queued external events, effects in their returned order, then new completions in arrival order. Define per-turn event/byte/work budgets and yield to the OS after each budget. Coalesce only replaceable telemetry, pointer motion or render requests within the same session; never coalesce button releases, commands or terminal completions.

Track service kind, `RequestKey`, state, buffers, deadline and terminal status for every operation. Match the complete key/kind; release and diagnose stale results once, without applying them to a new screen or command.

Cancel unsent work; stop pending I/O where possible and preserve delivery uncertainty. Cancellation cannot reverse controller effects. Timeout/completion/shutdown races must produce one terminal event.

Core `read_content` effects use pinned package storage; `render` goes to the renderer; `machine_request` becomes a machine service request; `plugin_request` becomes a plugin service request; sound/dialog requests use platform adapters. Feed read results, dialog results and plugin completions back to their originating session.

Machine `open_transport`, `write_bytes`, `http_request`, `websocket_send` and `close_transport` effects execute only through transport adapters. Feed `snapshot_changed` into the core and permitted plugin subscriptions. Preserve request completion for the originating action rather than treating every snapshot as its acknowledgement.

Plugin engine execution and termination belong inside Task 04's service adapter. Route its external asset, scene, machine, sound and dialog effects through their actual owners. Every plugin machine request still passes Task 05's policy. Never give plugin code an IDF UART, socket, NVS or filesystem handle.

Implement orderly disposal: reject new work, cancel pending requests, retire sessions, stop guest work through Task 04, close transports, stop audio, retire frames, release package handles, unmount removable storage if safe, unregister callbacks and destroy hardware objects. Partial startup uses the same ownership-aware cleanup path.

The canonical contract now also exports `create_package_coordinator`; instantiate and route PackageEvent/PackageEffect alongside the three services. Storage handles inspect_file/publish and returns file_inspected/publication_result only after bounded reads/digests/durable readback. Exclude package.yaml from its own digest inventory.

Machine actions arrive as MachineIntent. The composition root derives origin from a live owner, attaches a host-minted grant_ref and calls Task 05 with MachineRequest; no screen or guest can supply authority. Inject AuthorizationPort and enforce revocation at use time.

Return transport_write_completed for serial/WebSocket acceptance, separate from protocol replies. Route request_completed with delivery_state through the parent/child key table to core machine_completed or plugin host_response. Plugin core_action/dialog_request becomes core plugin_action; state_request becomes plugin_state_request; retire_scope becomes plugin_scope_retired plus cancellation of unsent work. Forward core plugin_input to PluginRequest.event. Sound/dialog/asset results preserve the original key. Drain shutdown effects before disposal; never free guest resources still executing or discard a possibly delivered machine outcome on package change.

## 4. Memory, clock and diagnostics

Budget internal RAM, DMA buffers, PSRAM, stacks, scenes, assets, plugins and queues. Check limits before allocation; overflow returns `resource_limit` without an allocation/reset loop.

Separate DMA/internal buffers, PSRAM-eligible assets, owned event payloads and long-lived services through capability-aware allocators. A PSRAM pointer alone proves no DMA suitability.

Pool/reserve frequent events and reserve completion/error capacity. Queue overflow retires or resynchronizes the affected stream explicitly; never silently discard arbitrary machine bytes or release events.

Provide range-safe monotonic milliseconds; handle wrapping before service dispatch. Optional RTC/wall time and NTP loss never alter deadlines, repeats or timeouts.

Diagnostics record operation, service, profile/revision, code and bounded details; redact secrets. Use a bounded RAM ring and explicit export, not continuous high-rate flash logging.

Expose resource/lifecycle diagnostics without a product screen. Watchdog ownership reflects required progress; failures must not reconnect or replay machine mutations automatically.

## 5. SD storage and package revision handles

Mount through the profile's SPI/SDMMC adapter. Distinguish `absent`, `mounting`, `ready`, `read_only`, `failed`, `removed`. Never autoformat. Bound retries without blocking rendering.

Expose read/stat/list/open using `ContentPath` and pinned revision. Core normalizes; platform enforces physical root and mount identity. Reject traversal, NUL, case collisions and escaping/unsupported links.

Build a bounded index to detect FAT filename collisions. Preserve case-sensitive contract identity and UTF-8 spelling; never silently lowercase or Unicode-normalize names.

Read bounded chunks under effect/global ceilings. Compare actual length with metadata; handle truncation, growth, media errors and cancellation. Check limits before allocation.

Revision handles own descriptors and pin files. Removal fails reads/opens; copied assets may remain visibly stale. Never retain dangling `FILE*` handles or report removal as empty-file success.

Scan/hash on storage work, outside measurement and dispatch. Stream SHA-256 into immutable metadata for Task 01; integrity does not prove publisher identity.

Version NVS settings for board/package selection, theme/density, input calibration, network and machine endpoint. Separate credentials from ordinary records and exported diagnostics.

Debounce explicit settings requests; validate and commit through staged/versioned or IDF-supported atomic records, with durable readback. Preserve unsupported future versions and report fallback rather than erasing them.

## 6. Display driver, renderer and synchronous measurement

Keep profile-backed panel initialization/transfers separate from LVGL. Hardware owns reset, orientation, inversion, color order and backlight; never borrow register sequences from unrelated controllers.

Use configurable bounded partial buffers. RGB565 360 × 360 costs 259,200 bytes; two 360 × 36 buffers cost 51,840 bytes. These estimates establish neither available DMA memory nor throughput.

Retain each flush buffer through DMA completion. Call `lv_display_flush_ready` once when reuse is safe, including error cleanup. Assign RGB565 conversion/byte-swap ownership explicitly.

One UI owner mutates LVGL objects; driver callbacks only signal it. Bound handler/event-loop work and document lock/order if separate tasks are necessary.

Consume immutable `RenderFrame` values with stable-ID reuse and retirement cleanup. Core owns visibility/layout/focus/actions; LVGL must not recompute conflicting behavior.

Implement every canonical kind: container, text, image, icon, button, value, progress, toggle, number input, text input, list and canvas. Render resolved geometry/style and reflect enabled, selected, busy, error and focus states. Missing primitive support is an explicit diagnostic, never silent disappearance.

Text/key/composition edits return to core state. Widget callbacks never issue machine commands. Provide bounded text entry only when canonical input/dialog data requests it.

Draw bounded rect/rounded-rect, line/polyline, circle/arc, text and images in order with balanced clipping. Honor core round clipping/safe regions without masking layout defects through global rescaling.

`MeasurementPort` synchronously measures available fonts/image metadata with bounded work. Preload dependencies; absent metadata uses documented placeholder metrics and triggers relayout when available.

Key caches by revision/path/digest/decode parameters. Cap bytes/count including pinned assets; evict only unused entries. Matching filenames do not imply matching revisions.

Decode selected PNG/JPEG/bitmap formats through pinned dependencies with dimension/byte ceilings. Specify vector/icon and font subsets; reject unsupported SVG, scripts and external resources.

Map Task 01's theme tokens to native rendering. Provide glyph fallback, legible disabled text and non-color-only focus; keep dark themes dark.

## 7. Touch, encoder, buttons and joystick

Normalize each device into canonical `InputEvent` records with monotonic timestamps, source identity, repeat flag and calibrated logical coordinates. Do not pass raw GPIO interrupt timing or native LVGL events across the core boundary.

Touch uses profile-defined controller/I2C/interrupt/reset wiring. Apply calibration/rotation once; cancel out-of-bounds or lost presses on device/session changes.

Debounce through elapsed-time state. Map press/release and activate/back/adjust explicitly; establish boot baseline, bound repeats and cancel them on focus/session changes.

Decode quadrature with bounded transitions, direction/detents/error handling. Coalesce only within one focus/session; presses use button handling. Core chooses focus, scroll or value adjustment.

Profile digital/analog joystick axes and valid ADC pins. Implement dead zones, calibration, saturation and bounded repeats; unavailable hardware returns `input_unavailable`.

Profile extensions support external controls with pin-conflict checks. Absent/unknown controls stay disabled; framework support does not imply onboard fitment.

Core owns hit-testing, modal capture, focus, filtering and activation. LVGL input only adapts into that path; one physical press produces at most one activation.

## 8. Serial and network transport adapters

Implement canonical `serial`, `http`, `websocket` I/O and completions. Task 05 alone owns G-code, response framing, measurements and machine retry policy.

UART config specifies controller/pins/baud/framing/flow control/buffers. Validate reservations; do not probe baud, share logging, toggle reset or infer electrical compatibility from connector labels.

Preserve arbitrary serial chunks, order and timestamps. Report overflow/framing/parity/break errors; leave line assembly and UTF-8 interpretation to Task 05.

Writes retain keys/buffers through completion. Track `not_sent`, `partially_sent`, `sent_unacknowledged`, `outcome_unknown`; local acceptance is never machine acknowledgement.

Configure Wi-Fi station lifecycle from settings. No implicit captive portal/open access point/default password. Network recovery never authorizes machine-command replay.

HTTP uses selected host/port and bounded requests from machine/update services. Cap responses, redirects, timeouts and concurrency; preserve status and post-upload delivery uncertainty.

Default redirects to the selected authority; never forward credentials across hosts. Separate update/controller destinations. Validate HTTPS certificates; plain LAN HTTP is an explicit endpoint property.

WebSockets provide open, ordered sends, complete text/binary messages, close/errors. Enforce Task 05's framing restrictions and per-message/aggregate bounds; do not silently fragment commands.

Task 05 distinguishes Smoothieware V1 from V2. V2 documentation describes `/command` and `/upload` WebSockets; V1 HTTP/telnet hazards mean no universal HTTP command endpoint can be assumed. Expose unsupported capability truthfully instead of inventing a URL or opening parallel protocols behind the service's back. [Smoothieware network documentation](https://smoothieware.org/network).

Idempotent close retires callbacks/buffers and emits one terminal result. Reconnect starts a new session; never relabel old bytes. No endpoint scanning, discovery or real connection occurs during this grant.

## 9. Audio and platform dialogs

Implement a bounded audio service for canonical `sound_request` records: packaged short audio assets and simple tones where the profile supports them. Use the verified board codec/I2S/PWM path; an unknown audio circuit returns `audio_unavailable` without driving guessed pins.

Decode/stream sound off the UI work path, cap duration, buffer bytes and concurrent voices, and make stop/disposal idempotent. Apply theme/user volume preferences and mute before starting output. A sound must not delay a stop request or hold the SD bus through playback.

A platform dialog is a framework-owned modal request with an operation key, canonical content, explicit choices and one terminal result. It follows core modal/input rules, survives redraw safely and is cancelled on package/session disposal. It is not a hardcoded future machine navigation route.

Permission-sensitive requests such as selecting a connection or approving an update pass through explicit host policy and framework dialog state. Do not turn all ordinary input into approval prompts; use the canonical capability/authorization context and return clear denial when policy disallows an operation.

## 10. SD content update implementation

Implement the actual storage side of Task 01's activation coordinator, not just an empty update interface. Accept a bounded file stream/import request into a new staging revision with a transaction ID; do not overwrite active files in place or activate on the first successful download.

Check storage availability, estimated bytes and configured limits before staging, then enforce actual byte totals while streaming. Verify every listed file's length/digest and content type through the canonical validator; exclude unlisted executable content. Cancelled or failed imports retain the previous selected revision.

Store revision directories separately from a small activation record. Use a two-record generation/checksum scheme or an equivalently documented recoverable journal; write candidate files, flush where supported, write the candidate record, validate it, then publish the selection. Never call a FAT rename sequence unconditionally power-loss atomic.

On boot, inspect both selection records and revision integrity; select the newest complete valid generation or the previous valid one. Missing/truncated records, removed cards, failed writes and incomplete staging must lead to a known recovery state. Do not erase evidence or format the card to make recovery appear successful.

Core validation chooses an `ActivationPlan`; the platform implements durable publication and reports its result. The active core/plugin sessions pin the old revision until disposed. New sessions use the new revision; clean up unreferenced staging/revisions only through an explicit bounded retention policy that never deletes arbitrary user folders.

Integrity hashes do not establish trust for new executable plugins. Require an explicit import/update authorization and plugin-capability policy; optionally support an externally configured signature verifier without inventing keys or implying signatures are already deployed. Reject unattended execution of a newly imported plugin merely because its checksum matches its manifest.

Provide streaming local/import and configured network-source adapters as source only. No default vendor update endpoint, automatic background fetching, live file transfer or package import is performed now. Record the source URL/identity and digest without copying credentials into metadata.

## 11. Firmware OTA source and rollback lifecycle

Implement a separate `FirmwareUpdateService` around the selected ESP-IDF OTA APIs. Content update success never implies firmware update success. Its states include idle, receiving, verifying, staged, activation_requested, reboot_pending, pending_boot_confirmation, confirmed, failed and rollback_detected.

Write only the inactive app slot selected through the documented IDF API; reject updates if partition metadata, board target, available capacity, image metadata or configured trust checks are incompatible. Stream with bounded buffers, checked byte counts and digest verification; abort cleanly on interruption or cancellation.

A complete received image is staged, not active. Require a distinct authorized activation request before changing the boot partition, and a separate safe reboot decision from application lifecycle policy. Do not reboot a physical machine, panel or host during this grant. Defaults disable firmware reception and activation until the exact profile and trust policy are configured.

Use IDF image validation plus a configured authenticity policy appropriate to the selected release. Never describe an unsigned checksum as a signature. Do not generate production signing keys, burn eFuses, enable irreversible anti-rollback settings or silently change secure-boot configuration; represent missing policy as `update_trust_unconfigured`.

Source should handle pending image confirmation through the IDF rollback mechanism: boot into a restricted startup state, establish defined local initialization conditions, and only then mark valid. Do not mark a new image valid immediately on entering `app_main`, or treat an arbitrary timer as proof of health.

The source-level confirmation condition requires configuration validation, scheduler operation, required storage/display initialization, service construction and recovery-record readability. It does not open a machine connection or send a command. The exact operational qualification remains unverified until a later authorized hardware phase.

If boot rollback occurred, preserve a concise diagnostic with image identity/version and reason when available, retain previous settings/content compatibility, and do not loop into automatic reinstallation. A downgrade/schema migration needs an explicit compatibility check; future settings must not be destructively rewritten by old firmware.

Document selected OTA API lifetime rules and partition assumptions from [ESP-IDF 5.5 OTA documentation](https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32s3/api-reference/system/ota.html). Do not leave firmware updates as a vague TODO solely because live flashing is excluded; the production state machine and adapters are the deliverable, with configuration gates and qualification limits stated.

## 12. Recovery shell and lifecycle behavior

Implement a small platform recovery shell independent of SD: status text, readable error detail, selected hardware/profile identity and bounded recovery choices relevant to missing content/configuration. It must work without a plugin engine or machine connection and must not become a specimen product menu.

A recoverable content error keeps the last valid visible frame where possible and reports the unavailable operation. A fatal display error may use serial diagnostics on a non-machine debug channel. Do not indicate that a machine stopped merely because the panel lost its display, network or card.

Sleep/backlight behavior is configured separately from machine state. Dimming may preserve services; deep sleep requires explicit lifecycle policy and must close/retire connections rather than silently freezing a possibly active controller session. Waking never replays a pressed input or queued action.

No global reset on ordinary mount failure, plugin trap or network loss. Isolate the affected service, preserve useful diagnostics, and expose the exact state. Plugin termination cannot reverse commands already delivered; panel restart cannot establish the controller's physical state.

## Source readback and completion requirements

- [x] Every planned platform module has production implementation or a narrowly documented unsupported hardware/profile capability; no broad placeholder adapters masquerade as complete support.
- [x] Native public headers and factory names match Task 01; the firmware composition registers all four external components and connects every event/effect route.
- [x] Renderer behavior covers every canonical primitive, input adapters cover every required family, and no platform layer duplicates layout/navigation or machine protocol logic.
- [x] Hardware profiles cite exact sources, reject unknown wiring and expose reserved-pin/driver ownership; the purchased board remains unqualified until identified.
- [x] SD reads, content activation records, settings persistence and firmware inactive-slot updates have explicit failure/recovery paths in source. Read-only/remount and publication commit-boundary changes inspected.
- [x] Every asynchronous callback retains operation/session identity, buffer lifetime, a bounded queue and one terminal path; shutdown releases registered resources.
- [x] No actual product screen definitions, generated lockfiles/binaries, tests, package installations, running services, device connections or deployment artifacts were created.
- [x] Handoff lists files, implemented capabilities, missing cross-lane source if any, exact dependency/profile assumptions and all unexecuted validation stages.

### Source history — 2026-10-13

Source authoring started approximately03:41 UTC with a four-hour deadline07:41 UTC. Final clock observation was09:17:48 UTC; authoring stopped immediately on discovering the exceeded deadline. That stop produced a partial handoff, not goal completion. At that point the remaining source items were native editor composition events, graceful physical allocation failure, error-aware cleanup ownership beyond transport/SD, final correlation/terminal audit, and readback of the latest storage/renderer changes. Full file/evidence/dependency/resource/changelog details are in `docs/implementation/02-esp32-platform.md`. The source-only exclusions were preserved; no source was compiled, tested or run.

The user then explicitly instructed “ignore the 4 hour thing,” removing the authoring deadline. Continued source work implemented UTF-8 composition and typed editor commits, scrolling native modal choices, fixed queue slots and physical allocation-failure boundaries, checked driver/global-LVGL/NVS/OTA cleanup, exact dialog/admin correlation, distinct abort-control keys, and atomic publication-versus-cancellation/deadline ownership. Post-commit write/readback failures preserve an explicit unknown selection outcome, and shutdown settles committed publication before retiring its coordinator. The final source checklist above is now satisfied by inspection; no cross-lane source implementation is missing. Declared SDK/managed dependencies and reviewed WAMR source remain uninstalled, and purchased-board identity/electrical behavior, compilation, memory fit, runtime behavior, power-loss recovery and OTA qualification remain unverified. No product screens/packages or research files were authored or changed.

Read files and compare signatures/manifests by inspection only. Do not turn this checklist into a test suite or run a build to obtain confidence. Source review can establish intended wiring and completeness; it cannot establish compilability, timing, electrical compatibility, flash fit, crash recovery or operational safety.

In `docs/implementation/02-esp32-platform.md`, include a feature-to-file map, chosen source dependency versions, board evidence table, resource estimates, event ownership summary, integration gaps and a precise Added/Changed/Fixed paragraph for Task 01's root changelog consolidation. State “not compiled, not tested, not flashed, no machine connection performed.”

Later separately authorized validation will need native build/link checks, actual board identification, display/input/storage qualification, power-interruption recovery, transport behavior and OTA rollback qualification. Record that obligation without adding executable commands or expanding the current grant into validation work.

## Separately authorized executable qualification — 2026-10-13

- [x] Resolve all canonical native component aliases through executed fail-before/pass-after path checks.
- [x] Compile and run production firmware host boundaries remotely with ASan/UBSan:1632 checks passed in one full-suite receipt `b91003de59a2415d83363c547eb5473f`, including transport/display ownership; remote cleanup verified. Subsequent present.cpp extraction passes60 focused checks in receipt `aea6c546f5c34513a5f9d28f2fa46349`; cleanup verified.
- [x] Exercise real filesystem selection/publication recovery, imported identity admission, signed approvals, OTA route ownership, NVS codec policy, grants, profiles, input normalization, endpoint parsing, importer finish/seal and network lifecycle; test doubles and hardware limits are explicit in `firmware/tests/README.md`.
- [x] Execute seven tooling Python tests, including component aliases, runner/hash/restart boundaries and rejection of incomplete/duplicated emulator suites; no network or compiler involved.
- [x] Complete ESP32-S3 compile/link and partition fit pass in receipt `17b6390ab55f4c92a7a736ecff90c2a7`; canonical core132 native/140 TypeScript tests pass in receipt `e8161df0434144358bc1aea0ed00da29`.
- [x] Build and execute the SDK Unity app in ESP32-S3 QEMU: receipt `af76da78055f4eaf839e9c94ccfe76b1`, eight tests, zero failures; target allocation/executor, endpoint capabilities, mbedTLS approval and real headless LVGL drawing executed; cleanup verified. Whole-application and peripheral emulation remain separate.
- [x] Qualify executor saturation/drain/restart and100 submit-versus-stop races:277 focused sanitizer checks passed in receipt `5e182669f3284f5e8ab5b1694deadd46`.
- [x] Qualify renderer/editor/dialog and transport callbacks, including display completion: full host receipt passes59 interaction,130 transport and60 display checks; eight-case SDK receipt executes real headless LVGL drawing and target cryptography. Explicit doubles and physical-device exclusions remain documented.
- [x] Dispatcher cleanups verified; completed attempt/core-test intermediates and locked remote dependency cache removed. Final compiled application artifacts remain in marked scratch; no installation destination is authorized.
- [x] Reconcile final image size (2764384 bytes,62% OTA-slot free), coverage and peer dependencies. No software dependency remains; purchased-board/physical OTA/SD/power-loss gates remain explicitly unverified and outside this validation goal.

## Appendix A — Focused documentation and implementation cautions

- [Waveshare original touch hardware](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85): board identity, peripherals and original pin assignments; not proof of the purchased SKU.
- [Waveshare original ESP-IDF guide](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85/ESP-IDF): documented SDK baseline and vendor component context; do not execute the examples.
- [Waveshare schematics and resources](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85/Resources-And-Documents): resolve exact pin roles and revision differences before writing a selectable profile.
- [Waveshare 1.85B](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B): a separate hardware design, especially SDMMC and reset wiring.
- [LVGL 9.2 display port](https://docs.lvgl.io/9.2/porting/display.html): partial buffers, display flush completion and reuse lifetime.
- [ESP-IDF filesystem considerations](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/file-system-considerations.html): FAT suitability and power-loss limits; document actual selected-release behavior.
- [ESP-IDF SD-SPI host](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/sdspi_host.html): per-device chip selects and shared-host coordination; use the pinned-release API when coding.
- [ESP-IDF UART reference](https://docs.espressif.com/projects/esp-idf/en/release-v5.2/esp32s3/api-reference/peripherals/uart.html): byte-stream and driver-event concepts; confirm exact signatures against the chosen 5.5.2 source.
- [ESP-IDF OTA reference](https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32s3/api-reference/system/ota.html): inactive partitions, validation, pending confirmation and rollback; no runtime qualification implied.
- [Smoothieware network documentation](https://smoothieware.org/network): version-specific services and V1 concurrency hazards; Task 05 interprets them.

## Appendix B — Recorded defaults and nonblocking questions

These are documented decisions for the assigned implementation agent, not a request for the user to answer thirty questions before work begins. Proceed with the checked choice. Change a choice only when stronger source evidence or a new user instruction requires it, and record the consequence without silently changing shared contracts.

1. Which files does this agent own?
   - [x] `firmware/**`, its own task checklist/history and its implementation handoff.
   - [ ] Also edit portable libraries and root JavaScript manifests.
   - [ ] Other: ___________
2. Which hardware profile starts selected?
   - [x] Unconfigured; no guessed GPIOs or machine transport is activated.
   - [ ] Assume every 1.85-inch board has the original touch pin map.
   - [ ] Other: ___________
3. How are original and B board variants represented?
   - [x] Separate profile identities with independently sourced wiring.
   - [ ] One profile with a cosmetic product-name switch.
   - [ ] Other: ___________
4. What is the native framework language?
   - [x] C++17 with the canonical portable native service APIs.
   - [ ] Reimplement the core entirely inside platform callbacks.
   - [ ] Other: ___________
5. Which initial display backend is planned?
   - [x] LVGL 9.2 adapters consuming resolved core frames.
   - [ ] Independent LVGL screen/navigation definitions.
   - [ ] Other: ___________
6. How is display buffering selected?
   - [x] Bounded configurable partial buffers with explicit DMA ownership.
   - [ ] Assume advertised PSRAM permits unrestricted full-frame buffering.
   - [ ] Other: ___________
7. Who owns layout and focus semantics?
   - [x] Task 01's core; native rendering follows its resolved frame.
   - [ ] Let each platform widget determine its own behavior.
   - [ ] Other: ___________
8. What happens when the SD card cannot mount?
   - [x] Preserve the card and display a framework recovery state.
   - [ ] Format it automatically and create a demo package.
   - [ ] Other: ___________
9. How are content references resolved?
   - [x] Canonical package-root paths plus physical adapter confinement.
   - [ ] Relative to whichever YAML file requested the asset.
   - [ ] Other: ___________
10. How are package revisions updated?
    - [x] Stage immutable revisions and publish a recoverable selection record.
    - [ ] Overwrite active files as each download completes.
    - [ ] Other: ___________
11. Where do device settings live?
    - [x] Versioned NVS records separate from removable content.
    - [ ] Mix credentials into the selected screen YAML.
    - [ ] Other: ___________
12. What identifies asynchronous operations?
    - [x] Canonical service kind and full session/request key.
    - [ ] A reused numeric request counter without a session.
    - [ ] Other: ___________
13. How can callbacks change service state?
    - [x] Enqueue typed completions for one serialized dispatcher.
    - [ ] Dispatch recursively from interrupts or network callbacks.
    - [ ] Other: ___________
14. What happens to obsolete completions?
    - [x] Release their resources and discard retired-session results explicitly.
    - [ ] Apply them to whichever screen is currently visible.
    - [ ] Other: ___________
15. Who parses Smoothieware responses?
    - [x] Task 05; platform transports preserve ordered bytes and metadata.
    - [ ] Each UART/HTTP driver implements its own G-code parser.
    - [ ] Other: ___________
16. Which controller UART baud is assumed?
    - [x] None; configuration supplies an evidenced controller-specific value.
    - [ ] A universal baud is silently selected for every firmware version.
    - [ ] Other: ___________
17. Can debug logs share the machine UART?
    - [x] No; channel ownership prevents debug bytes entering the controller stream.
    - [ ] Yes, with a human-readable prefix.
    - [ ] Other: ___________
18. How does the panel reach a controller's Ethernet HTTP service?
    - [x] Through a configured local network, using the panel's available network hardware.
    - [ ] Assume the named ESP32 board includes an Ethernet PHY.
    - [ ] Other: ___________
19. Are V1 and V2 HTTP protocols interchangeable?
    - [x] No; implement transport only and obey Task 05's versioned capabilities.
    - [ ] Send V2 WebSocket paths to unknown or V1 firmware.
    - [ ] Other: ___________
20. What does successful transport write completion mean?
    - [x] Local acceptance with truthful delivery classification, not machine execution.
    - [ ] The requested physical action completed successfully.
    - [ ] Other: ___________
21. Are interrupted machine mutations resent automatically?
    - [x] No; preserve unknown delivery outcome for the machine service.
    - [ ] Retry every write after reconnecting.
    - [ ] Other: ___________
22. Which physical input families receive adapters?
    - [x] Touch, encoder, buttons and joystick, enabled only by valid profiles.
    - [ ] Touch only until final menus are designed.
    - [ ] Other: ___________
23. What owns input repeats and cancellation?
    - [x] Bounded device normalization plus core session/focus semantics.
    - [ ] Independent widget callbacks with retained press state across screens.
    - [ ] Other: ___________
24. What happens when the audio circuit is unknown?
    - [x] Return an explicit unavailable capability while retaining the audio service source.
    - [ ] Drive likely pins from a similar vendor board.
    - [ ] Other: ___________
25. Does a manifest checksum authenticate plugin code?
    - [x] No; import authorization and plugin capability/trust policy remain separate.
    - [ ] Yes; matching bytes are automatically trusted to run.
    - [ ] Other: ___________
26. Is firmware OTA implemented in this source assignment?
    - [x] Yes, with inactive-slot staging, rollback lifecycle and disabled unconfigured activation.
    - [ ] Leave the entire feature as an unimplemented placeholder.
    - [ ] Other: ___________
27. May the agent generate keys or change secure-boot eFuses?
    - [x] No; missing trust configuration produces an explicit unavailable state.
    - [ ] Generate production keys and enable irreversible hardware settings.
    - [ ] Other: ___________
28. What is allowed in the built-in recovery shell?
    - [x] Framework status, errors and bounded setup/recovery actions.
    - [ ] A complete proposed CNC menu hierarchy and demo dashboards.
    - [ ] Other: ___________
29. How is source completion checked during the grant?
    - [x] Readback of source, signatures, ownership and manifests only.
    - [ ] Run compiler, simulator, tests or hardware probes for reassurance.
    - [ ] Other: ___________
30. What must the final implementation handoff say?
    - [x] Precisely what source exists, what remains, and that build/test/hardware stages were not run.
    - [ ] Call the firmware operational because all intended files were written.
    - [ ] Other: ___________

## Appendix C — Project and assignment history

- 2026-10-13: Requirements describe an SD-driven ESP32/browser framework; panel research is underway and actual product screens remain undecided.
- 2026-10-13: The user requested five simultaneous source-only implementation briefs, explicitly excluding compilation and testing and preserving research-dependent interface definitions for later.
- 2026-10-13: This lane owns firmware platform integration. Portable core, plugin execution and machine semantics belong to other lanes under a frozen contract.
- Hardware lesson: identical screen size and marketing family do not establish identical pins; original and B Waveshare boards require separate profiles.
- Persistence lesson: SD content publication and ESP-IDF firmware OTA are different transactions; neither is proven power-loss safe by source authorship alone.
- Completion lesson: written firmware source is not compiled, tested, electrically qualified, flashed or connected to a machine.

## Appendix D — Verbatim original request

ok now let's say this project got a "grant" of five different agents that can work on the project for free for the coming few hours, and we want them to do the most amount of work in that time (that means no wasting time compiling anything or testing anything, just write as much code as we can), cand we know we won't have the results of the "research" for a few days, so we want those 5 agents to work on things that we can do before we have the results of the research. this essentially means we can work on everything EXCEPT for the actual "files" that "define" the actual interface itself, like it's structure etc, but we can implement the framework, both the esp32 system and the web system, etc etc. now what I want you to do is break that work into 5 separate parts/tasks that can be worked on in parralel all of them. and then ofr each of those "parts", for each, create a docs/tasks/<nn>-<task-name>.task.md file that describes in extreme detail how to implement that task fully. please create these files, and then describe to me what you created.

## Authorized follow-up — internal demo and physical panel (2026-10-14)

The subsequent user request explicitly authorizes implementation, qualification and flashing of the original ESP32-S3-Touch-LCD-1.85, including reuse of the existing web demo when no SD card is inserted. This supersedes source-only verification restrictions for this follow-up.

- [x] Embed all manifest-listed existing demo members and the web default theme without authoring replacement screens.
- [x] Integrate read-only flash storage with canonical package recovery/adoption; try valid SD revisions first and internal demo last even when SD mounting fails.
- [x] Select only manufacturer-evidenced LCD initialization identities and render alpha-mask icons with theme foreground tint.
- [x] Preserve package integrity/reference validation while bounding retained native package state; full 85-member demo admission peaks at 2834084 requested C++ allocation bytes under remote sanitizers.
- [x] Qualify no-SD storage, immutable boundaries and complete package admission; host receipt09a0ec55012b499eb77b9a2160373617 passes, with132 existing native conformance cases.
- [x] Verify final physical startup after measured stack/internal-memory corrections, immutable-image readback and no-SD activation. Final target7cdc0c557a2d4fc880ae6ae5d2ad18b3: activation89.641seconds, home frame93.436seconds, no reset in180seconds. User confirms checking text; final pixels/input remain a distinct observation.

Exact implementation files, hardware assumptions and qualification results are maintained in docs/implementation/02-esp32-platform.md. Machine enable and firmware-update admission remain disabled in the flashed profile.

## Authorized follow-up — circular-panel usability (2026-10-14)

- [x] Cache successful immutable-demo validation against exact executable/content identity; preserve full SD validation and fail closed on missing/corrupt receipts.
- [x] Correct source-coordinate image scaling and decoded-descriptor ownership; retain themed alpha-mask PNG assets and antialiasing.
- [x] Center measured button icon/text groups and use matching finer native font faces for measurement/drawing.
- [x] Wire manufacturer-evidenced BOOT input onGPIO0 with debounced release gestures; preserve external GPIO conflict checks and teardown. RESET onEN is hardware reset, not a second programmable input.
- [x] Qualify remotely, flash and independently verify immutable images. Host receipt7e57380ebce74d448fd60ffc06d3d14a; final full target receipt99d60596ede64aaf912a0c2f2843dc16 includes9 SDK tests and actual demo-icon pixels.
- [x] Measure device startup: initial usability image54.133s uncached and4.418s cached; latest button-delay image60.007s uncached and5.548s cached, with one home presentation and no reset in its60-second cached recording.
- [x] Reconcile checking-loop report: user subsequently confirms visible home icons; serial recording proves cached home at4.418s with no repeated recovery.
- [ ] Confirm physical touch and BOOT/PWR navigation plus final text appearance. User confirms icons. Physical recording proves BOOT focus-next and PWR select to screen2, but with multi-second delay. Scheduler admission alone did not solve the user-reported failure. Device diagnostics measured154ms polling gaps; an80ms between-poll tap fails the regression. Timestamped GPIO edge capture with SDK queues now passes167 sanitizer checks and13 SDK cases, is flashed and independently digest-verified; post-fix physical response remains unverified. Touch0x15 does not acknowledge communication after documented reset and bounded100kHz retry; controller presence/revision remains unresolved. Back/chord and final physical text appearance remain unverified.

The firmware is source written, compiled, tested and flashed for this authorized follow-up; physical usability is still incomplete. Authored demo/browser/theme/research files remain preserved. Exact file inventory and remaining observation dependencies are in docs/implementation/02-esp32-platform.md.

## SD-independent S3 follow-up (2026-10-23)

- [x] Write compressed immutable S3 demo members and bounded, digest-verified reads; preserve authored package and C6 compact profile.
- [x] Write compiled S3 font-size fallback and unavailable-SD recovery selection without media writes.
- [x] Add deliberate-no-SD full-app emulator route using the real package coordinator and existing navigation/SDK suite.
- [ ] Qualify combined S3 application fit in the recovery layout and deliberate-no-SD rendering/navigation; initial snapshots hit a concurrently repaired gesture encoder compile error, replacement qualifications are running.
- [ ] Hand qualified combined image to recovery owner, then verify exact installed startup, screenshots and navigation after custody release.
