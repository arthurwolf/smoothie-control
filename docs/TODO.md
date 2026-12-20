# Panel research TODO (goal: panel research in docs/research/panel-research/)

History: see TODO.archive.md, TODO.archive-part-5.md, TODO.archive-part-6.md, TODO.archive-part-7.md

## Shift notes
First 242: docs/research/shift-notes-status.md.
- [x] Map 335 notes in plan/2026-12-20-shift-notes.md.
- [ ] In progress: six pilots, repairs and replay. See plan/shift-verification.md.
- [ ] Round panel image size with the new demo screens (2026-12-18, committed firmware plus new screens and the compressed demo budget): 5,991,952 bytes, 24/24 emulator tests pass. It fits the 6 MiB first application slot but not the 5 MiB second one; the whole embedded demo is 628,623 bytes, so the image is over 5 MiB even without it (default build; the size-optimized build is unmeasured). These screens build only with the uncommitted compressed-size demo budget in firmware/tools/embed_demo.py. The previously failing notification-removal emulator test now passes in the separate 25-test firmware suite (receipt 0aa1a8a7e9624565bb25594e597378de).

## Global machine alarm
- [x] Trace alarm telemetry and implement a persistent shared alarm overlay with unlock and home; browser loopback interaction passed.
- [ ] In progress: targeted alarm, machine, browser and firmware-host checks pass; S3 builds pass but exceed the smaller OTA slot. Full shared suite: native passes, six unrelated component/theme count assertions fail after concurrent changes; physical panel unverified.

## Interaction performance (plan/2026-12-15-interaction-performance.md)
- [x] Verify round recovery, selection and custody.
- [x] Matched focus, press and navigation baselines (see plan for coverage).
- [x] Record 52 candidate decisions and fix eight confirmed defects with regression coverage.
- [x] Compare integrated timings and memory on the recorded workloads, verify final panel state.
- [x] Implement 24 follow-up panel changes and verify host display, USB queue and target tests.
- [x] Restore round USB recovery, complete paired demo, reinstall normal optimized firmware and repeat saved interface.
- [ ] In progress — finish matched performance coverage and resolve the black long-bar screen (plan/2026-12-16-bar-display.md). The latest firmware update was accepted but did not confirm startup; the board is absent from USB and reconnection was requested. A replacement using the previous working configuration passed 25 emulator tests but is not installed. Physical visibility, prefix-transfer compatibility and complete physical acceptance remain open; see the performance plan for browser and timing evidence.

## Power observations side controls (2026-12-06)
- [ ] Verify rotated text on the ESP32 display.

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

## Brother embroidery selection allocation (2026-10-19)
- [ ] In progress: resolve remaining source-route and individual-attention gaps, including waterjet; documentary route coverage does not establish exhaustive embroidery coverage or empirical timing. Browser acceptance remains unverified.

## Circular-panel remote button capture

- [ ] (in progress) Restore and qualify the unchanged internal demo without SD: compressed S3 members and compiled fonts render Home, but no-SD receipt942251a6286542edb0fb8624506b96bb failed visual navigation acceptance despite SDK16 passing. Host admission reproduces Unknown primitive kind; composition now supplies the generated shared component registry to runtime and package validation. Requalify complete-demo admission, full no-SD navigation, then the exact installed image/startup. No media writes or partition changes; recovery retains S3 custody.
Latest emulator evidence: receipt `4f731786ba0344929dfb444159da2372` reaches real Home and Settings; Settings title is missing its initial ink, and six asset failures retain icons/droplet.png / resource_limit. Added emulated-only rejection-reason/bulk-block logging to isolate the exact admission branch. Home restoration/Wi-Fi and physical combined-image acceptance remain open; do not treat successful runner exit as visual acceptance.
Current qualification: real-demo emulator receipt `2ad4f9c342f04cd686f5d1422c03bd4f` exits0/cleanupverified; inspected Home and Print icons/text. Prior emulator-owner dependencies below are historical: this lane now repairs the emulator directly. Settings/asset-status/return capture extension is authored and awaits execution; physical console, Wi-Fi appearance and combined-image acceptance remain open.
- [ ] In progress: qualify the asset-read coalescing repair across real demo navigation and Wi-Fi. Emulator receipt `60249b818e5643f89207cb0435e30e34` passes with Settings row icons restored and no asset rejection; repeated frame reads had exhausted the storage backlog. Emulator receipt `20faeb8e0ad24087ae71740b6a3378b9` passes Home/Print/Settings captures. Pixel comparison confirms intact shared “Printer” prefixes; apparent missing-letter reports were visual-reading errors, so no speculative clipping workaround was applied. Combined emulator receipt `b0d96a7a81f5460ebe1e642960769805` passes eight inspected captures and all 16 SDK cases, cleanup verified: five BOOT taps scroll focus to Wi-Fi, PWR opens Wi-Fi with correct icons, asset failure count 0, Home restores. Physical original-S3 target receipt `0d37afad2c2e4f6a8142cda5c46a973a` also passes compilation/SDK16, not flashed. S3 is absent from USB; its authorized reset helper refuses serial-not-found, custody released. Physical combined-image qualification and loading measurements remain open pending reconnection; neither board is held. Investigation history: docs/TODO.archive.md.

