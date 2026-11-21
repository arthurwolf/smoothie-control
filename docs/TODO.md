# Panel research TODO (goal: panel research in docs/research/panel-research/)

History: see TODO.archive.md

## Four-display Wi-Fi (2026-11-10)
- [ ] IN PROGRESS: qualify the round display first, then long-bar, five-inch and 2.41-inch. Expanded allowance: at least 12 hours per screen; current milestone, source/receipt reconciliation and evidence are tracked in docs/plan/2026-11-16-wifi-four-display-bounded.md; broader history remains in docs/plan/2026-11-07-wifi-round-screen.md.

## SD support on all displays (2026-11-10)
Plans: docs/plan/2026-11-10-sd-card-all-displays.md and docs/plan/2026-11-16-sd-card-four-display-constrained.md.
- [ ] Four-panel SD feature remains incomplete after bounded pass; see docs/plan/2026-11-16-sd-card-twelve-hour-results.md. CNC navigation/reboot restoration demonstrated on round/long-bar; round now held rescue attempts4 and needs qualified repair. Five-inch K1 and AMOLED button recovery pending. Shared fixes tested, cache Application wiring unfinished. Complete packages, all-screen coverage, recovery and physical qualification remain open.

## Configurable button gestures (2026-10-23)
Plan: docs/plan/2026-10-23-configurable-button-gestures.md. Owner: this goal; feature-local source, isolated fixtures/emulators and remote builds are authorized. No flashing, deployment or machine actuation. Preserve concurrent changes.
- [ ] IN PROGRESS: integrated configurable gestures, native/browser settings, authoritative YAML customization and final qualification. Input inventory, source ownership, implementation history and exact receipts are recorded in the plan. Current work: sibling-button menu reordering and rendered Save/Cancel checks; current-source firmware builds/emulator remain open.
- [ ] Bindings/settings/navigation actions and persistence. Browser editor/tester passes remote strict types, production build and nine desktop/mobile interaction checks (receipt 6f1f636779ac497289a4b331b6dd8a71). Persisted live-control delivery and cancellation added; 17 recognizer/composition tests pass (71 assertions). Touch long-press opens context for the touched component at its configured hold duration and cancels on scroll. Integrated remote qualification passes strict types, production build, 20 browser checks at 1440/390 CSS pixels (including simulated touch opening the Print context), and all 16 pointer tests (27 assertions; monitor job smoothie-control-gestures-touch-context-retry); no machine actuation. Live authored help/context rendering passes twelve desktop/mobile interaction checks with strict types and production build (receipt 8bfc9b2d84ab4b128b7c9cb3160aef3f). Firmware startup preference/recognizer delivery and C6 target compilation pass (receipt 1e9c7cda1ca743aab10781f0b652f300; see current verification); native settings editing and destination picker remain.
- [ ] YAML contextual menu, favorites and configurable entries. Reusable configurable_entry_list registry component and six authored utility templates added. Focused entries/templates tests11 pass (39 assertions); origin-context/reset and invalid-entry tests2 pass. Final parity generation664 cases passes. All twelve first-party manifests include the six shared utility files with actual byte counts and hashes (181 integrity assertions pass); native sanitizer context/help/runtime27 and component parity666 pass (b69aec7a5b4d4242bcddcb93625bbbbd); combined run had two TypeScript fixture/content failures. They are corrected: default help preview supplies its action kind, and the sheet close test explicitly enables closability only for sheets. Full remote sanitizer/parity regression passes (receipt 90f02a47386c4f3d81699d0b10a07c0a; 1740 TypeScript tests, 5216 assertions; native shared-runtime suite passed; cleanup verified).
- [ ] Atomic screen-YAML editing, reorder and remembered increments. Pure source edits5/browser persistence4 pass; unchanged originals, reload, conflict, concurrent publication, quota and interrupted publication covered. Candidate readback failure reproduced after publication, then corrected by checking before the atomic pointer update; five persistence tests now pass with 26 assertions. Device adapter/UI/memory refresh remain.
- [ ] Registry-derived animated gesture help. Active-binding rows, inert selection, focused captions, timed press illustration and reduced-motion diagram pass three TypeScript tests (13 assertions), including a 360×360 geometry-boundary test (ni-build receipt 6a11ddd2a5914befaf20cccd9cf9e7a1). Strict core types pass remotely (7efa3bc816554d6f94113eff9272cc69). Native projection/selection passes within runtime27 sanitizer checks; standalone defaults and full combined gate pass remotely (receipt 90f02a47386c4f3d81699d0b10a07c0a; TypeScript 1740/1740, 5216 assertions; native shared-runtime suite passed; cleanup verified); browser host configuration delivery added. Rendered round layout and animation acceptance remains pending.
- [ ] Browser/native/firmware/parity/render qualification and manuals/changelog.
Latest verified: editor260 sanitizer checks and manifest4 pass (54842f8d35a8437ab9b04b0151593c04); package target catalogue15 pass (ebba4f009e6745499a171e25e56d6558); device picker YAML8/51 pass (dfca3128f7c046d9a7e1045a7a8dac7e). Browser type/build, persistence and31 live interaction checks pass (c2a00d6da2fc47cd9cb29e6f41d6e535). S3 target with Favorites/catalogue passes (9db81bef568f43e989d2f6bcc403649b), before subsequent review/capability fixes. Physical Previous/arrow and capability-aware editor checks pass: settings276/input413/hold67 (9196d3f7e4ac478e96e2ad43e724ca06), authored editors9/58 (2f6c776820a64f82ac89c1366b0e1b49). Current host/S3 gates use frozen inputs. Final current-source builds, full-app emulator, reorder rendering and integrated acceptance remain open. Historical receipts are preserved in the plan. No flash, deployment or physical acceptance claimed.
Current verification (2026-10-24): shared native/browser sanitizer regression passes (receipt 90f02a47386c4f3d81699d0b10a07c0a; TypeScript 1740 tests/5216 assertions, native shared-runtime suite passed, remote cleanup verified). Favorites browser editor, persistence, ordering and authored screen plus reduced-motion help pass 18 real headless-browser checks at 1440/390 CSS pixels; strict web types and production build pass. Shared native sanitizer regression command succeeds with favorites cases included. Firmware favorites settings host suite passes; the latest ESP32-C6 target build passes remotely (receipt 1e9c7cda1ca743aab10781f0b652f300, exit 0, remote cleanup verified; compiled only, never flashed). These checks do not verify physical panels, deployment, live YAML customization or device settings editing.


