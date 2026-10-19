# ESP32 native assembly and configuration

Source implementation and readback: source written, not compiled, not tested, not run. No installation or hardware operation is part of this record. The exact file map, source audit, profile assumptions and external qualification limits are in `../../docs/implementation/02-esp32-platform.md`. The user removed the initial four-hour limit before resumed source work.

## Dependency declarations

Target ESP32-S3, C++17 with private allocation-exception boundaries and no public exception/RTTI requirement; candidate SDK ESP-IDF5.5.2, LVGL9.2.2, Espressif ST77916 component2.0.2 and esp_websocket_client1.8.0. Managed versions are declared in `components/sc_platform/idf_component.yml`; no lockfile is invented. The [IDF5.5 OTA API](https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32s3/api-reference/system/ota.html), [LVGL9.2 display API](https://docs.lvgl.io/9.2/porting/display.html), and corresponding pinned upstream headers guided source authoring. Compatibility has not been established by a build.

`components/sc_contracts`, `sc_core`, `sc_plugins`, `sc_machine` are relative directory aliases to the other lanes' canonical native components. No library implementation is copied. Root CMake registers their fixed component names; main consumes all four public headers and factories, including the package coordinator. The task-owned WAMR component expects independently supplied reviewed WAMR2.4.4 source at `WAMR_ROOT`; it performs no download. Its interpreter-only ESP-IDF/Xtensa declarations propagate feature definitions to sc_plugins. Neither this port nor the third-party component combination has been compiled.

WAMR defaults deny untrusted guests. Cooperative trusted execution additionally needs host configuration and a provisioned package/plugin digest allowlist. Task04 reports no hard interruption for the embedded engine. A trusted guest that never returns can prevent orderly shutdown; firmware retains its engine/arena rather than freeing executing memory. This is an explicit trust/qualification limitation, not an interruption claim.

## Host configuration boundary

`Application` in `main/composition.hpp` is the native composition root. All public administration calls belong to its scheduler task. Another task must enqueue its own host command before calling this API. These are real import/configuration/OTA/navigation ports with callbacks, not an invented network server or product menu. No user-facing provisioning endpoint or product screen bundle is supplied by this lane.

Host settings are restricted YAML in NVS `sc_settings/host_config`, record format1 and document version1, maximum16 KiB. The parser in `system/configuration.cpp` validates closed fields: machine generation/transport/axis and output maps/capabilities, explicit policy flags, touch affine calibration, external controls, sound, power, density and theme token patch. Defaults deny machine mutations/console/cooperative guests and mute sound. Invalid or future settings are preserved. Invalid machine-service profiles leave a safe unconfigured service and recovery shell rather than erasing settings.

Configuration saves are debounced600 ms, validated before admission, committed and read back; a superseded request receives a terminal result. Settings and Wi-Fi provisioning take effect on the next start, avoiding silent replacement of live transports. SSID/password are stored together in `sc_secrets/wifi_station`, not split commits. Namespace separation is not NVS encryption. No default access point, password, discovered controller or automatic import source exists.

Firmware defaults select unconfigured hardware; machine transports, firmware reception and firmware activation compile gates are off. The original-touch profile also needs independent purchased-SKU/wiring confirmation. Host authorization is separate from authored content and plugin permissions. Grants bind the exact live origin, intent and complete request key, expire after30 s and are revoked on screen/session/plugin retirement and shutdown. Task05 still applies final machine policy.

## Idle-time content work (screen-change latency)

Opening a screen used to cost a storage read, a full decode of the screen document, and a theme decode of the same bytes, and boot validated every member of the recovered package before showing anything. The device now does that work while nobody is using it. The policy lives in pure headers under `components/sc_platform/include/sc_platform/` that the host suite runs; `main/content_background.cpp` only connects them to `Application`.

| Unit | Responsibility |
|---|---|
| `background_content_work.hpp` | Owns the single outstanding background storage read (prefetch or validation member). A user read, or input, cancels it. The storage worker only reads and compares digests, then posts a sequence-numbered report to a 4-slot mailbox that the scheduler drains; a report of a cancelled read is dropped. |
| `content_prefetcher.hpp` | After 250 ms without input or screen change (`SC_PREFETCH_QUIET_MS`) and with the scheduler and storage queue idle, reads the screens the visible screen can open (depth 1; `SC_PREFETCH_DEPTH` 2 adds their targets), verifies each against the manifest and keeps it in a byte-budgeted LRU cache (`content_bytes_cache.hpp`, `SC_PREFETCH_CACHE_BYTES`, default 512 KiB in PSRAM, 0 disables). Missing targets are remembered and not retried. With `SC_PREFETCH_DECODE_AHEAD` it also decodes one cached screen per idle turn into the core definition cache (`ScreenPreparation::prepare_screen`), at most `SC_PREFETCH_DECODE_MAX_BYTES` (128 KiB) each. |
| `deferred_package_validation.hpp` | Validates a recovered package one member per idle turn (`SC_VALIDATION_QUIET_MS` 1000 ms between steps, input aborts the step). Until it concludes, content reads of the revision proceed; once it fails, every content read of that revision fails with the coordinator's error code. |
| `theme_read_ledger.hpp` | Records the content reads that a screen load requested; only those can be themes, so every other loaded document skips `decode_theme`. |
| `screen_change_trace.hpp` | Debug marks `nav_storage_read`, `nav_activate`, `nav_present`, `nav_lcd` keyed by the navigate request id. |
| `console_input_origins.hpp` | Pairs each console-injected platform input with its console request id so a screen change can name the input that caused it. |

Linking a button press to the screen change it triggers: for a console `input`, the existing `input_admitted` record has the console request id as its value. When that input starts a content read, `nav_origin` is recorded as the read is requested, with duration = the navigation request id and value = the console request id. The `nav_*` stage records then carry that navigation request id as their value. An analyzer follows `input_admitted(value=N)` -> `nav_origin(value=N, duration=R)` -> `nav_*(value=R)`. A change not caused by a console input has no `nav_origin`. Only reads started directly by the dispatched input are attributed (not editor re-dispatches or later asynchronous effects).

Rules that hold on the device:

- A prefetched document is served only after its stored length and SHA-256 are compared with the manifest record again (no rehash: the bytes are immutable in RAM). A mismatch is a miss and the normal read path runs.
- Boot still decodes the manifest, checks capabilities and compares the on-storage inventory with it. Deferred validation moves only the per-member decode and cross-reference checks (`references()`) out of boot. Digests are verified on every read either way, and imports are fully validated before publication. `SC_DEFERRED_PACKAGE_VALIDATION=n` restores validation before activation.
- The built-in demo receipt (`demo_validated`) is written only after deferred validation passes, never before.
- The prefetch cache is RAM only. SD may be absent or read-only, FAT writes cost time and wear, and a decode is cheaper than an SD round trip, so a temporary SD file was not added.
- Limits: a screen decode (80-100 KB) and each validated member block the scheduler for their duration, once per idle turn; a transient storage error during deferred validation becomes a failed verdict for that revision until the next boot; screens that declare `theme:` end their `nav_*` trace at `nav_activate`.
- Scene-lane hook: `BackgroundContentEnvironment::on_screen_prepared(path)` is called on the scheduler after each ahead-of-time decode; `Application::start_background_content` uses it to call `Runtime::prepare_scene`, which lays out the decoded screen in the same idle turn so that opening it adopts that layout instead of running the layout pass.

## Resource ledger

| Resource | Source admission/owner |
|---|---|
| Internal DMA | Renderer owns two width360 × lines36 × RGB565 buffers =51,840 bytes; configurable8–60 lines; no PSRAM DMA assumption |
| Main task |12 KiB stack; serialized dispatch/LVGL/measurement owner |
| Workers | storage8 KiB, transport8 KiB, audio6 KiB, guest12 KiB, update8 KiB; five owned tasks,32 operations each |
| Callback mailbox |128 slots,64 reserved from background producers;4 MiB accounted payload ceiling; worker occupancy at most3/4 bytes; copied/owned typed records |
| Scheduler |64 work items,512 KiB accounted payload,4 ms dispatch budget per turn; a single oversized admitted item can run alone; app_main yields2 ms; decoder/driver work is not hard real-time |
| Deferred storage |640 retained bounded admissions, at most8 moved to worker each turn |
| Effect journal |16384 item/1.5 MiB accounted payload invariant ceilings; only same-owner render/snapshot replacement; no command/terminal coalescing |
| Core/package |256 nodes,256 draw primitives,64 pending effects,512 package files; package bytes configurable default64 MiB |
| Machine |16 queued requests,64 terminal/effect capacity;32 live/retired outcome correlations; transport default64 KiB body and4 KiB receive work |
| Plugins | WAMR arena512 KiB PSRAM; portable defaults module512 KiB/pages32/stack32 KiB/calls8/event64 KiB/queue32/handles128/assets1024/scene256/timeout1000 ms; arena can reject a nominally allowed module |
| Assets | default1 MiB encoded+decoded cache,64 entries,PNG/baseline JPEG,dimensions<=2048; frames pin referenced entries; no SVG/scripts/external resource loader |
| Persistent revisions | at most32 distinct live pins; old core/guest revisions stay pinned through engine retirement; no automatic deletion |
| Diagnostics |64 RAM entries, bounded code/detail, no high-rate flash log or credentials/payload export |
| Audio | one voice,tones<=3 s,PCM16 WAV<=10 s,8–48 kHz; verified inventory and bounded buffers |

Fixed mailbox/worker slots allocate internal storage at startup. Physical allocation failures latch admission closed, release32 KiB internal/64 KiB PSRAM emergency reserves and retire services; a4096-byte private exception pool is declared. A second failure during recovery retains owners without retrying allocations. Raster transient admission is separately bounded to3 MiB and the available PSRAM largest block. Large allocations may use PSRAM through SDK malloc configuration; DMA uses explicit internal capability allocation. Nominal ceilings are not a claim that every ceiling can be occupied simultaneously. Asset decoder workspaces, allocator overhead and SDK/Wi-Fi internal memory still require later build/device measurement. All allocation-failure/runtime qualification stages remain unexecuted.

## Partition arithmetic

`partitions/16mb-ota.csv`: NVS0x9000+0x6000, OTA data0xf000+0x2000, PHY0x11000+0x1000; OTA0 at0x20000 and OTA1 at0x720000, each0x700000 (7 MiB). End0xe20000, leaving0x1e0000 (1,966,080 bytes) in a16 MiB flash device. App slots are64 KiB aligned; content stays on SD. Bootloader/table space and all reservations must be confirmed against generated IDF artifacts later; unbuilt firmware fit is unknown.

## Lifecycle and recovery

Storage never formats or deletes user data. New revisions are exclusive staging directories. File offsets/totals are enforced; manifest inventory must match imported/recovered files exactly. The canonical coordinator validates declared files and produces the plan; storage publishes a two-record generation/checksum selection with fsync/readback. FAT power-loss atomicity is not claimed. Boot tries newest complete valid selection then previous; corruption, missing media or incomplete stages retain evidence and the SD-independent recovery shell. Import provenance is stored outside package inventory, with credential-free source identity, manifest digest and checksum.

Firmware reception writes the inactive OTA slot only. Count/hash/IDF image metadata and configured publisher signature/board/settings/content compatibility must all pass. A detached signature covers the exact transcript documented in `update/trust.cpp`; no production key is generated. Activation re-hashes actual flash bytes and separately selects boot partition; safe reboot is a separately authorized drained-lifecycle decision, not an esp_restart call. Pending-verify boots restrict machine grants until configuration, scheduler, storage/display/services and readable recovery records are established. Last-invalid image metadata is recorded without reinstall loops; no eFuse/secure-boot/anti-rollback setting is changed.

Shutdown revokes grants, cancels pending work, dispatches/drains four service shutdown routes, joins owned workers, retires guest engine, disposes services before ports, closes transport/audio/input/power/display, releases revision pins, unmounts SD, unregisters network callbacks and frees board buses. DMA remains owned through completion; guest memory remains owned until engine disposal. Sleep lacks a qualified wake source and is narrowly denied. Dimming consumes wake input and resets held-input baselines; it makes no assertion about machine state.

## Completion and cancellation boundaries

Native editor-generated focus/text/activate events use an internal typed, screen/plugin-tagged route so they cannot reopen the editor or affect a replacement screen. Composition updates remain transient until their end event. Dialogs scroll up to256 choices through a four-row window; normal touch, keyboard, encoder and joystick selection still completes the exact modal request key.

Host administration returns structured results. Late machine-outcome export copies before clearing its journal. Abort methods take both a distinct control request key and the original content/firmware transaction key; reuse of any live key is rejected before side effects. Request correlation belongs to the root tables; grants bind authority to the live origin and exact intent, rather than claiming AuthorizationPort accepts a request key.

Content publication races cancellation through an atomic commit boundary. Before that boundary, cancellation and deadline expiry prevent durable selection changes. After it, a timeout/abort cannot manufacture cancellation; the publication result must settle. An uncertain readback remains explicitly unknown. A durable selection followed by failed runtime adoption is reported separately from an uncommitted import. Shutdown waits for publication custody and rejects unsent machine transport effects before joining workers. Driver deletion errors retain parent resources, and NVS/OTA/hash/trust owners explicitly close after worker retirement.

### Remote button control over USB

The debug console retains `input next`, `previous`, `activate`, `back`, directional, pointer, key and text commands. For the production button-gesture path use `enable 1`, `input button-down boot`, then `input button-up boot`; substitute `pwr` for the select button. Edges are scheduler-owned virtual levels with the same 25 ms debounce and hold classification as onboard navigation. Hold BOOT for 600–1499 ms to activate, either button for at least1500 ms for Back, or hold both together for the two-button Back chord. The two-button chord follows the configured control scheme. Neither electrical GPIO levels nor power-control outputs are modified. These commands prove UI/button interpretation, not the physical switch or electrical wiring.

`firmware/tools/debug_client.py --port <console-device> button boot` sends a100 ms tap; `button pwr --hold-ms 1600` sends a Back hold; `button both` sends a chord. The helper enables admission, releases both virtual buttons, allows release debounce, and disables admission in a finally block. `enable 0`, console disconnect cleanup and session changes abandon unfinished virtual gestures without generating a release action. Raw edge callers must leave at least25 ms between down/up and allow release debounce before disabling injection. Screenshot transfer remains `snapshot` followed by generation-tagged `bmp` chunks encoded as base64; the existing client `screenshot --out` decodes them. Hardware custody must be explicitly acquired before opening the console. Qualification of these new routes is pending; earlier installed-image screenshots do not qualify this source delta.
