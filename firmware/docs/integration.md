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

## Screen-change content work

Idle-time content work is the background checker (`sc_platform/background_checker.hpp`, driven by `main/content_background.cpp`). While there is no input and no foreground compile, it works in small slices on the storage worker: it first checks the displayed screen's dependencies and links, then the active interface's entry screen, theme and other sources, and compiles any missing or stale pack at background priority. It then sweeps orphan packs and temporary or trashed folders, and keeps re-hashing sources (one pass per `SC_BACKGROUND_DEEP_PERIOD_S`, default 600 s) to catch an edit that kept size and modification time. It also compares the card's volume serial to detect a card swap. `storage status` reports its counters. See `documentation/screen-files-and-compilation.md` for the user view.

Opening a screen from SD reads its compiled pack (`data/screens/compiled/<target>/<P>.scpk`) and decodes it; there is no YAML parse on the open path once the pack exists and is known fresh (`sc_platform/pack_loader.hpp`, compiled-screens plan Phase 4). The earlier background prefetch, RAM byte cache, deferred package validation and persistent SD screen cache were removed (plan Tasks 1.11 and 4.7) together with their Kconfig options. On the round board the SD read alone missed the 100 ms gate (the card is on SPI with its chip select behind the I2C expander; the largest demo pack, 20.6 KB, takes about 125 ms to read and 55 ms to decode), so one bounded read-ahead remains: while the storage worker is idle, `PackReadAhead` (`sc_platform/pack_read_ahead.hpp`) reads the packs of up to two screens the displayed screen links to (at most 256 KiB, the screen the user opened from here last time first). It keeps bytes only; the loader still checks every pack it takes, any content change clears it, and a read raced by such a change is dropped. `storage status` reports the read and decode time of the last pack opened from storage (`pack_read_us`, `pack_decode_us`; a read-ahead hit reads in 0) and `read_ahead_reads`, `read_ahead_hits`, `read_ahead_misses` and `read_ahead_dropped`. The policy that remains lives in pure headers under `components/sc_platform/include/sc_platform/` that the host suite runs; `main/content_background.cpp` only connects them to `Application`.

| Unit | Responsibility |
|---|---|
| `theme_read_ledger.hpp` | Records the content reads that a screen load requested; only those can be themes, so every other loaded document skips `decode_theme`. |
| `screen_change_trace.hpp` | Debug marks `nav_storage_read`, `nav_activate`, `nav_present`, `nav_lcd` keyed by the navigate request id. |
| `console_input_origins.hpp` | Pairs each console-injected platform input with its console request id so a screen change can name the input that caused it. |

Linking a button press to the screen change it triggers: for a console `input`, the existing `input_admitted` record has the console request id as its value. When that input starts a content read, `nav_origin` is recorded as the read is requested, with duration = the navigation request id and value = the console request id. The `nav_*` stage records then carry that navigation request id as their value. An analyzer follows `input_admitted(value=N)` -> `nav_origin(value=N, duration=R)` -> `nav_*(value=R)`. A change not caused by a console input has no `nav_origin`. Only reads started directly by the dispatched input are attributed (not editor re-dispatches or later asynchronous effects).

Rules that hold on the device:

- Every screen is decoded and validated when it is opened; there is no manifest, so no per-file digest is compared on read.
- The built-in demo (`builtin:demo`) is read from the embedded image by `storage/builtin_content.cpp`, which checks the path rule, exact case, size limit, cancellation, decompression and the embedded SHA-256.
- Screens that declare `theme:` end their `nav_*` trace at `nav_activate`.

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
| Interface folders | at most 64 interface folders per root, directory scan bounded to 256 entries; no revision pins; nothing is deleted automatically |
| Diagnostics |64 RAM entries, bounded code/detail, no high-rate flash log or credentials/payload export |
| Audio | one voice,tones<=3 s,PCM16 WAV<=10 s,8–48 kHz; verified inventory and bounded buffers |

Fixed mailbox/worker slots allocate internal storage at startup. Physical allocation failures latch admission closed, release32 KiB internal/64 KiB PSRAM emergency reserves and retire services; a4096-byte private exception pool is declared. A second failure during recovery retains owners without retrying allocations. Raster transient admission is separately bounded to3 MiB and the available PSRAM largest block. Large allocations may use PSRAM through SDK malloc configuration; DMA uses explicit internal capability allocation. Nominal ceilings are not a claim that every ceiling can be occupied simultaneously. Asset decoder workspaces, allocator overhead and SDK/Wi-Fi internal memory still require later build/device measurement. All allocation-failure/runtime qualification stages remain unexecuted.

## Partition arithmetic