## ESP32-C6 square AMOLED port (2026-10-20)
Plan and evidence: docs/c6-port-plan.md. Flash only /dev/ttyACM1. (CRITICAL: Don't use main dev server on port {default_port}. Set PORT={random_port}, run separate server.) applies to any preview server.
- [ ] Host tests pass on ni-vm: all suites pass except 658 component-parity fixtures, stale because other agents changed contracts/components (card, footer, sheet, toolbar); needs their fixture regeneration. layout-square-480 parity not separately confirmed.
- [ ] UNVERIFIED: touch after a plain RTS reset on the final build (c6at, 150 ms touch reset wait); two captures showed no events, but nobody may have touched the screen. Top-button (BOOT GPIO9) navigation and the 4-screen navigation by finger are also unverified.
- [ ] CHANGELOG, firmware/docs/hardware.md, README.

## Emulated display + screenshots in QEMU (2026-10-20)
Goal: run the real firmware application in Espressif QEMU (ESP32-S3) on ni-vm with an emulated display so a running instance can be screenshotted. Decision: no QEMU C device model for the ST77916/QSPI; the renderer's existing `debug_flush` tap already holds every pixel, so the emulated display is a framebuffer backend behind the `Renderer`, the debug protocol moves to UART1 (QEMU TCP serial), and the emulated board profile skips SPI/I2C/SD/USB bring-up. Emulation only: it proves everything above the panel driver, never SPI timing, DMA, touch or USB.
- [ ] (Stage B: SD/flash-FAT emulation so real content renders instead of the recovery screen.) Docs: README, CHANGELOG `[Unreleased]`, `firmware/docs`, tests README; independent tester lane re-runs the job.

## Shared screens across machine interfaces (2026-10-19)

## Panel source coverage and printer classification (2026-10-19)

## Brother embroidery selection allocation (2026-10-19)
- [ ] In progress: resolve remaining source-route and individual-attention gaps, including waterjet; documentary route coverage does not establish exhaustive embroidery coverage or empirical timing. Browser acceptance remains unverified.

## Circular-panel remote button capture

- [ ] (in progress) Restore and qualify the unchanged internal demo without SD: compressed S3 members and compiled fonts render Home, but no-SD receipt942251a6286542edb0fb8624506b96bb failed visual navigation acceptance despite SDK16 passing. Host admission reproduces Unknown primitive kind; composition now supplies the generated shared component registry to runtime and package validation. Requalify complete-demo admission, full no-SD navigation, then the exact installed image/startup. No media writes or partition changes; recovery retains S3 custody.
Latest emulator evidence: receipt `4f731786ba0344929dfb444159da2372` reaches real Home and Settings; Settings title is missing its initial ink, and six asset failures retain icons/droplet.png / resource_limit. Added emulated-only rejection-reason/bulk-block logging to isolate the exact admission branch. Home restoration/Wi-Fi and physical combined-image acceptance remain open; do not treat successful runner exit as visual acceptance.
Current qualification: real-demo emulator receipt `2ad4f9c342f04cd686f5d1422c03bd4f` exits0/cleanupverified; inspected Home and Print icons/text. Prior emulator-owner dependencies below are historical: this lane now repairs the emulator directly. Settings/asset-status/return capture extension is authored and awaits execution; physical console, Wi-Fi appearance and combined-image acceptance remain open.
- [ ] In progress: qualify the asset-read coalescing repair across real demo navigation and Wi-Fi. Emulator receipt `60249b818e5643f89207cb0435e30e34` passes with Settings row icons restored and no asset rejection; repeated frame reads had exhausted the storage backlog. Emulator receipt `20faeb8e0ad24087ae71740b6a3378b9` passes Home/Print/Settings captures. Pixel comparison confirms intact shared “Printer” prefixes; apparent missing-letter reports were visual-reading errors, so no speculative clipping workaround was applied. Combined emulator receipt `b0d96a7a81f5460ebe1e642960769805` passes eight inspected captures and all 16 SDK cases, cleanup verified: five BOOT taps scroll focus to Wi-Fi, PWR opens Wi-Fi with correct icons, asset failure count 0, Home restores. Physical original-S3 target receipt `0d37afad2c2e4f6a8142cda5c46a973a` also passes compilation/SDK16, not flashed. S3 is absent from USB; its authorized reset helper refuses serial-not-found, custody released. Physical combined-image qualification and loading measurements remain open pending reconnection; neither board is held. Investigation history: docs/TODO.archive.md.

## Physical panel black-screen repair (2026-10-18)
  - Diagnostic USB-console boot confirmed SD mount and application polling; `content_selection_missing` was incorrectly shown as unavailable card. Corrected message and retained startup stages compile with all 15 SDK tests passing (receipt `88a41bf9e82a4b188b69321b1630035e`). App SHA256 `e4f6979f4d343e9066b093e2ec30ad4b109f6c9712d020add9e3006e6705314c` flashed with hash verification; composite application USB still disappears. Await screen-stage observation and BOOT recovery to read retained marker. Compiler reports USB task frame 576 bytes, so oversized aggregate temporary remains unsupported; full power/touch/navigation restoration still required.

## ESP32 screen-transition latency (2026-10-16)
- Hardware acceptance update (2026-10-17): recovery owner reports the Wi-Fi startup candidate was flashed/hash-verified at 08:12 but also left the USB hub without surviving app enumeration. Neither font-thread correction nor delayed/unconfigured Wi-Fi startup has resolved boot; no reset reason or UART evidence establishes the cause. Current shared composition contains an owner-authored temporary `kBisectSkipPowerTouchNav=true`; preserve that diagnostic work, but restore required power/touch/navigation before final acceptance. `debug_stage` is a RAM-only pointer, so it cannot retain a failed-stage breadcrumb across power loss/reset; this limitation was sent to recovery owner. Custody watcher is live after another Ilium restart, restored monitor 3; no release received, no serial access from this lane. Next: owner diagnostic boot evidence, then restore full candidate and collect actual cold/warm/new/back latency and pixels.
- Startup recovery follow-up (2026-10-17): SD owner flashed/hash-verified the scheduler-font candidate but reports no surviving app USB; the thread correction did not resolve boot. Wi-Fi owner changed radio startup to require a configured SSID and delay boot application by 15 s; power-related failure remains a hypothesis. Combined confirmed-board candidate receipt `d03c1e2a1dc541d4835f111ba8124a44` passes 15 SDK tests, terminal marker and remote cleanup; app SHA256 `b6c675b0e63800019c34c88a4a8279934c760ea29a0345e903c5b410797fbcd5`. Compiled composition/settings sources match current source; handed to recovery owner pane3907, installation/boot/timing unverified. Custody release watcher survived Ilium restart and was restored as monitor 2. Completed build monitor 37 cleared; previous build monitor 802 was cleared with the matching previous CLI before the restart. No device access from navigation lane.
- Startup thread correction qualified (2026-10-17): confirmed-board/debug-USB/size-optimized target receipt `02e94ab083404da9a1e3342a7ec167c7` passes all 15 SDK cases, terminal marker, dispatcher exit 0 and remote cleanup verification. App 3,373,920 bytes, SHA256 `3687649f9f7490bf61aafabba0781cb7e2c6a5a6e92acc74bf86f1b5d265558e`; binary/configuration artifacts match receipt and current composition matches compiled source manifest. Handed to SD recovery owner pane3907 in chat; no installation, stable boot or performance claim. Exact deployed binary-font inputs remain needed for loader/raster QEMU coverage. Completed progress monitor 802 could not be cleared because Ilium reports client/server mismatch; no job restart or server restart performed.
- Startup dependency update (2026-10-17): confirmed-board target receipt `648a349518e04a21a36e4ca6c2993c81` passes 15 SDK tests and dispatcher cleanup; app SHA256 `b1a1eecc55753ed199efa1642132af81e266424c494cc3ba77fd8b0fcb4f3561` was reported flashed/hash-verified by SD owner pane3907, but application USB disconnects shortly after startup. Custody remains with that owner. Independent startup review found font creation on the storage worker concurrent with scheduler LVGL calls under `LV_OS_NONE`; font loading is now moved into scheduler `RecoveryListReady`, preserving missing-font handling. This corrects thread ownership but does not establish the disconnect cause. Pending: combined target qualification, stable installed boot, actual binary-font loader coverage, then cold/warm/new/back timing and screenshot acceptance.
- [ ] In progress: establish cold, warm and retained-screen navigation timing with exact input admission, target screen/frame identity, asset readiness and final flush completion. Existing focus-only measurements do not qualify screen changes. Navigation implementation owner is pane3906; preserve its runtime/definition-cache/prefetch/input changes. Independent evidence tooling owner is pane3569.
- [ ] Idle-time content work (code written, no hardware run): no boot-time per-member package validation, idle prefetch of reachable screens (depth 1, 2 supported, 512 KiB PSRAM cache, decode-ahead) and a core decoded-screen cache; design in `firmware/docs/integration.md` "Idle-time content work". Open: device cold/warm timing of the new nav marks (nav_storage_read, nav_activate, nav_present, nav_lcd) and the scene lane hook `BackgroundContentEnvironment::on_screen_prepared`.
- [ ] Integrate dominant-cost fixes with navigation owner, qualify shared runtime and target, then compare actual cold/warm/new/back transitions and check final pixels. Device acceptance currently awaits recovery: SD owner pane3907 retains USB after a hash-verified shared-image flash on 2026-10-16 22:41 followed by absent USB enumeration. No boot log or exact retained installed hash is available; source-only startup review found USB gated on hardware/display readiness, while SD-font loading occurs later. Coordinate explicit custody return and verify a surviving qualified artifact before timing; do not infer installed success from compilation. User superseded the manual BOOT/PWR prerequisite with complete serial button-trigger control and screenshot-driven UI testing; manual-press reservation released, serial testing still requires explicit coordination with the panel acceptance owner. New diagnostic presentation/submission identities are under remote target qualification; The analyzer now requires an exact nav_origin link to input admission, matching nav_activate/nav_present request IDs and the immediately preceding target frame_scene; collector verification of the target screen and settling remains required. Filtered navigation trace host qualification passes receipt `82cc5fcc20dc41cc9da346b1a812405c` (protocol/USB/storage regressions plus nine client tests, cleanup verified), including retention of `nav_*` stages without scheduler noise. Target retry follows correction of undefined helper calls, the asynchronous interface-family capture, and explicit LVGL 9.2.2 memfs drive configuration in both firmware and SDK-test projects.

## ESP32 interaction latency optimization (2026-10-15)

- Remaining latency investigation: focus changes rebuild chord layout; removing the initial measure is not equivalent because measurement-port calls/diagnostics are observable. Renderer-level reuse across frames is a distinct possible optimization, but requires actual hit/miss and timing evidence before implementation (the prior scene-local cache regressed hardware timing). Safe key must include resolved static font pointer, line spacing, exact text/width, shared-vs-legacy mode, normalized wrap/max-lines and measurement generation; bounded entries and shutdown invalidation. Existing tests do not prove cache reuse/invalidation. No cache authored or claimed beneficial. Device stimulus remains prohibited during explicit user physical-button window. Latency continuation audit: the same explicit device hold has persisted across three goal turns without a completion/release; remote qualification is terminal and inspected, so the next evidence-producing step is blocked until that window ends. Do not flash, open serial or inject events while the hold remains.

- Round-layout buffer follow-up: preserve all measurements and diagnostic order; reserve/reuse temporary measured-row, natural-height and shrink-weight vector capacity across three refinement passes. Broadly skipping initial measurements rejected because measurement-port calls and diagnostics are observable. Independent source review found no correctness issue. Sanitizer/parity receipt `8397af12ec874d03b73f2847dc64dde7` passes 314 native cases and TypeScript parity; target receipt `41e3fc921efe41f7b59cec5c6ed4932e` passes all 16 SDK cases, terminal marker and cleanup verified, app SHA256 `600f74052323700c7bffc36a63fa2113658d199f116dbcb442dff7cb89e6886a`. Not installed or physically timed: explicit user physical BOOT/PWR check window requires keeping the installed 153.077 ms image and stimuli unchanged until completion/release. Installed image passed eight provenance-checked navigation/appearance captures; USB returned, Home/input0/trace0 confirmed. Physical switches remain unverified.

- Retained-frame transaction census on receipt `04a9042bb99f473891bdd8dad391ff3d`: 100 screen copies allocate 40,800 times with the retained scene; existing 314 native cases and 1,518 TypeScript tests pass. Frozen red test includes live state-map allocation, so revised regression compares otherwise identical copies with/without frame rather than claiming the whole count belongs to frame. Immutable shared completed-frame storage authored; render builds/corrects a local frame, then freezes it, with returned effects independent by value and damage comparison read-only. Independent source review completed. First green exposed animation scheduling against the previous frame; corrected by scheduling after frame installation. Sanitizer/parity receipt `13a2a2d50b1945138b353528d1d593ac` passes 314 native cases and TypeScript parity; 100 retained-frame copies allocate 2,600 times both with and without the frame (zero incremental frame allocations). Combined target receipt `05c49df2ef2a498f8b101216120825f1` passes all 16 SDK tests with cleanup verified; app SHA256 `ad68d08d9ef7dc75557077ba538264b1ad99799e69d13289ab1f9154d8b0c2f6`, 6,225,072 bytes, flashed/hash-verified. Twelve settled input-correlated trials: final LCD median 153.077 ms / maximum 154.161 ms, frame median 119.412 ms, core model 0.9135 ms, render store 0.066 ms; prior best 172.1235 ms. Completion is scheduler-observed, not optical. Serial closed, trace0/enable0 confirmed; USB released to renderer owner for exact-image appearance/navigation. First corrected target compiled but concurrent caption-test extension failed on stale fixture ink; renderer owner corrected explicit damage/immutable fixtures, combined target retry pending. Text cache remains removed. Latest diagnostic-image Settings and Home capture owner verified intact with original hashes; withdrawn corruption claims must not justify a renderer workaround. Next combined image includes broadened title trace for further evidence.


- Scene-local text measurement regression reproduced on remote receipt `1771898b6d714e60a983c4bf0fdca413`: 24 identical-caption requests invoke the port 24 times; all 314 native cases and 1,518 TypeScript tests pass. Bounded reuse authored in native layout only: at most 16 successful entries, text/role/theme at most 128 bytes each, exact text/role/width/theme/generation/wrap/max-lines matching, no retention across scenes. Regression covers fresh-scene consultation, differing constraints, long-text bypass and failures. Green remote qualification pending; hardware savings unmeasured. Renderer owner has independently qualified trace-gated title diagnostics and decoder; include those and 16 SDK cases in the next target.

- Correction to latest-image repaint report below: reinspection shows intact Home title. Original Home BMP matches the checksum recorded at capture, PNG is pixel-identical, and restored Home has the identical bitmap hash. No capture overwritten/rerun. The previous latest-Home "ter status" observation was erroneous; do not use it as a reproduction. Latest Settings capital remains ambiguous pending exact scene/text/bounds/clip diagnostics. Earlier installed-image capture-owner defect and simplified renderer green tests remain separate evidence; no production renderer fix justified yet.

- Latest installed-image repaint verification completed: eight navigation captures, Home restored, injection disabled, serial closed. Print title intact in this batch, but Home after returning from Print reads "ter status" (missing "Prin"), and Settings loses part of its initial capital. Renderer owner received exact cases/captures for interleaved-scene investigation; isolated narrow-clipping regression passes all 16 SDK tests but does not reproduce/fix installed loss. Keep repaint acceptance open. Remaining measured performance priorities: scene placement 37.872 ms, scene setup 9.840 ms, transaction model 11.9905 ms, scene-effect copy 11.120 ms and LCD tail ~33.6 ms. Round placement has three iterative measurements plus final-width measurement; renderer currently recomputes text glyph layout per request. Any memoization must preserve all request constraints and resolved font/spacing semantics; savings not yet measured.

- Direct theme-comparator image physically installed after explicit capture-owner custody return: firmware receipt `299cff0cde1645edbf75e8cee8f2a580`, 6,224,624-byte app SHA256 `08b9e3f82d25a926c2d0a559170fa39ede55e5083772d6c3df8432a6b8e0752b`; flash hash verified, normal mode restored. Twelve settled exact-request trials: median input-to-frame 138.479 ms, final LCD completion 172.1235 ms (maximum 173.040 ms), dispatch 2.580 ms; scene damage 7.2705 ms versus 65.2285 ms, placement 37.872 ms. LCD completion is scheduler-observed, not optical. Capture owner found partially erased title prefixes during Print/Home/Settings navigation on the preceding installed image; repaint remains failed acceptance, and eight new-image captures are running separately from timing. Renderer owner investigates draw/flush source; latency lane preserves that ownership.

- Theme-comparison allocation regression reproduced on receipt `ab199cfba21d4b48acf24e730725d2b4`: unchanged sample themes allocate 118 times; all 314 native cases and 1,518 TypeScript tests passed. Direct semantic comparator authored with differential serialized-leaf/map/variant/ramp cases and inactive PartLength equivalence; green qualification passed receipt `60458bbd1aa54e73ae631a834b30e0fb`: unchanged theme comparison zero allocations, 314 native cases and 1,518 TypeScript tests / 4,533 assertions, sanitizers pass. Firmware receipt `299cff0cde1645edbf75e8cee8f2a580` passes 15 SDK cases; app SHA256 `08b9e3f82d25a926c2d0a559170fa39ede55e5083772d6c3df8432a6b8e0752b`, not flashed. Await USB custody return from circular-panel capture owner before physical qualification.

- Combined image physical result: 12 settled request-correlated focus trials median input-to-frame 195.596 ms and final LCD completion 230.095 ms (maximum 231.015 ms), versus 537 ms initial / 384 ms prior. Full repaint tail reduced to ~34.5 ms. Stage medians: scene setup 9.887 ms, resolve 4.108 ms, measure 5.361 ms, place 36.725 ms, decoration 1.791 ms, damage 65.228 ms; cached theme resolution 0.005 ms. Initial 400 ms trace window overflowed with idle entries and was excluded; 150 ms window retains exact input request, frame and all three LCD completion events. LCD completion is scheduler-observed, not optical. Next: remove theme JSON allocation from damage comparison, preserving canonical semantic equality; red allocation regression running.

- Combined shallow-copy/theme-cache/damage and caption/font firmware qualifies on receipt `0bd7321024e54714bab791558049c44c`: 15 SDK tests, exit 0, cleanup verified; 6,223,488-byte app SHA256 `674d5751a8a7dc3aaf70160718eaa41bb3dc91022a05841195d2e33fdbd1c2f2`. App flashed at 0x20000 with hash verification after storage owner restored normal UI/application ownership and released custody. Normal mode restored; 12 settled response trials running, machine control disabled.

- Scene-copy allocation regression reproduced on receipt `d219b1c9b49246a2b013143eca280a3f`: copying a shell with 320 descendants allocated 130 times versus 1 for the same shell without descendants. Other 314 native cases and 1,518 TypeScript tests passed. Shallow aggregate-decomposition copy passes receipt `c32c4b3ba951453dbc3af9494ea44ce9`: populated and empty both allocate once; 314 native cases, 1,518 TypeScript tests / 4,533 assertions pass with sanitizers, zero idle allocations. Hardware savings unmeasured. Combined target attempt `1425432c5a164b2bbfeb41e968d4e9f0` failed SSH banner exchange before worker receipt; exact remote source preserved, fresh target retry pending.

- Remaining scene-cost lead (source census, not measured savings): `Builder::resolve` copies each complete `NodeDefinition` subtree before clearing children and resolving them again. Current demo home root has 29 authored nodes but causes 138 node copies (109 redundant descendant copies); round variants range from 14/43 to 39/194 authored/copy counts. Latest qualified image includes scene-resolve/measure/place/damage trace stages; use hardware measurements to prioritize this against text measurement and damage cost before wider representation changes.

- Qualification update: resolved-theme caching and retained-paint-order damage tracking pass 298 native cases, 1,514 TypeScript tests / 4,517 assertions and sanitizer/allocation checks (receipt `28552d99e78b4510a75ae3025145f8c8`). Target receipt `e27acdf422534899829dceebff204e32` passes 13 SDK tests; app SHA256 `6cdd40d8496e3c6af0ac1e7495c9c0d8b61f55cb7bbe04881bf3652c566ab835`. Not flashed or physically timed: preserve user-mounted SC-SDCARD and SC-FLASH. Six stale damage fixtures corrected; strict types found a separate readonly-map narrowing error, corrected with a type-only assertion; strict check passed on receipt `474e682ce2774a78ad934e6ac7c0fd04` after type-only mapping/test narrowing corrections. Hardware qualification awaits explicit temporary unmount/flash/test/restore permission.

- [ ] In progress: optimize confirmed scheduler, rendering and content-loading bottlenecks while preserving interaction semantics. Static idle-tick fast path passed 296 native checks and 1,511 Bun tests including cross-language parity; 100 idle ticks dropped from 103,900 allocations to zero. Fresh receipt `27d113c369de4447b83ff1dfe96dcc25` also qualifies round-layout removal of redundant measured-tree copies: 296 native checks, 1,511 Bun tests / 4,512 assertions, zero failures, verified remote cleanup. Host timing is not device timing.
- Interface-flash startup now checks one 512-byte sector and skips the 4 MiB erased-partition scan when an existing filesystem is present; first-use blank checks read in 4 KiB chunks and formatting still requires every byte to be erased. Target receipt `29fd5dc460c04526897be81a748f7e4d` passes all 17 SDK tests; focused sanitizer storage receipt `cceb397422d64dbdb9e2f0f88c54e1cc` passes. The 5,073,408-byte app SHA256 is `4d94d74939b4b433e9179b24f0c318424e93e463cd268c705607668c17142fc3`. Full-app no-SD QEMU job `52bea1188eb842f49aadbe81c79fd03f` passes all 17 SDK tests and screenshot review: internal-demo Home, BOOT focus movement, PWR navigation to Print and Settings fit; its UI source matches the current UI edits, while QEMU bypasses the later flash-mount change. Physical startup timing and side-button GPIO remain unverified pending shared S3 custody.
- [ ] Target/device qualification: optimized target compiled but exceeded the reduced 6 MiB OTA slot (receipt `a8eb36b1e1fc439b9ac92deebd8ca458`, application `0x6de8d0` bytes). USB owner is repairing image fit and holds physical custody; no optimized image has been flashed. Missing temporary probe did not establish the build outcome; the retained receipt did.
- [ ] Native immutable-definition sharing: audit found whole-definition replacement only at activation/plugin adoption and whole resolved-map replacement after scene construction. Authored screen trees and resolved definitions now use shared const ownership; mutable transaction state is unchanged. Sanitizer qualification passed 297 native checks and the TypeScript parity suite (receipt `6cc38bcca699445593647eb50fa1f856`, remote cleanup verified); 100 definition/session copies allocate zero times and mutable state isolation passes. Target compilation and physical measurement remain pending. Configuration borrowing alone measured median final LCD completion 522.6 ms across 12 focus trials; still insufficient.
- [ ] In progress: separate render theme/layout/frame timing on the device and reproduce full-frame damage caused by changing key hints. Diagnostic target and regression-only remote qualification running; preserve retained-node paint-order correctness when optimizing damage.
- Diagnostic target receipt `df733083b25f4a529edf90536360d17b` passed 13 SDK tests and remote cleanup; app SHA-256 `868973e3c95bd304af0e130cb41758a585a20d3b2274d32aec7cc3c05879840c`, flash verified and normal mode restored. Ten steady render traces: config copy 10.2 ms, theme resolution 25.3 ms, scene build 123.9 ms, frame/index storage 6.0 ms, focus order 0.45 ms, render-effect copy 11.1 ms.
- Repaint regressions reproduced over-invalidation on hint replacement and missed full damage on retained-node reorder with unequal counts (red receipt `eb76ba85a6fd41548640063f7b2b7ca6`). Corrected native/TS algorithms compare retained-node relative order; sanitizer/parity and target runs pending. Initial real-focus test used unsupported control name; corrected to encoder before green run. Independent source review found no correctness issue.
- Theme-cache source now resolves immutable screen themes once, invalidates every stack entry on valid theme changes and invalidates adopted theme chains/plugin screens. Scene builder borrows config with explicit effective theme; current/suspended theme regression added. Independent source review found no missing invalidation; sanitizer/parity and target runs pending.
- [ ] Verify focused regressions and target build remotely, then establish physical input-to-display latency before claiming device responsiveness.

## Thirty-screen printer demonstration


## Adaptive preview and four-theme panel redesign


## Icons and complete UI authoring manual


## Component library (goal started 2026-10-14; spec docs/superpowers/specs/2026-10-14-component-library-design.md)
- [ ] 9 Remote qualification: verified 2026-10-16: native core step (`run_remote.py --check-types --check-native`) exit 0; TS `tsc -p tsconfig.json` clean; `bun test packages/core` 1514 pass (4 local-refusing parity tests covered by the remote native run); `bun run test:browser` 135 pass; browser-platform test typing of 090-canvas fixed (remaining `tsc -p packages/browser-platform/tsconfig.test.json` errors are in 160-package-theme-unit.test.ts, interface-redesign agent). ESP32 target job 068e0257f91946da82c268963244f4c2 compiled, 15 of 16 SDK tests pass; the one failure is the renderer-caption agent's open regression test `headless_renderer.test.cpp:195`. 2026-10-16 native parity now covers all 141 kinds (generated `kind-*.json` fixtures; machine kinds replay a full machine snapshot and a disconnect; remote native run exit 0); found and fixed wifi_status/power_status reading measurement objects as numbers. The earlier "machine snapshot fields not mirrored natively" caveat was wrong: the C++ core encodes homed, endstops, machine_axes, outputs, alarms, power, network and the rest. Manual site re-qualified after the fix (ni-build job eef74d1df8f740919e3bf58c23aac55c, all exits 0; 204 pages at 1500/390 px, 872 checks, 445 links); remote ESP32 target build exit 0 against the current registry; all 141 kinds x (light + material-dark + blueprint-dark round + cyberpunk-dark round) = 620 native parity fixtures pass (remote exit 0). Still open: round-display browser render check (no Chrome extension connected this session), real-hardware behavior of the library. 2026-10-16 late: library now 146 kinds (autocomplete and context_menu still unwritten: the safety hook blocked the agent's command on the text `state.<name>.key`); native parity of 640 fixtures (146 kinds, blueprint-dark round on the default chord layout) passes remotely; ESP32 target build: three attempts did not complete (first two hit other agents' since-fixed bugs; the last two lost the ssh route to ni-vm, "No route to host" 2026-10-16 ~13:00) - ESP32 compile of the library is UNVERIFIED; screenshot-found defects (negative draw sizes on round chord layout, 4 missing icons, E-STOP label overflow) fixed and guarded by test 094; pixels re-shot remotely (3 themes x 11 lab screens) and viewed: E-STOP fits, icons render, round chord layout clean; autocomplete and context_menu are documented as covered by combobox and menu (see components-gaps-disposition.md).


## ESP32 serial debugging and composite USB storage (2026-10-15)


## Interface-family redesign and adaptive pages (2026-10-15)


## Mount both ESP32 USB content volumes in Linux (2026-10-15)

## Device-carried storage names (2026-10-15)

## Wi-Fi, settings, text entry (2026-10-16; design in docs/wifi-setup/DESIGN.md)
- [ ] Lane A: `set_setting` action + `settings`/`network`/`live` host roots + HostRootChanged in schema, TS core, native core, parity fixtures.
- [ ] Lane B: config.yaml settings store on SD, network status/reconfigure/scan/internet probe/ISS fetch, brightness apply, host tests.
- [ ] Lane C: text-entry screen with grid mode and two-level scan mode (firmware + browser), secret/charset props.
- [ ] Lane D: demo Wi-Fi/display/live screens, browser preview, ui-manual documentation updates. (Authoring and docs done. Remote: native demo admission, browser-platform tests, vue-tsc and web build pass; the settings example passes the manual browser check. Still failing, owned elsewhere: qualify-demo.ts numeric-editor step and qualify-browser.ts local-editor step (entry screen replaced the inline spinbutton), qualify-design.ts 720p Home (Controls card overlaps Prepare), interface_sets.ts and qualify-interface-redesign.ts types. Not ticked until the integrated scripts exit 0.)
- [ ] Integrate, remote target build, flash, drive over USB with screenshots, persistence check, HTML report docs/wifi-setup/index.html, CHANGELOG.

## ESP32 button input latency (2026-10-16)
- [ ] Measure press-to-LCD time on hardware for the input-before-render change (edge-time stamped BOOT/PWR events, input dispatched and its frame handed over before the display tick, touch read back-off; host inputs 240 checks and button gesture 57 checks passed, ESP32 target build receipt d8eccba9153b48978ecd4ccc592cd9ba compiled); the scene-rebuild dispatch time and the 25 ms release debounce are unchanged and still bound the latency.

## Content and fonts on the SD card (2026-10-16)
- [ ] Build and verify the SD tree on hardware: demo, all 12 interface choices and recovery. The recovery text now names the content folders and installation guide; device verification remains open.
- [ ] Code-size follow-ups outside this change: 184 KB `esp_app_desc` rodata and 117 KB `floating_to_chars` are code trimming, not content.

- [ ] Retained scene (native core, scene_cache.{hpp,cpp}): implemented and host-qualified (18 differential cases, sanitizer clean; focus-move frames run 0 layout passes). Remaining: measure press-to-LCD on the ESP32 with a target build, and let the prefetch lane build neighbour scenes through `produce_scene`/`commit_scene`.


## Panel screen taxonomy and usage research (2026-10-18)
- [ ] In progress: reconcile user archetypes, all canonical task frequencies, prevalence limitations and 168 setup/daily/troubleshooting/maintenance timelines. Independent review recovered completely; 966 unsupported elapsed durations set to unknown, all42 fault counting policies explicit. Verified84 parent-derived maintenance dependencies and966 unique action instances. Added explicit claim-level assumption status to all966 actions and removed672 unsupported generic manufacturer-support assertions. Verified three official maintenance sources and added exact task anchors for Prusa i3 inspection and Trotec optics checks. Retained two edition-specific vendor frequency charts with respondent/company denominators and unnormalized published percentages (Sculpteo2021 totals99%, Admasys2021 totals101%); independent source review passed; all118 Python research tests and12 Bun tests/42 assertions passed. Offline atlas/model verifiers and regenerated audit freshness passed. Updated physical-reference builder fixture to isolate optional inputs without weakening budget assertions. Remaining: broader claim-specific primary evidence and exact-machine cadence validation.
- [ ] Map tasks to all researched screens, compute reproducible scenario importance and sensitivity without implying measured population shares. Current gaps and qualified boundaries are retained in completion-audit.json, allocation-coverage.json and residual-attention-review.json; preserve separate conditional worlds, physical-reference exclusions and unresolved attention. Historical allocation qualifications are preserved verbatim in TODO.archive.md.
- [ ] Publish the offline research document at docs/panel-task-research.html; verify all assets, desktop/390 px rendering and image dialogs.

## Panel research: finite hypothetical all-state model





- [ ] Rendered desktop/mobile acceptance remains unverified under the existing browser access refusal. Empirical usage remains unknown; analytical assumptions are explicitly labelled. Qualification jobs are terminal and monitors cleared; the original research goal remains active rather than claiming full acceptance.

## Panel research: relative task demand presentation








- [ ] Resolve the13 Prusa/Ruida task-association holds in prusa-ruida-functional-review.json: distinguish documented missing task concepts from unknown controls/record boundaries; add only distinct source-supported task outcomes and retain null demand when evidence cannot resolve them. Rendered acceptance and empirical usage remain unverified.









- Scratch custody incident2026-10-18: prevalence-source worker ran scratch-reaper with stdout piped to tail -1 after a dry run. Retained summary examined57/deleted3/kept54; per-target deletion lines were discarded and the reaper has no persistent deletion log. Three deleted targets and any pruned empty parents cannot be identified from retained evidence. Further cleanup stopped; panel sources verified intact. No recovery claim or cross-project cleanup authorized.








## Panel task research: missing-family source routes





- [ ] In progress: reconcile retained WAZER waterjet and Brother PR1000e embroidery primary-manual screen routes with the research catalogue. Keep documented transitions, unknown identities and hypothetical workload separate; verify source hashes, exact pages, images, mappings and derived outputs before claiming coverage. Direct parent readback of Brother PDF76–79 / printed74–77 and source checksum is retained in embroidery-functional-review.json; two precise functional-type proposals await independent semantic review, with historical uncertainty preserved.
- [ ] Complete conditional-configuration viewer acceptance: exclusive workload timelines and local results; phase estimates, missing phases, owner bindings, assumptions, residual attention and null versus zero. Numerical and focused browser qualifications are preserved in TODO.archive.md. Exhaustive image/dialog, lazy-loading and all-state desktop/390 px acceptance remain open. (CRITICAL: Don’t use main dev server on port 18474. Set PORT=0, run separate server.)
- [ ] IN PROGRESS: qualify the complete current research model and derived viewer: source freshness, conservation, full Python/Bun checks, desktop/390 px configuration switching, lazy loading, every image/dialog, null versus zero and timeline readback. Current catalogue acceptance passes at 1440/390 px: 2107 identities, image loads and dialogs at each width, zero card overflow/errors; receipt 098d43f1f2c44b9b8c22cccfae00121a, all 2198 runtime-source hashes match. Evidence is in browser-acceptance.json; historical evidence is in TODO.archive.md. All configuration combinations, timeline/null readback, primary-source image fidelity and empirical/hardware acceptance remain open.
- [ ] Integrate source-qualified machine-family routes and validate desktop/mobile presentation when the authorized browser surface permits it.

- [ ] Ruida task adoption held for proposed-task rendered acceptance: independently proposed backlash-value configuration and conditional reset-cancellation request records are published as unadopted research. Isolated consumer qualification reproduced verifier rejection of unmodelled task records and blank phase display. Explicit unknown phase/model-coverage contract passes215 Python/27 Bun tests; isolated169-task generation preserves1,590 scope outputs and emits336 held-unknown decisions without episodes. Isolated full build/audit/both verifiers pass; proposed-task rendered acceptance remains unverified after browser policy rejected local-file access and prohibited workarounds. Keep proposals held before registry integration; preserve unknown frequency/duration, null versus zero, and composite-control scope. Advisor packet preparation was rejected by automatic sensitive-path review and was not retried.







- [ ] Reconcile remaining research acceptance gaps against completion-audit.json, preserving unknown population frequencies, missing native-state evidence and full-corpus rendered acceptance.


## Parallel SD interface switching — requested 2026-10-20


- [ ] In progress: verify persistent selection and immediate home navigation: browser50 tests/5346 assertions pass; real pointer CNC Home→Settings→Choose interface→Laser Home and automatic Laser Home restoration after reload pass on the qualified browser artifact, with no warnings/errors. Fixed reproduced ownerless-core-frame recovery erasure: behavioral RED receipt30a72d859aec416b9fde4a81faa5adac; guarded host GREEN fa9f49df6b6a4944944856ece0c45acb, SDK16 tests GREEN002dcd26c8b745c28bc22f4170c5623f and matched-board compilation2b32c995fb7948078082360606b11d7d. Modified emulator preserves nonzero recovery pixels through capture; production OTA boot, physical black-screen startup and physical SD switching remain unverified. See sd-interface-switching-qualification.json for diagnostic interventions and source hashes.
- [ ] Publish manifest/install contract, exhaustive coverage and bounded runtime acceptance.










## I.C.T N6 shared camera and System purpose review (2026-10-22)

- [ ] Reconcile full objective audit: task coverage, absolute/relative frequencies, user prevalence, four-phase timelines and screen importance, with evidence separated from hypothetical assumptions.

## Current task-to-screen ownership follow-up (2026-10-22)

Completed waterjet audits, assumptions and publication checks are retained in TODO.archive.md. Current verified projection:750 unresolved rows; the first remaining screen-catalog task is to resolve 31 uncertain functional classifications and verify category/image presentation.

- [ ] Resolve the 31 retained uncertain functional classifications against cited source evidence, then continue reconciling unresolved result rows and task ownership. The count is from classification-review-coverage.json; preserve analytical-versus-empirical boundaries.




## Descriptive research annotations: bounded pilot (2026-10-23)
- [ ] Continue reconciling source-qualified task ownership and numerical gaps; 750 unresolved rows remain explicit. Full-corpus visual and empirical usage acceptance remain open.

Completed adaptive input refinement (2026-10-23): see TODO.archive.md and adaptive-input/refinement-verification.json.

## Four connected screens (2026-11-03)
- [ ] IN PROGRESS: Fix long-bar touch and buttons. Host input425 and background218 checks pass; the manufacturer touch transaction and demo-only worker validation are flashed/hash-verified. A 60 KiB worker completed built-in validation without reboot in an INFO diagnostic, with at most 3,356 bytes reported free; unqualified content uses the original path. The final build booted without serial panic for 65 seconds. Physical touch, button responsiveness and reboot behavior remain unverified. Do not drive expander bit 5 until board revision is confirmed.
- [ ] Square screen removed from this goal by the user; no further work on it.
- [ ] Verify five-inch display and touch with built-in content. The user reports screen-switch glitches remain. A single-framebuffer 64-byte-cache-line diagnostic is flashed/hash-verified and boots; settled input gaps were 27–35 ms. Its visual behavior is unverified; user check requested. Candidate source remains in task scratch and is not integrated.
- [ ] Qualify all remaining physical behavior, including round-screen operation; the user reports the round screen works.

## CrowPanel 5.0 display glitch (2026-10-31)
- [ ] User visual check of the two-framebuffer experiment and touch; loop on feedback and resolve its input-latency regression before integration.
- [ ] Host tests via remote_validate.py host: run once, FAILED on a heap-use-after-free in native/core/src/runtime.cpp:170 (gesture reorder code, not the CrowPanel work); board_profiles.test.cpp result not seen; rerun after that is fixed
- [ ] End-of-work size measurement (flash/RAM, optimized and unoptimized), then delete scratch builds 1-15

## Waveshare ESP32-S3-Touch-LCD-3.49 bring-up (2026-10-31)

- [ ] Compile the `waveshare-349-bar` target on ni-vm (`remote_validate.py target --confirmed-board-profile waveshare-349-bar`); the run is in progress, verify its receipt before ticking this
- [ ] Host regression tests for the new profile (`remote_validate.py host`, board_profiles suite); a pre-existing heap-use-after-free in native/core/src/runtime.cpp is out of scope and must be reported separately if it is still present
- [ ] Detect the board on USB (not enumerated at 20:24 on 2026-10-31); `esptool flash_id`, back up the full vendor flash to scratch, then flash bootloader, partition table and app after reserving `long-bar-esp32-s3`
- [ ] Physical check of the panel (screen, orientation, touch) through the framed debug client; release the resource and post the chatroom release
- [ ] End-of-work size measurement against mainstream Smoothie (optimized and unoptimized), then delete scratch builds

## Screen YAML RAM reductions, items 1-5 (2026-11-20)
Owner: this goal. Item 6 (shared variant subtrees, a content-format change) was dropped by the user; no YAML or SD-card content changes. Native core only; TypeScript semantics unchanged.
- [x] 1. Device decode path (load_screen) keeps no source locations; on failure re-run the legacy whole-tree path with locations for the exact error.
- [x] 3. Cursor line reader over the original bytes: no text copy, no per-line table.
- [x] 4. Streaming node-at-a-time screen decode (success-only fast path, legacy fallback for errors); differential test against the legacy path over all corpus YAML.
- [x] 2. Opt-in viewport variant filtering: impossible variants are validated then kept as empty placeholders (indices unchanged); prune viewport fixed per runtime (not in the cache key); ViewportChanged altering size/shape/density refused while pruning; firmware enables it.
- [x] 5. Compact NodeDefinition: rare fields out of line (host sizeof 1,760 -> 1,312 B; static default widget costs 304 B DRAM on the S3).
- [x] Qualification (run_remote.py, check_native, TS parity), heap probe before/after, firmware size before/after, CHANGELOG.

## Screen frames and embedded screens (2026-11-20)
Plan: docs/plan/2026-11-20-screen-frames-and-embedded-screens.md (progress ledger at its top). Owner: /goal in this checkout.
- [ ] IN PROGRESS: Task 1-2 compile check through ni-build of the frame data model and decoder edits, then composition wiring (Tasks 4-5). Nothing built or tested yet.

## Targets and Raspberry Pi (2026-11-21)
Plan: docs/plan/2026-11-21-targets-manifest-and-raspberry-pi.md (steps and gates are in its section 10).
- [x] 1. Glossary, targets/ schema, nine manifests, tools/targets/targets.py (--write/--check), documentation/targets.md, firmware/tests/tooling/test_targets.py (8 tooling tests pass with test_list_targets).
- [x] 2. Dependency-direction check tools/targets/check_dependencies.py (one allow-listed violation: native/core/src/internal.hpp debug hook, expires 2026-12-31, fixed in step 4); 4 tests.
- [x] 3. Host-capability vocabulary + generated schema, TypeScript and C++ header; C++ test passed on ni-vm (job b0363989627c4b9586b825b57b53535c), bun test 2 pass.
- [ ] IN PROGRESS: 4. Linux host: renderer, engine fixtures (14.6) and live engine-driven demo render with assets and tap navigation (14.12) pass on x86_64 headless (SDL substituted). Remaining: WAMR Linux port, then a runnable host app (`--drm/--touch` live loop compiled, unrun) wiring transports.
- [x] 5. Linux transports: serial/UART, HTTP, V2 WebSocket, machine-service replay over a pty; ASan/UBSan clean (plan 14.8-14.10). Hardware checks unverified.
- [x] 6. DRM/KMS backend, evdev input, aarch64 build through ni-build (plan 14.11; aarch64 ELF linked, not run; DRM/evdev unverified on hardware: no Pi).
- [x] 7. Pi image (rootless assembly on ni-vm, plan 14.14): builds; boot, exit-to-desktop and power-cut tests unverified (no Pi), manual steps in documentation/targets.md.
- [x] 8. Measured results in documentation/targets.md, changelog entries, CLAUDE.md glossary pointer.

## Screen context menu (2026-11-21)

- [x] Implemented and qualified the three entry paths and read-only menu. The [implementation plan](plan/2026-11-21-screen-context-menu.md) records browser, native, WebAssembly, ESP32-S3 build and emulator outcomes, plus the physical verification limits.