## ESP32 screen-transition latency (2026-10-16)
- [ ] In progress: establish cold, warm and retained-screen navigation timing with exact input admission, target screen/frame identity, asset readiness and final flush completion. Existing focus-only measurements do not qualify screen changes. Navigation implementation owner is pane3906; preserve its runtime/definition-cache/prefetch/input changes. Independent evidence tooling owner is pane3569.
- [ ] Idle-time content work (code written, no hardware run): no boot-time per-member package validation, idle prefetch of reachable screens (depth 1, 2 supported, 512 KiB PSRAM cache, decode-ahead) and a core decoded-screen cache; design in `firmware/docs/integration.md` "Idle-time content work". Open: device cold/warm timing of the new nav marks (nav_storage_read, nav_activate, nav_present, nav_lcd) and the scene lane hook `BackgroundContentEnvironment::on_screen_prepared`.
- [ ] Integrate dominant-cost fixes with navigation owner, qualify shared runtime and target, then compare actual cold/warm/new/back transitions and check final pixels. Device acceptance currently awaits recovery: SD owner pane3907 retains USB after a hash-verified shared-image flash on 2026-10-16 22:41 followed by absent USB enumeration. No boot log or exact retained installed hash is available; source-only startup review found USB gated on hardware/display readiness, while SD-font loading occurs later. Coordinate explicit custody return and verify a surviving qualified artifact before timing; do not infer installed success from compilation. User superseded the manual BOOT/PWR prerequisite with complete serial button-trigger control and screenshot-driven UI testing; manual-press reservation released, serial testing still requires explicit coordination with the panel acceptance owner. New diagnostic presentation/submission identities are under remote target qualification; The analyzer now requires an exact nav_origin link to input admission, matching nav_activate/nav_present request IDs and the immediately preceding target frame_scene; collector verification of the target screen and settling remains required. Filtered navigation trace host qualification passes receipt `82cc5fcc20dc41cc9da346b1a812405c` (protocol/USB/storage regressions plus nine client tests, cleanup verified), including retention of `nav_*` stages without scheduler noise. Target retry follows correction of undefined helper calls, the asynchronous interface-family capture, and explicit LVGL 9.2.2 memfs drive configuration in both firmware and SDK-test projects.

## ESP32 interaction latency optimization (2026-10-15)















- [ ] In progress: optimize confirmed scheduler, rendering and content-loading bottlenecks while preserving interaction semantics. Static idle-tick fast path passed 296 native checks and 1,511 Bun tests including cross-language parity; 100 idle ticks dropped from 103,900 allocations to zero. Fresh receipt `27d113c369de4447b83ff1dfe96dcc25` also qualifies round-layout removal of redundant measured-tree copies: 296 native checks, 1,511 Bun tests / 4,512 assertions, zero failures, verified remote cleanup. Host timing is not device timing.
- [ ] Target/device qualification: optimized target compiled but exceeded the reduced 6 MiB OTA slot (receipt `a8eb36b1e1fc439b9ac92deebd8ca458`, application `0x6de8d0` bytes). USB owner is repairing image fit and holds physical custody; no optimized image has been flashed. Missing temporary probe did not establish the build outcome; the retained receipt did.
- [ ] Native immutable-definition sharing: audit found whole-definition replacement only at activation/plugin adoption and whole resolved-map replacement after scene construction. Authored screen trees and resolved definitions now use shared const ownership; mutable transaction state is unchanged. Sanitizer qualification passed 297 native checks and the TypeScript parity suite (receipt `6cc38bcca699445593647eb50fa1f856`, remote cleanup verified); 100 definition/session copies allocate zero times and mutable state isolation passes. Target compilation and physical measurement remain pending. Configuration borrowing alone measured median final LCD completion 522.6 ms across 12 focus trials; still insufficient.
- [ ] In progress: separate render theme/layout/frame timing on the device and reproduce full-frame damage caused by changing key hints. Diagnostic target and regression-only remote qualification running; preserve retained-node paint-order correctness when optimizing damage.
- [ ] Verify focused regressions and target build remotely, then establish physical input-to-display latency before claiming device responsiveness.