`partitions/16mb-ota.csv`: NVS0x9000+0x6000, OTA data0xf000+0x2000, PHY0x11000+0x1000; OTA0 at0x20000 and OTA1 at0x720000, each0x700000 (7 MiB). End0xe20000, leaving0x1e0000 (1,966,080 bytes) in a16 MiB flash device. App slots are64 KiB aligned; content stays on SD. Bootloader/table space and all reservations must be confirmed against generated IDF artifacts later; unbuilt firmware fit is unknown.

## Lifecycle and recovery

Storage never formats or deletes user data. Content is plain folders under `data/screens/src/<folder>/`; there are no revisions, staging directories, manifest inventories or selection records. Every write under `/sd` and `/flash` goes through `ContentFiles` (`content_files.hpp`: atomic writes and write sessions with temp files, rename, remove, change events carrying the writer's origin), and `firmware/tools/check_sd_writes.py` fails the host run for any other writer. A serial or web upload (`FolderImport`) writes `data/screens/src/.incoming-<folder>/` and replaces the folder whole only after `package.yaml` and `interface.yaml` decode and the interface id equals the folder name; a failed upload leaves the existing folder untouched. FAT power-loss atomicity is not claimed. The chosen interface is the NVS key `interface` (`v2:<id>`). Boot tries the stored interface, other valid SD folders, flash folders, then the embedded demo; missing media or invalid folders leave the SD-independent recovery shell available.

Firmware reception writes the inactive OTA slot only. Count/hash/IDF image metadata and configured publisher signature/board/settings/content compatibility must all pass. A detached signature covers the exact transcript documented in `update/trust.cpp`; no production key is generated. Activation re-hashes actual flash bytes and separately selects boot partition; safe reboot is a separately authorized drained-lifecycle decision, not an esp_restart call. Pending-verify boots restrict machine grants until configuration, scheduler, storage/display/services and readable recovery records are established. Last-invalid image metadata is recorded without reinstall loops; no eFuse/secure-boot/anti-rollback setting is changed.

Shutdown revokes grants, cancels pending work, dispatches/drains four service shutdown routes, joins owned workers, retires guest engine, disposes services before ports, closes transport/audio/input/power/display, unmounts SD, unregisters network callbacks and frees board buses. DMA remains owned through completion; guest memory remains owned until engine disposal. Sleep lacks a qualified wake source and is narrowly denied. Dimming consumes wake input and resets held-input baselines; it makes no assertion about machine state.

## Completion and cancellation boundaries

Native editor-generated focus/text/activate events use an internal typed, screen/plugin-tagged route so they cannot reopen the editor or affect a replacement screen. Composition updates remain transient until their end event. Dialogs scroll up to256 choices through a four-row window; normal touch, keyboard, encoder and joystick selection still completes the exact modal request key.

Host administration returns structured results. Late machine-outcome export copies before clearing its journal. Abort methods take both a distinct control request key and the original content/firmware transaction key; reuse of any live key is rejected before side effects. Request correlation belongs to the root tables; grants bind authority to the live origin and exact intent, rather than claiming AuthorizationPort accepts a request key.

A folder upload races cancellation: before the final rename, cancellation and deadline expiry leave the existing folder in place; after it, a timeout or abort cannot undo the replacement, and the result must settle. Shutdown waits for an open write session and rejects unsent machine transport effects before joining workers. Driver deletion errors retain parent resources, and NVS/OTA/hash/trust owners explicitly close after worker retirement.

### Remote button control over USB

The debug console retains `input next`, `previous`, `activate`, `back`, directional, pointer, key and text commands. For the production button-gesture path use `enable 1`, `input button-down boot`, then `input button-up boot`; substitute `pwr` for the select button. Edges are scheduler-owned virtual levels with the same 25 ms debounce and hold classification as onboard navigation. Hold BOOT for 600–1499 ms to activate, either button for at least1500 ms for Back, or hold both together for the two-button Back chord. The two-button chord follows the configured control scheme. Neither electrical GPIO levels nor power-control outputs are modified. These commands prove UI/button interpretation, not the physical switch or electrical wiring.

`firmware/tools/debug_client.py --port <console-device> button boot` sends a100 ms tap; `button pwr --hold-ms 1600` sends a Back hold; `button both` sends a chord. The helper enables admission, releases both virtual buttons, allows release debounce, and disables admission in a finally block. `enable 0`, console disconnect cleanup and session changes abandon unfinished virtual gestures without generating a release action. Raw edge callers must leave at least25 ms between down/up and allow release debounce before disabling injection. Screenshot transfer remains `snapshot` followed by generation-tagged `bmp` chunks encoded as base64; the existing client `screenshot --out` decodes them. Hardware custody must be explicitly acquired before opening the console. Qualification of these new routes is pending; earlier installed-image screenshots do not qualify this source delta.