## Component library (goal started 2026-10-14; spec docs/superpowers/specs/2026-10-14-component-library-design.md)
- [ ] 9 Remote qualification: verified 2026-10-16: native core step (`run_remote.py --check-types --check-native`) exit 0; TS `tsc -p tsconfig.json` clean; `bun test packages/core` 1514 pass (4 local-refusing parity tests covered by the remote native run); `bun run test:browser` 135 pass; browser-platform test typing of 090-canvas fixed (remaining `tsc -p packages/browser-platform/tsconfig.test.json` errors are in 160-package-theme-unit.test.ts, interface-redesign agent). ESP32 target job 068e0257f91946da82c268963244f4c2 compiled, 15 of 16 SDK tests pass; the one failure is the renderer-caption agent's open regression test `headless_renderer.test.cpp:195`. 2026-10-16 native parity now covers all 141 kinds (generated `kind-*.json` fixtures; machine kinds replay a full machine snapshot and a disconnect; remote native run exit 0); found and fixed wifi_status/power_status reading measurement objects as numbers. The earlier "machine snapshot fields not mirrored natively" caveat was wrong: the C++ core encodes homed, endstops, machine_axes, outputs, alarms, power, network and the rest. Manual site re-qualified after the fix (ni-build job eef74d1df8f740919e3bf58c23aac55c, all exits 0; 204 pages at 1500/390 px, 872 checks, 445 links); remote ESP32 target build exit 0 against the current registry; all 141 kinds x (light + material-dark + blueprint-dark round + cyberpunk-dark round) = 620 native parity fixtures pass (remote exit 0). Still open: round-display browser render check (no Chrome extension connected this session), real-hardware behavior of the library. 2026-10-16 late: library now 146 kinds (autocomplete and context_menu still unwritten: the safety hook blocked the agent's command on the text `state.<name>.key`); native parity of 640 fixtures (146 kinds, blueprint-dark round on the default chord layout) passes remotely; ESP32 target build: three attempts did not complete (first two hit other agents' since-fixed bugs; the last two lost the ssh route to ni-vm, "No route to host" 2026-10-16 ~13:00) - ESP32 compile of the library is UNVERIFIED; screenshot-found defects (negative draw sizes on round chord layout, 4 missing icons, E-STOP label overflow) fixed and guarded by test 094; pixels re-shot remotely (3 themes x 11 lab screens) and viewed: E-STOP fits, icons render, round chord layout clean; autocomplete and context_menu are documented as covered by combobox and menu (see components-gaps-disposition.md).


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

## Screen frames and embedded screens (2026-11-20)
Plan: docs/plan/2026-11-20-screen-frames-and-embedded-screens.md (progress ledger at its top). Owner: /goal in this checkout.
- [ ] IN PROGRESS: Task 1-2 compile check through ni-build of the frame data model and decoder edits, then composition wiring (Tasks 4-5). Nothing built or tested yet.

## Targets and Raspberry Pi (2026-11-21)
Plan: docs/plan/2026-11-21-targets-manifest-and-raspberry-pi.md (steps and gates are in its section 10).
- [ ] IN PROGRESS: 4. Linux host: renderer, engine fixtures (14.6) and live engine-driven demo render with assets and tap navigation (14.12) pass on x86_64 headless (SDL substituted). Remaining: WAMR Linux port, then a runnable host app (`--drm/--touch` live loop compiled, unrun) wiring transports.

## Raspberry Pi daily machine operation (2026-11-24)

Plan: docs/plan/2026-11-24-raspberry-pi-daily-machine-operation.md.
- [ ] IN PROGRESS: qualify selection, review, verified publication and controller selection through the packaged Raspberry Pi app. Keyboard review passed on the reconstructed image. The disposable V2 firmware replay passed publication, selection and independent byte comparison. The fresh touch replay passed selection and completed review. Packaged link interruption passed the rendered and byte-readback checks. Independent command observation confirmed zero selection or playback commands during that replay. Physical coverage remains open.
- [ ] Complete the remaining operator, appliance and qualification checks in the plan, including reproducible release packaging and physical Raspberry Pi and real-machine workflows for each advertised combination.

## Edit screen with AI (2026-11-21)

See the [implementation plan and verification ledger](plan/2026-11-21-ai-screen-editing.md).

- [ ] Verify electrical input from the physical touch sensor and buttons during the editor workflow. Firmware input handling has been exercised through the supported debug interface.

## Raspberry Pi network settings (2026-11-22)

See [implementation and qualification plan](plan/2026-11-22-pi-network-settings.md).

- [ ] Qualify real Wi-Fi association, wired DHCP, and wired sharing from a physical Pi. No Pi was available for the network image qualification.

## Parametric screens (2026-11-22)

- [ ] In progress: reconcile browser cold-source performance and the remaining compatibility checks.
  - The first physical edit diagnostic failed to compile because it accessed a string path as an object (receipt `6ab45fa2267d4476a71bf271cbdab3d3`). The corrected diagnostic and physical Save and Undo evidence are in the plan archive.
  - The restored 2.41-inch panel still has an uncleared workload registration. Ilium's public release command requires server-verified stop evidence, and the checked-out server only calls its clearance method from a test. Preserve the reservation until the server has a supported clearance route.

## Smoothie Control screen review and repair (2026-11-28)

The [execution plan](plan/2026-12-02-research-led-screen-improvement.md) and [coverage ledger](research/screen-reviews/coverage.md) track 2,091 authored routes, 2,650 current browser catalogue cases and 10,455 historical baseline packs. The [job workflow ledger](research/screen-reviews/inventory/job-workflows.md) includes the four verified short-round layouts. See TODO.archive-part-5.md for the previous checkpoint.

- [ ] In progress: verify remaining authored and programmatic screens. The [screen review checkpoint](TODO.archive-part-5.md#archived-2026-12-05--screen-review-checkpoint) retains earlier results. The [utility review](research/screen-reviews/host/utility-footers.md#small-round-gesture-utilities) records verified small-round changes. Continue remaining visual, state, host, input and firmware coverage. Track physical acceptance separately.

## Smoothie Control operator workflow redesign (2026-12-02)
- [ ] In progress: finish the shipped-surface inventory and representative baseline journeys. The coverage ledger reconciles 2,091 current authored routes with the 2,056-route historical review and identifies the additional motion, argument and shared Display settings cases. All 24 top-level host surface names map to a disposition, with nested and separately shipped surfaces listed below them in the ledger. Use the disposition rules in docs/plan/2026-12-02-operator-workflow-coverage.md.
- [ ] Implement direct adaptive jogging, then precise and absolute movement.
  - Verified compact jog through exact entry, configured rotary steps, and the Absolute move touch replay. Connection exposes the firmware check on compatible hosts. Rebuilt the browser engine and both screen compilers after build-host recovery. The focused browser replay passed 74 tests, including mapped movement and renamed-axis G54 confirmation. Verified 8,404 regenerated packs across four layouts. The firmware loader passed 644 packs across four layouts, and adapter parity passed 45 scenarios. Refreshed all three compiler artifacts for homing feedback and verified the next 8,404-pack build with 488 updated inputs, 8,320 dependency digests and 27,463 links. The refreshed runtime and physical panel checks remain open.
  - The dedicated Lathe workspace now exposes configured Y for a verified hybrid profile. The 176-scene profile replay, signed +1 mm interaction in three compact geometries, browser serializer for both controller generations, 70 rebuilt screen packs and 56 native host loader replays passed. The [coverage ledger](plan/2026-12-02-operator-workflow-coverage.archive-part-5.md) tracks native machine adapter and physical acceptance separately.
- [ ] Recompose preparation, machine setup, calibration and live tuning.
  - Homing and work-coordinate qualification passed the full native suite, 2,009 browser tests, and 796 firmware loader replays. The tool selection update passed pack verification across four layouts and three interactive synthetic journeys including Tool detail, uncertain delivery, and return focus. See [the qualification evidence](plan/2026-12-02-operator-workflow-coverage.archive-part-3.md). Physical verification remains open.
  - The current machine-disabled round firmware passed the preparation return journey, including Home axes from Prepare and Move axes, Temperature through Material presets, and View mesh back to its original leveling corner. Verified 17 captures, 24 firmware tests, and current embedded source identity. The [full-app replay evidence](plan/2026-12-02-operator-workflow-coverage.archive-part-5.md) records the touch and focus paths. Physical verification remains open.
  - Work offset status passed Chromium text-fit and label-clipping comparisons in all eleven generated families at 160 and 240 px round. See [the painted-output evidence](plan/2026-12-02-operator-workflow-coverage.archive-part-6.md#round-work-offset-glyph-clipping). The native panel paint remains open.
- [ ] Recompose file selection, job review, operation and recovery.
  - Verified short-landscape playback and completion in 306 synthetic journeys and verified the newer refresh-feedback sources in 330 regenerated packs. The matching engine passed the refresh-delivery regression and integrated native and browser qualification. The round firmware emulator verified startup-warning acknowledgement, exact return from invalid catalogue details and return from diagnostics through the visible action and panel Back. Physical panels remain open.
  - Completed replay and compiler checkpoints are preserved in [the December screen-review archive](TODO.archive-part-5.md#archived-2026-12-04--screen-review-checkpoints).
- [ ] Improve navigation, diagnostics, device settings, shortcuts and editing.
- [ ] Regenerate, update the changelog and reconcile software and physical verification against docs/plan/2026-12-02-operator-workflow-redesign.md.
  - Verified structural layout for 51,520 frames across 2,576 catalogue cases and all 20 advertised presets. Exact source and engine digests match after focused replays. The current axis, Status, Work origin and tool compiler comparisons passed. Reconciled browser captures for Tools, Tool detail, Reference axes, Jog axis, Status and Work offset. Refreshed structural geometry for 220 superseded cases. Fine and Travel positioning and axis-readout browser entries now have current scene-equivalence evidence. The latest readiness and setpoint geometry reconciles the full catalogue. All four machine-disabled panel builds and their emulated SDK suites passed. Verified 352 setpoint and override review entries against their retained scenes or refreshed captures. The catalogue compiler comparison covered 2,091 source routes across five targets (10,455 route and target keys). Focused comparisons refreshed the 165 override and 55 Reference axes packs after their sources changed. The native and browser runtime qualification, 2,668 firmware loader replays and pinned round full-app emulation passed. Verified all 252 browser captures for the 126 updated process and setup entries. The 33 revised Extensions, Discovery and Zero confirmation layouts passed all 660 structural cases. See [the current verification evidence](plan/2026-12-02-operator-workflow-coverage.archive-part-8.md). This check uses deterministic text metrics and a connected synthetic profile. See [the workflow ledger](plan/2026-12-02-operator-workflow-coverage.archive-part-6.md#current-catalogue-layout-and-compiler-requalification).
  - The latest 108 preparation and settings sources passed 2,616 synthetic controller-state frames, 540 matching native and browser packs, and 432 firmware-loader replays. The current [root inventory and verification](plan/2026-12-02-operator-workflow-coverage.archive-part-9.md#preparation-and-settings-source-refresh) also records remaining conditional-root coverage.
  - Reconciled all 2,091 source digests with the route ledger. Current round Fine and Travel positioning passed 420 button journeys, Chromium entry visibility, native/browser pack parity and firmware loading. The current override adjustment, overview and preset packs matched across five targets. See the [focused verification evidence](plan/2026-12-02-operator-workflow-coverage.archive-part-9.md#current-fine-and-travel-positioning-menus).
  - Verified bundled Plugin Hello in cold production Chromium and Electron sessions. The original round panel enumerates over USB but did not answer the framed read-only handshake under exclusive custody. Its running image, machine authorization and physical screen behavior remain open.

## All-screen design pass by filename


- [ ] `menu_link`: run the native C++ parity comparison and a firmware build.


## Screen simplification (plan `docs/plan/2026-12-09-screen-simplification.md`)

- [ ] Engine round (Tasks 15, 16, 18-22) with one Wasm rebuild; then gates, Task 24 firmware check, Task 26 report.

## Component-set gaps (2026-12-11)

Goal from the user; no commits, no sub-agents. Builds on the uncommitted `size_classes` work (spacing tokens, per-size overrides).

- [x] 1. Fade disabled controls once (engine bakes `disabled_opacity`; firmware must not multiply again), with a regression test.
- [x] 2. Theme default padding per kind and size class (button, text/number input, toggle, list); explicit padding including 0 wins; measured and painted by both hosts; library paddings become theme values.
- [x] 3. One engine-owned button content layout (icon, label, alignment, line breaking, key-hint width) used by both painters.
- [x] 4. Wire `sizing.minimum_target`, `spacing` (padding, margin, gap), `states.error_label`, `sound.enabled`/`sound.volume`.
- [x] 5. Physical-size scaling from per-display pixel density; unknown density unchanged.
- [ ] 6. PARTIAL: minimum touch target (7 mm) applies per whole screen when it fits (scrolls when it does not); round, 5-inch, 2.41-inch and portrait-bar screens mostly keep sub-7 mm controls, Stop included (exceptions listed in docs/component-set-gaps-report.html). Next: per-region growth or redesigned footers.
- [x] 7. Right-to-left mirroring and SD translation catalogues; glyph coverage report.
- [x] 8. Gates (hardware unverified, see report): tests, qualification, parity, S3 build, size report, before/after screen renders, `docs/theme-styles.html`, HTML report.

## Screen simplification (docs/plan/2026-12-09-screen-simplification.md), status 2026-12-11

- [x] Tasks 12, 16, 17; engine part of Task 15; Task 21 first part (`machine.axis_slots.<L>.axis`)
- [ ] Task 21 rest: `known()` helper, dynamic-axis expressions, request status
- [ ] Tasks 19, 20, 22 (style classes, library components, decode-time pruning): not started
- [ ] Task 18: fail on documents over 160 KB (blocked: large documents remain)
- [ ] Task 24: emulator image exceeds its 5 MiB partition; S3 image fits only the 6 MiB OTA slot
- [ ] Tasks 25, 26: documentation part done; savings report not written
- [s] (SKIP: approved by the user 2026-12-11) Tasks 6, 7, 8, 9, 11, 13, 14, 23, generator part of 15
- [ ] Rerun core tests 214/216 once the Wasm module knows theme `insets`

## Theme styles: Material 3 roobot, deeper botify, verre, vector-defense (2026-12-11)

- [x] Engine, contracts, browser painter and themes for the new theme features
- [ ] Verify: theme tests, ESP32-S3 firmware build, rendered gallery in docs/theme-styles.html, qualification against baseline. Open: native component parity fails 682 of 684 in the tree because the stored fixtures and component_cases.cpp predate the uncommitted insets/label_box/icon_box layout work (684 of 684 pass in a scratch copy with both updated).
- [x] Centring regression (2026-12-12): icon-over-caption buttons centred as one group, caption box hugs text, tall centred buttons always stack; regression tests in 231-control-insets-unit.test.ts; 2,289 screen renders / 9,358 buttons compared before/after, 10 flagged (one wrapped "Connection" caption); review at docs/component-set-gaps-review.html. Unverified: dark themes, firmware painter output, physical boards; S3 firmware not rebuilt after this engine change.

## Files and filament
- [x] Controller file rows and inline start confirmation, shared engine and screen compiler built (receipt 168b08ce454149f7ba528c964e6aaa6a).
- [x] Filament controls, service guards and opt-in profiles in source.
- [x] Integrated generated screens across 11 families.
- [ ] Runtime verification of these later changes remains outside the exhausted one-hour test window.

## Idle-aware machine navigation
- [x] Inventory bar layouts and implement shared Back, Home and conditional Stop.
- [x] Verify state changes and rebuild browser engine. Native checks covered 513 screens and 3906 layouts. Runtime checks passed for 71 machine combinations and 105 demo cases.

## Prominent values
- [~] Inventory and design rules
- [ ] Engine and screens
- [ ] Verify layouts and actions

### Shift notes, 19 December
- [x] Test five hours of panel navigation.
- [x] Append and verify the offline chapter.

## Six-hour ESP32 review 2026-12-19
- [x] Bound pack prediction memory and check navigation.
- [x] Apply six hourly studies. Storage, settings and worker host checks passed.
- [~] Verify S3 firmware, latest transport cases and browser rebuild.

- [x] Flashed bar, verified 167 YAML updates and card Home.
- [~] Resolve lit black screen on 3.49-inch panel.
