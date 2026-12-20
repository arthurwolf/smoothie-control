# Smoothie Control interaction latency and memory

History: see [the performance archive](2026-12-15-interaction-performance.archive.md).

Execution started 2026-12-15. Section 5 records implementation and measurements. The earlier display easy wins and performance-memory-display-cores plans are historical context. Preserve existing optimizations including compiled screens, retained scenes, partial repaint, compact raster storage and external allocation defaults. Verify against the live checkout before crediting any item.

Work solo by default. Minimize total tokens for the completed goal. Use the advisor only for a specific contribution you cannot make yourself. Dynamic workflows or sub-agents are permitted only without significant extra token use. Group related checks, reuse evidence and summarize logs.

## 1. Physical gate before all other work

Use one verified ESP32-S3 throughout. Never use, reserve, probe or flash the 5-inch display. Exclude C6. Identify by stable serial and board profile, never a port number alone. Prefer round 1.85-inch (round-screen-usb, 80:B5:4E:D7:B8:E8), then long bar 3.49-inch (long-bar-esp32-s3, 28:84:85:8D:5B:08), then 2.41-inch (2-41-inch, 28:84:85:B1:5A:44). Recheck enumeration, ownership and protocol at execution. USB enumeration alone is insufficient.

Follow project custody, reserve one at a time, verify, run through Ilium and release. A queued reservation is not an unreachable device. Sole user exception for this goal only: if the 2.41-inch is the only accessible panel and its reservation actually fails because the system is broken, use that panel directly after confirming its identity and no live owner, open port or competing workload. Do not clear records or disturb others. Record the exception.

Read docs/esp32-debug-interface.md and board-specific recovery instructions. Confirm a framed hello and health/info or verified rescue response, with a working route to application benchmarks. Do not send application commands to a rescue endpoint. Try eligible alternatives if necessary. If none of the three can be reached for work, stop immediately and report in uppercase "NONE OF THE THREE PERMITTED SMOOTHIE CONTROL PANELS IS REACHABLE" with each reason in uppercase. No browser-only continuation.

Use machine-disabled or isolated simulation throughout. No machine actuation. Preserve user storage, settings, bootloader, partitions, rescue and recovery access. Use verified application-only updates for the confirmed board. For the original round panel follow project rescue_client.py update and supervised boot requirements. Record installed state and establish a verified return route before flashing. Leave a healthy agreed operating mode, input injection and tracing off, connections closed and custody released.

## 2. Establish the baseline before optimization

- Inventory current changes and existing harnesses. Preserve unrelated work. Fingerprint actual sources including dirty files, generated engine, installed image, configuration, content, theme and fixtures. Use a matched pre-change build on the selected panel and production browser build. Never compare unrelated installed firmware to the final checkout. Add minimal identical instrumentation to both sides if needed.
- Use deterministic replay on the real panel and actual browser. Include idle, tap feedback, Home to Settings and back, cold and warm image-heavy navigation, scrolling, focus movement, text editing, changing telemetry, animated indicators, notification fade/removal, drawing-heavy screens and rapid repeated input. Exercise preview and slow image completion separately. Record actual screen paths, viewport, font state, storage, cache reset procedure, timing endpoints and commands.
- Warm up separately. Target at least 30 repetitions per timed interaction per platform in three or more batches, explicitly resetting cold cases. Use equal sustained windows for animation and idle. Establish run-to-run noise and memory tolerances before edits. Keep board, clocks, build flags, browser version, zoom, hardware acceleration and workload constant.
- Record sample counts, median, 95th percentile and worst latency. Time from input admission to first feedback and final asset-complete display transfer or browser presentation. Correlate source, destination and revision. Separate dispatch, layout, assets, planning, paint, transfer and browser bridge costs. Report dropped inputs, missed frames, frame intervals, idle work, bytes copied/transferred and allocations where observable. Distinguish injected input from physical touch and transfer or browser timing proxies from optical evidence. No screenshot downloads during timed runs. Quantify tracing overhead with a control.
- Record internal, DMA-capable and external RAM separately, including minimum free, largest free block, peaks, stack margins, cache occupancy, allocation failures and repeated-cycle drift. Do not sum overlapping pools. Measure browser heap and retained objects. Save reproducible baseline results before changing behavior.

## 3. Audit ledger and implementation

Keep the original numbers. For every row record current evidence, implementation or measured reason for rejection, test and result. Treat these as hypotheses. Implement and verify every applicable low-downside improvement. Combine overlapping changes and cite shared evidence. Preserve transactional rollback, binding semantics, resource limits, validation, input order, frame coherence and accessibility. Prioritize measured bottlenecks. Fix the related defects before relying on narrower invalidation.

### Shared C++ core

Start at native/core/src/runtime.cpp:90,906,971, scene_cache.cpp:184,199, input.cpp:77,87,119, invalidation.cpp:70,87, text_memo.hpp:27 and motion_toast.hpp:81.

1. Avoid whole-model transaction copies by sharing unchanged state with rollback isolation.
2. Share immutable rendered frames with effects.
3. Reuse unchanged node payloads on interaction updates.
4. Reuse retained focus order during routing.
5. Reuse parent relationships for scrolling.
6. Reuse node lookup indices without retaining stale pointers.
7. Compute animation requirements on definition or relevant decoration changes.
8. Cache change-trigger presence across root and variants.
9. Defer hidden-screen clock invalidation until needed, including on return.
10. Update scroll indicators independently of static content.
11. Reuse unchanged key and encoder hints.
12. Short-circuit equal immutable theme identities.
13. Compare aligned node sequences directly with reorder fallback.
14. Deduplicate identical damage before falling back to full refresh.
15. Index the existing bounded text memo with exact collision checks.
16. Damage only previous and current notification ink, including removal.

### ESP32-S3

Start at firmware/components/sc_platform/display/present.cpp:12, render.cpp:49,384,567,842,1031, draw_extensions.cpp:64, assets.cpp:24, raster.cpp:14 and firmware/main/composition.cpp:1215,2917,2997.

17. Reuse valid unchanged widget paint plans including font, asset and theme dependencies.
18. Skip visual preparation for genuinely unchanged frames while updating ownership and input state.
19. Batch asset completions within a display turn, preserving progressive appearance.
20. Invalidate affected image owners and canvas areas on same-revision arrivals.
21. Avoid global measurement invalidation for fixed-size assets with unchanged metrics.
22. Prepare background gradient parameters once per theme and viewport.
23. Restrict grid work to intersecting strips.
24. Precompute or reflect exact circular mask boundaries within a small budget.
25. Begin list painting at the first intersecting row.
26. Resolve drawing colors once per applicable plan.
27. Fill ellipse interiors by spans with equivalent antialiased edge samples.
28. Reuse centered-label metrics.
29. Reuse dialog geometry across strips.
30. Retain preview plans across strips separately from live plans.
31. Release encoded bytes only after independent raster ownership and decoder/cache detachment.
32. Omit alpha storage for verified fully opaque rasters, preserving stride and format behavior.
33. Share pending asset frames with the renderer.
34. Retain only required old ink and reuse paint plan capacity.
35. Reuse bounded scratch vectors without retaining pathological peaks.
36. Avoid repeated asset key construction and duplicate lookups.
37. Eliminate redundant hashing only with proven immutable byte provenance and equivalent integrity checks.

Measure actual allocator placement. Assess moving suitable cold, non-DMA data to external RAM, preserving interrupt and transfer requirements. Reinvest only demonstrated headroom in measured, bounded wins. Keep recovery, fragmentation and stack margins intact. Do not add a full framebuffer or enlarge caches speculatively.

### Browser

Start at packages/browser-platform/src/render/scene_renderer.ts:26,84,139,183, accessibility_bridge.ts:20, text_measurement.ts:31, composition/create_browser_application.ts:66,181,198 and packages/core/src/engine/wire_codec.ts:40.

38. Patch changed elements only, accounting for semantic changes, removals, ordering and revision gaps.
39. Preserve unchanged text and icon children.
40. Reuse rotated caption elements.
41. Read zoom once per coherent paint before writes, including resize checks.
42. Retain unchanged canvas output.
43. Retain valid image leases across frames and release on replacement or disposal.
44. Batch canvas image completions without starving progressive rendering.
45. Reuse unchanged hint images instead of repeatedly encoding PNGs.
46. Update only changed accessibility attributes.
47. Use reconciler lookup directly for focus.
48. Reuse one coherent snapshot per dispatch across consumers.
49. Share immutable preference snapshots until edited.
50. Use plain JSON parsing for proven binary-free replies, preserving byte decoding elsewhere.
51. Cache font baselines with correct invalidation.
52. Update static surface styles only when their inputs change.

### Eight suspected defects

Reproduce each with a focused regression case. Fix confirmed defects and additional bugs encountered in scope. Document disproof with evidence.

- B1. Idle tick can skip notification expiry. Check deadlines after the last request completes.
- B2. Last notification removal can leave pixels. Compare against a clean redraw.
- B3. Damage comparison omits wrapping, overflow, alignment, line limit, rotation and icon stacking.
- B4. Equal resolved asset counts can conceal different identities.
- B5. Temporary read or capacity errors can permanently suppress images. Bound retries and retain permanent rejection.
- B6. Text memo equality omits tracking, uppercase and monospace. Test same-ID replacements and existing invalidation.
- B7. Repeated revisions can starve pending canvas images.
- B8. Delayed icon completion can apply obsolete button geometry.

## 4. Verification and completion

Use project instructions, docs/TODO.md, changelog fragments and ni-build for compilation. Keep one C++ engine. Regenerate packages/core/generated/engine.* after native changes. Run native qualification, native/WebAssembly parity, affected host and firmware tests, target build, browser tests, type checks and production build. Exercise the real browser and selected panel. Compare partial against full painting, test delayed assets, clipping, focus, editing, accessibility, theme changes, navigation, timeouts, rollback and recovery. Inspect output outside timed runs. Check console and network failures.

Repeat matched measurements after each material group and on the final integrated build. If other edits invalidate comparisons, recreate matched controls. Repair regressions or withdraw only your own detrimental changes. Do not lower quality, frame rates, correctness or validation to improve numbers.

Done requires all 52 dispositions and eight defect verdicts with evidence, all applicable improvements implemented, confirmed bugs fixed, passing checks, verified usable hardware and browser, repeatable latency improvement beyond baseline noise on both platforms for representative laggy interactions, no material tail, memory or functional regressions, and no leaks or lost inputs. Investigate remaining bottlenecks if results fall short. Missing physical evidence is incomplete.

Append final results here with before/after values, absolute and percentage changes, variability, source/build identities, exact reproduction commands, limitations, memory saved and reused, and final hardware state. Keep raw intermediates in approved scratch. Report any unmet criteria explicitly.

## 5–7. Historical execution record

The full original execution record, optimization dispositions, defect evidence and round-panel comparison are preserved in [the performance archive](2026-12-15-interaction-performance.archive.md). The acceptance requirements above remain active.

### Current browser telemetry recheck

A current-source production build was compared against the original in four interleaved Chrome sessions: 40/40 synthetic live-data updates reached both expected coordinates, with no browser errors. Median DOM update 8.45 → 5.05 ms and second animation callback 27.35 → 24.65 ms. The latter is a presentation proxy, not optical timing; the earlier slower-callback result on an older optimized snapshot remains unexplained. Full per-session data and retained-heap limits are in [Scroll](scroll.md#current-source-telemetry-follow-up). This does not close the outstanding physical or full-suite acceptance gaps.

### Browser navigation retention recheck

A current-build Chrome run completed 500 navigation cycles and 2,000 actions without browser errors; post-collection DOM node count stayed constant, and retained heap grew substantially more slowly after the first 200 cycles. The 100-cycle original/current comparison and the 500-cycle current-only observations are in [Scroll](scroll.md#browser-retained-memory-navigation-check). This is not proof of no leak across other workloads or longer durations.

The original build subsequently completed the same 500-cycle retention check: both builds retained a constant DOM node count, and post-collection heap rose by 931,452 bytes original versus 878,684 bytes current from cycles 10 to 500. Current retained 315,828 more bytes at the endpoint. One non-interleaved session per build does not prove long-term leak freedom; see [Scroll](scroll.md#browser-retained-memory-navigation-check).

### Current browser scrolling recheck

Four interleaved Chrome sessions on the original and current production builds produced 240 correct wheel movements with no browser errors. Median second-callback delay fell 33.30 → 17.05 ms down and 33.10 → 17.65 ms up; per-session and tail data are in [Scroll](scroll.md#current-source-scrolling-comparison). This is browser presentation-proxy evidence, not physical display verification.

### Current browser editing recheck

Four interleaved Chrome sessions delivered 240 correct insertions/deletions without browser errors. Median draft text update improved, but Backspace's second-callback median rose 25.55 → 28.05 ms (9.8%) and p95 rose 37.1 → 38.6 ms. Session spread makes attribution uncertain; this potential presentation regression requires further investigation. Details are in [Scroll](scroll.md#current-source-text-editing-comparison).

An eight-session follow-up to the editing replay again found faster current-build draft updates but a 1.40 ms slower median second callback for Backspace (24.50 → 25.90 ms), with p95 improving 39.0 → 36.3 ms. Differences remain unassigned to frame phase or specific changes; see [Scroll](scroll.md#current-source-text-editing-comparison).

### Current browser input delivery recheck

In four Chrome sessions, the current build received 360 paced keydowns and produced 360 expected focus transitions. The original received 360 keydowns but produced 346 corresponding transitions, with a failure in the first batch of each session. For one-to-one batches only, median keydown-to-focus fell 21.95 → 6.80 ms; details and the failed batches are in [Scroll](scroll.md#current-source-paced-keyboard-comparison). This is not a physical touch test.

### Current browser idle recheck

Across six matched two-second Settings windows in Chrome, original → current DOM mutations fell 59,415 → 458 and layout passes 233 → 0. Median animation callback interval remained 16.7 ms (p95 18.8 → 18.0 ms); callbacks are not a content-frame or optical measure. Home worst callback interval rose 159.4 → 183.0 ms in this limited run. See [Scroll](scroll.md#current-source-idle-and-callback-cadence).

### Source identity recheck

Earlier source and screenshot checks are in the performance archive.

## Current acceptance audit

The goal is not complete. This audit supersedes any earlier implication that a single passing build or screenshot closes a broader category.

| Requirement | Evidence now | Disposition |
| --- | --- | --- |
| 52 original optimization opportunities | Numbered dispositions in section 5 | Dispositions recorded; applicability and trade-offs remain subject to final review |
| At least 20 additional opportunities | Numbered 53–76 in section 6 | 24 changes listed; group benchmarks do not isolate every change |
| Eight suspected bugs | Section 5 defect evidence and regression suites | Confirmed and covered; physical notification-removal behavior remains unverified |
| Native engine, WebAssembly parity, target and browser tests | Clean qualification 1b3b64bfb333493e93b50a516b04394f; source-matched Wasm rebuild da66bc5ed22b4b1ab2141a0bd39d93c5; long-bar target 9c1bbcdc32f041219161fc61689412f0; production browser checks 3c0494b8e13a4734acc21a598f61641f | These suites passed; the target includes the notification rendering regression. Hardware verification remains open |
| Physical before/after responsiveness | Round trace comparison in section 7; long-bar editing and scrolling in the linked bar plan | Software and transfer proxies show improvements; actual light output and full matched workload coverage remain unverified |
| Browser responsiveness and input | Current-source navigation, scroll, editing, telemetry, idle and paced-input rechecks in linked Scroll plan | Several matched metrics improved; editing callback medians show a small unresolved difference and are presentation proxies |
| ESP32 memory | Section 7 internal, DMA-capable and external measurements; no overlapping pools summed | Improved internal headroom observed for the round comparison; long-duration drift, allocation totals and all final-workload peaks remain incomplete |
| Browser memory and visual quality | 500-cycle navigation and screenshots in linked Scroll plan | Limited retained-memory and viewport checks passed their assertions; long-term leak freedom, complete visual parity and actual presentation remain unproved |
| Display usability | The latest attempted long-bar update was accepted but did not confirm Home; the replacement image is built and not installed | The board has reconnected and reports Home; the user previously reported black pixels. Optical output and partial-refresh compatibility remain unverified |
| Full workload and regression acceptance | Prior targeted tests, replay and documented remaining cases | Cold/warm image-heavy flows, physical live telemetry, notification removal, allocation pressure, no lost physical input, and other section 2 metrics lack complete matched evidence |
| Final before/after comparison and final device acceptance | Results accumulated across sections 7 and linked plans | Final consolidated report and confirmed visible usable hardware remain outstanding |

Next: recheck the corrected image against the current source, obtain exclusive custody, then install and verify it and the visible output. Continue independent checks without disrupting the user's test setup. Do not mark the objective complete while required evidence is missing.

Completed startup investigation details were moved to the linked archive.

Completed browser and early device checks are in the linked archive.

### Reopening the browser demo after a page reload

On 2026-12-17, a headless Chrome pilot confirmed that reloading does not automatically reopen the printer demo, so the comparison explicitly clicks Printer demo after each reload. Two isolated browser sessions per build ran in previous/current/current/previous order using the same previously validated package files. Each session opened the demo once, then reloaded the page and reopened it three times in the same browser profile. Timing ran from the click to the Home label becoming visible in the document; it is not a displayed-pixel measurement. All 16 opens completed without page, console or network errors, with 329 image decodes on every open. The six reopen times in milliseconds were previous 3,073.66, 2,706.58, 3,408.68, 3,674.70, 3,064.55 and 3,414.55; current 2,525.34, 1,778.59, 2,518.55, 1,556.47, 1,941.02 and 1,687.68. Median 3,241.17 → 1,859.81 ms (42.6% lower). The samples share sessions and order, and timings vary with host load, so they are not six independent browser trials. This verifies a repeated-open path, not an in-memory asset-cache hit: the page reload destroys that cache and all 329 images decode again. A broader cold/warm suite and physical presentation remain open.

A later read-only long-bar check at 9,793 s uptime reported Home, no screen error, valid firmware, input injection disabled and machine control disabled. Internal free/minimum was 60,799/60,091 bytes with a 31,744-byte largest block; external free/largest was 4,761,196/4,325,376 bytes. At the earlier 9,333 s observation, internal free/minimum was 60,911/60,091 and external free was 4,764,536 bytes. These are endpoint observations under an uncontrolled workload, not an allocation profile or proof of leak freedom. The console reservation was released. Notification removal still lacks a device test: the investigated toast is created by a machine-intent request, so do not equate passive Home observations with exercising its lifecycle, and preserve the no-machine-actuation constraint.

A new public-runtime regression drives the real WebAssembly engine with a synthetic rejected setpoint request and no machine transport. It verifies that the notice appears, schedules a deadline, disappears at expiry, includes its former bounds in the final dirty region and returns to idle. The focused remote test passed (one test, seven assertions; ni-build receipt 76401f745b23431e8c2f5e2947348da1; cleanup verified). This extends the earlier standalone toast tests to the runtime scheduler and emitted frames. It does not exercise a physical display, actual panel pixels or a real machine.

A firmware-renderer regression has been added for notification removal over a colored background. It checks that a bounded partial repaint restores the clean pixels and matches a forced full repaint. The SDK emulator run is pending; do not treat this test as passed until its result and dispatcher cleanup are verified. It cannot verify the physical display.

The shared-engine notification regression was extended to assert intermediate fade opacity and non-interactive presentation. The nine-assertion test passed in remote receipt df8bdf6b4e8d47008aa5c640dc3e8770; dispatcher cleanup was subsequently verified. The test itself does not exercise LCD pixels or a physical machine.

A further actual-Chrome visual check compared the same-package builds immediately before and after the browser preload notification filter. After opening Settings → Wi-Fi → Network name, fixed 540 × 540 captures of the editor before typing and after inserting `x` were byte-for-byte identical between builds at the RGB pixel level (zero differing pixels in both captures). Each run verified the draft state and reported no page, console or network errors; edits were cancelled. These two captures cover one editor and viewport, not the original-versus-final visual comparison or physical display output.

The same Wi-Fi editor capture was also compared against the original pre-optimization browser build. Before typing, all 291,600 RGB pixels matched. After inserting `x`, 43 pixels differed, each by at most two channel values; differences were distributed near the round boundary. Both runs checked the inserted text and cancelled the edit, and no browser errors were reported. These captures support visual similarity for that editor and viewport but do not establish parity for all screens or actual monitor presentation.

Firmware SDK test-runner audit: the new renderer case must be named in the runner's exhaustive test list; added it so the aggregate requires all 25 cases. The focused transcript gate regression passed through ni-build (receipt 3f99a6e75e714d5ebc8283abdac71bc0; cleanup verified). SDK-only emulator jobs now select the existing pinned emulator dependency cache, separating their dependency lock from physical-board builds. The earlier running job uses an immutable snapshot from before these corrections and is waiting for the physical-build dependency lock; it cannot establish a passing current suite. It has not been stopped or duplicated. A corrected complete emulator run and its cleanup remain required after that attempt finishes.

The pending SDK test's dependency lock is held by a separate live build; leave that build untouched. A focused remote test now verifies that SDK-only tests select the separate emulator cache while ordinary physical builds retain their original cache (receipt d20dbcfd2bc342a8ad2ea3cf24c43a26, exit 0, cleanup verified). The waiting attempt predates that correction, so it remains on the original lock and its renderer test result is still outstanding.

A further descriptive analysis of the eight-session browser Backspace replay retained events 0–16.7 ms after the preceding animation callback and added that phase to the second-callback delay as a crude cadence adjustment. Per-session adjusted medians were 33.30, 33.40, 33.40 and 35.85 ms before (16–23 events per session), versus 30.90, 33.85, 35.80 and 36.80 ms current (21–26 events). The overlapping session ranges and uneven retained samples do not establish or exclude a regression, and adding phase assumes a stable refresh cadence; it is not presentation timing. The original unexplained small callback difference remains open.

A clean current-checkout shared-engine qualification is running independently of the queued firmware SDK attempt. It checks the generated WebAssembly source fingerprint, native conformance, allocation behavior and cross-language runtime tests. Its result and dispatcher cleanup must be verified before treating this as a successful current-source receipt.

A larger matched startup comparison is in progress using the same previous/current browser production builds and byte-matched package content as the six-session comparison. It alternates order and targets 30 fresh sessions per build; the new results, browser errors and session completion must be checked before interpreting the earlier estimate or claiming the requested sampling coverage.

The expanded matched cold-start comparison completed 60 fresh Chrome 159 sessions, alternating build order: 30 baseline and 30 current. All sessions reached the target, reported no browser errors and decoded 329/329 images without decode failure. Rechecking the two extracted production builds found all 1,220 screen, image, Wasm and registry files byte-identical. From the in-page demo click to the Home DOM update, median was 1,721.70 → 788.75 ms (932.95 ms, 54.2% lower); p95 2,032.80 → 1,175.20 ms (42.2% lower); worst 2,058.90 → 1,305.60 ms (36.6% lower). Three consecutive groups of ten sessions per build had medians 1,693.45/1,785.80/1,619.65 → 759.65/793.35/778.35 ms. This expands the six-session sample for the preload-notification change and tests cold isolated profiles, not warm in-memory cache, optical presentation or the complete original-to-final workload. Runs were locally background-scheduled; both versions used the same conditions.

A larger repeated-open comparison is running with ten isolated browser sessions per build, three page reloads and demo reopens per session, alternating build order. The three observations in each session share a browser profile and are not independent; a page reload clears the in-memory asset cache. Verify all session errors, decode counts and timing results before using them.

The expanded repeat-open comparison completed ten fresh browser sessions per build in alternating order, with three reload-and-open observations per session. All 20 sessions reported no browser errors and every cold open and reload decoded all 329 images. Across the 30 reload observations per build, click-to-Home locator median was 2,119.27 → 1,177.37 ms (941.90 ms, 44.4% lower), p95 2,268.35 → 1,634.23 ms (28.0% lower), and worst 2,295.67 → 1,642.24 ms (28.5% lower). Session medians ranged 1,528.43–2,183.51 ms before and 1,017.72–1,335.12 ms current. The three observations in each session share a browser profile, include automation actionability, and cannot be treated as 30 independent sessions. Reload destroys the in-memory cache; this is not warm in-memory image-cache evidence or optical timing. Both builds used the 1,220 byte-matched package files verified above and were background-scheduled equally.

A loaded Home ↔ Settings navigation comparison is running on the same matched browser builds. Each of four alternating sessions warms the demo, then executes three batches of ten navigation cycles while recording image decode counts. The result will cover these two screens and their retained assets only; it is not evidence for every image-heavy screen or for slow image completion.

Loaded navigation comparison completed four alternating Chrome sessions, two per build, with three ten-cycle batches per session after warmup. All 240 measured Home ↔ Settings transitions reached their expected DOM state and all sessions reported no browser errors. Both builds had 329 completed decodes at initial Home and still 329 after all navigation, with no decode failures; this establishes no additional decode for this particular loaded route, not every asset or a cold image arrival. Baseline → current Settings median DOM/second-callback was 27.65/43.15 → 27.15/43.60 ms; p95 second callback 60.60 → 67.20 ms, worst 312.40 → 303.70 ms. Back was 24.85/38.70 → 23.50/38.50 ms; p95 50.70 → 51.60 ms, worst 61.30 → 65.10 ms. Sixty actions per direction per build share two sessions; variation and the callback proxy prevent assigning the Settings p95 difference to the change or concluding optical timing. Monitor for tail regressions in broader independent sessions.

A reverse-order repeat added two sessions per build to the loaded-navigation comparison. Across all eight sessions, 480 Home ↔ Settings transitions reached the expected DOM state, with no browser errors and no decodes beyond the 329 completed at Home. Pooled baseline → current Settings median/95th percentile/worst second-callback times were 43.05/60.60/369.40 → 43.00/62.50/372.90 ms; Back was 37.85/50.30/61.30 → 37.20/49.80/65.10 ms. Settings per-session medians were 42.30/43.60/43.70/42.55 before and 43.30/44.05/41.00/42.90 current. The original 6.6 ms pooled p95 difference narrowed to 1.9 ms with this repeat; session dependence and individual outliers still preclude ruling out every tail regression. These matched builds isolate the browser preload notification change and do not compare the entire original optimization baseline.

The same eight loaded-navigation sessions requested garbage collection at each batch boundary and recorded Chrome's JS heap and DOM node metrics. Median heap at cycle 10 → 30 was 11,977,844 → 12,084,808 bytes before and 11,911,830 → 12,054,142 bytes current; median within-session growth was 107,106 → 142,890 bytes. DOM node count was 2,149 at both checkpoints in all sessions. The current build ended with a lower median reported heap but grew 35,784 bytes more over this short interval. These metrics include the benchmark instrumentation and do not account for native image memory, allocation churn or longer-term leaks; the earlier 500-cycle comparison remains the longer observation.

A matched-package 500-cycle browser retention follow-up is running: two baseline sessions surrounding a current session. Together with the previously completed current session, these will compare two sessions per build; the earlier current session used a separate run and potentially different host scheduling. Validate completion, browser errors and post-collection checkpoints before interpreting any trend.

Clean current-checkout shared-engine qualification completed successfully in ni-build receipt 1b3b64bfb333493e93b50a516b04394f, exit 0 with dispatcher cleanup verified. The generated WebAssembly source fingerprint matched before testing; all 3,043 recorded source inputs still match the checkout. The run passed 684 native component parity fixtures, 55 scene-cache cases, allocation-failure and motion-toast checks, 2,328 shared-runtime tests and cross-language trace. One hundred static idle ticks allocated zero times in the native probe. This supersedes the earlier exit-127 qualification for those specific suites; it does not cover the separate firmware renderer regression, browser physical presentation or panel acceptance.

Matched-package 500-cycle browser retention follow-up completed two sessions per build, including the earlier current-build session. All 8,000 navigation actions completed without reported browser errors; the post-collection DOM node count remained 2,149 throughout all sessions. Heap at cycle 10 → 500 was 11,966,196 → 12,863,824 and 11,969,664 → 12,864,432 bytes before, versus 11,923,284 → 12,861,408 and 11,902,592 → 12,860,272 bytes current. Respective cycle 300 → 500 increases were 55,936/60,704 and 45,984/60,640 bytes. The earlier current session was run separately with potentially different scheduling; all four use identical package files. These results cover one navigation route and Chrome-reported JavaScript heap, not native bitmap memory, allocation churn or proof of leak freedom.

Chrome allocation sampling was applied only after demo startup and warmup during the matched loaded-navigation replay. Four sessions per build ran in alternating order; each completed 120 actions with no reported errors and no further image decodes. The CDP sampler used a 32,768-byte average interval and retained samples for objects collected by major and minor GC. Sample-attributed bytes per session were 286,599,060 / 331,570,528 / 334,413,496 / 317,651,584 before and 332,286,436 / 330,882,008 / 327,719,104 / 338,329,944 current; medians 324,611,056 → 331,584,222 (+2.1%). Session ranges overlap and the first baseline was unusually low, so this does not establish a material allocation regression or a saving. These sampled JavaScript allocation estimates include the benchmark observer and other page activity, do not report exact totals or peak live memory, and exclude Wasm linear memory and native bitmaps. Settings callback medians in the first two profiled sessions were 42.6/42.35 ms before and 42.3/43.0 ms current, broadly comparable to the prior unprofiled session medians; this is not a controlled profiler-overhead measurement. Protocol semantics: https://chromedevtools.github.io/devtools-protocol/tot/HeapProfiler/#method-startSampling.

Allocation-site follow-up found that the portable byte-to-base64 encoder in the Wasm JSON boundary accounted for the largest sampled JavaScript allocation sites during loaded navigation (one final-build session: approximately 205 MB attributed to that encoder across its largest two call-tree sites, out of 330 MB sampled). Added an optional native `Uint8Array.toBase64()` path with the existing encoder retained for runtimes without it; both paths must produce padded standard base64 for the exact byte view. Focused byte-view/fallback tests, browser tests, type checking and production build are pending before this can be credited. The earlier clean qualification predates this TypeScript change. The first build attempt failed before compilation because the live checkout contained dependency symlinks; a dependency-free isolated snapshot is being tested. No benefit or compatibility claim is made until the matched production browser benchmark and test results complete.

Chrome 159 confirmed that the native base64 method is present and produced identical bytes to the portable algorithm for a nonzero-offset 32,768-byte view. In ten microbenchmark batches of twenty encodes, the portable path took 6.1–37.2 ms per batch and native 0–0.5 ms; this is a single-view microbenchmark with warmup and timer-resolution effects, not an end-to-end speedup. Production build and matched navigation tests remain pending.

The first isolated base64 validation attempt passed both focused codec tests and 480 browser tests but failed one additional browser test because the snapshot omitted the firmware network header that test reads (receipt d3d227ada0534e179d986dbe5d5add10, exit 1, dispatcher cleanup verified). The corrected snapshot explicitly includes that header; the complete checks and production build are being rerun. No partial run is treated as an overall pass.

The corrected base64 candidate build passed 483 browser and focused codec tests, type checking and production build in ni-build receipt 3c0494b8e13a4734acc21a598f61641f; cleanup was verified and all 4,437 recorded input files match the live checkout. The previous and candidate production packages have 1,220 matching screen, image, Wasm and registry files. A matched Chrome navigation and allocation comparison is running; keep the candidate provisional until its timings and sampled allocations are checked for regressions.

Native base64 candidate benchmark: the previous and candidate production builds used the 1,220 byte-matched package files above. Eight alternating unprofiled Chrome sessions (four per build), three ten-cycle batches each, completed 960 navigation/focus actions without browser errors or additional image decodes. Baseline → candidate second-callback median/p95/worst ms: Settings 42.10/67.40/305.80 → 42.00/62.10/448.50; Back 37.85/59.50/70.20 → 38.50/57.40/90.40; Down 25.80/31.30/33.50 → 25.70/30.90/31.60; Up 27.50/31.60/41.10 → 27.40/31.30/35.20. The initial Back p95 62.4 → 75.4 ms did not persist in the reverse-order repeat; the candidate retained larger individual Settings and Back outliers. These callbacks are scheduling proxies, not optical presentation, and 120 actions per direction share four sessions.

Two separately profiled sessions per build over the same replay attributed 310,588,116/332,154,232 sampled JS bytes before versus 124,923,480/123,973,080 after (median 321,371,174 → 124,448,280, 61.3% lower). Sampling includes benchmark and page activity, excludes Wasm and native bitmap memory, and estimates allocation pressure rather than peak or retained RAM. This supports retaining the candidate while full shared-runtime tests are pending; no material navigation median or p95 regression was observed in this run, but outliers and broader workloads remain open.

Chrome compared the matched builds' 540 × 540 Wi-Fi name editor before and after inserting a character. Both screenshot pairs matched at every RGB pixel, with no reported browser errors; the edit was cancelled. This covers one editor/viewport and does not establish parity for every screen or physical presentation.

The full shared-runtime rerun after the byte-encoder change had 2,325 passes and four parity failures in receipt 481f1f525d904e729d1e78fe5226a0f7. All four failed to launch the reused native test binary with EACCES; the packaged file's SHA256 matches the previously qualified executable, but its executable permission was not preserved. Dispatcher cleanup was verified. Correct the isolated test command's permission and rerun before claiming the full suite passes.

With execute permission restored inside the private build snapshot, the four previously failing native/Wasm parity tests all passed (receipt 8d9260f6a9c44f26a8232e8e048b69b0, dispatcher cleanup verified). The corrected full shared-runtime suite is running; do not treat the combined partial results as a complete suite pass until that run finishes.

A Chrome 159 compatibility replay removed `Uint8Array.prototype.toBase64` before loading the candidate app, exercising the portable fallback in a real browser. It completed 120 measured navigation/focus actions with no reported browser errors; all 329 images were decoded at Home and no additional images decoded during the replay. This checks one loaded route in the fallback environment, not every older browser.

The corrected full shared-runtime suite passed all 2,329 tests, including native parity, in ni-build receipt 55f3b72ed0bd4c4aa9de94878e66e791; dispatcher cleanup was verified. Its 3,043 recorded source files match the live checkout, and the reused native executable has SHA256 640d814b7eb4b468b52573290b4a4f56e2a17af82b78a68e1b320b83ca4355bb, identical to the earlier clean native qualification. This closes the post-encoder shared-runtime test rerun, not the separate firmware renderer or physical display checks.

Cold startup check for native base64 encoding: three fresh Chrome sessions per build, alternated, completed with all 329 images decoded and no errors. Demo activation to Home DOM readiness was 1616.3, 1289.3, 1343.5 ms before and 922.8, 862.3, 903.6 ms after; medians 1343.5 → 903.6 ms (32.7% lower). This small, noisy sample measures DOM readiness, not physical display latency or a causal attribution to encoding alone.

Native base64 follow-up on synthetic browser telemetry: two fresh Chrome sessions per build, alternating candidate/control/control/candidate, each measured ten changes at the normal ten-second interval. All 40 updates matched both expected coordinates and no browser errors occurred. Control → candidate median/p95/worst response-to-DOM was 5.65/7.8/13.5 → 5.8/8.0/24.6 ms; second animation callback was 25.75/33.1/36.6 → 24.45/35.9/49 ms. Samples within each session are dependent, and the callback is only a presentation proxy. These small samples show similar medians but cannot exclude tail regressions or establish physical telemetry behavior.

Chrome 159 slow-image startup check: two fresh sessions each of the pre-encoder and current production builds, in control/candidate/candidate/control order, artificially held the first `createImageBitmap` result for 1,500 ms. Each completed all 329 decodes, reached Home, navigated to Settings and returned Home with no decode or browser errors. This verifies recovery from one delayed preload, not a delayed image arriving after activation or physical presentation; the separate delayed-image switch integration test covers the former only in its test harness.

Browser animation, input, visual and retention follow-up measurements are in the performance archive.

At 16:57 CET the long-bar board enumerated under its expected application USB identity, but read-only console `hello` requests timed out twice, including a 20-second attempt. Exclusive custody was released. The cause and on-screen state are unknown; the prior healthy uptime and memory observations are not current. A desktop MTP mount is present, so preserve it and do not infer that a reset or disconnect is safe for another user's active file operation. See the bar plan for details.

The apparent long-bar console stall was subsequently identified as ROM recovery hidden by a stale Linux USB descriptor: the live device descriptor was 303a:0009 with the board's exact MAC. After USB re-enumeration and documented latch clearing, the already-installed application restarted and reported SDK-valid Home from card, no screen error, machine/input/trace disabled and 60,899 bytes internal free. The development watchdog was extended to six hours. This is recovered software health, not optical verification; see the bar plan for details and the watchdog limitation.

The ESP32 emulator suite initially returned 24 passes and one failure (receipt 2af6f25515614a138bd95afdd86950b3). The new pixel test exposed a renderer bug: decoration nodes discarded explicitly styled fills and borders, making notification pills invisible. The renderer fix passed all 25 emulator tests, including pixel restoration after notification removal (receipt 0aa1a8a7e9624565bb25594e597378de; dispatcher cleanup verified). Hardware verification remains open.

The notification pixel regression was extended to assert the separately colored border and translucent fill before removal. All 25 ESP32 SDK emulator tests passed with the stronger assertion (ni-build receipt aa054763ee814f848d9d874e3a0229c6; remote cleanup verified). Physical display verification remains open.

The first long-bar build waited on another owner's dependency lock; only this task's waiter was stopped, and its incomplete dispatcher job was preserved (6bdb56f71c534f9eb50db7824d7dab38). A new build uses the separate emulator toolchain cache and keeps machine control disabled.

The rerouted long-bar target build passed all 25 SDK tests (receipt 9c1bbcdc32f041219161fc61689412f0, cleanup verified); all 1,062 manifest inputs match the checkout. The 6,205,088-byte image SHA256 is ca1345c479f9f4c03029e1b938a299dc659a390696d3eaef2043e40bde47f27f. After confirming the exact board had entered ROM recovery and no open storage files, its existing application was recovered. Serial upload matched CRC32 2688946d, OTA accepted the image and rebooted, but the application did not report confirmed Home; its USB device briefly appeared as native debug then disappeared. Installation confirmation and optical output remain unverified. Do not repeat OTA blindly; observe recovery and inspect boot state.

Post-failure configuration comparison found that this image omitted the previous working build's explicit memory overrides, including external worker stacks and a 69,632-byte main stack. That is a plausible startup cause, not a confirmed diagnosis. A rebuild now uses the exact earlier working target flags; a partially started intermediate build missing the overrides was stopped and preserved (21bd4e3c5dbb4c5bbc2f470658637e5b). A targeted power cycle of only the long-bar USB hub port did not restore enumeration; recovery is being observed without touching other ports.

The exact-configuration rebuild passed all 25 SDK tests (receipt 37109793d4e640569177984948a57d99, dispatcher cleanup verified). Its 1,062 source inputs match the checkout, and its SDK configuration is identical to the last working build. Image size is 6,209,216 bytes, SHA256 add94b346580fdd54ea145e330970404f5fe10634ca037aff15b852fc192fd3c. The board remains absent from USB beyond the watchdog window; its cable reconnection and, if necessary, BOOT/RESET have been requested. This image has not been installed or physically verified.

The long-bar board defaults now contain the previously working build's 69,632-byte main stack, external worker stacks, Wi-Fi instruction-RAM choices and stack watchpoint. A target build without those individual command-line overrides passed all 25 SDK tests (receipt a99061e2d544498f9e8b3f6845fe553f, cleanup verified); its complete SDK configuration matches the prior working build and all 1,062 source inputs match the checkout. The 6,209,152-byte image SHA256 is 05be260739052f461438d3635965dd5af9feaa24b4a5393ec2d5ac08d75bbe47. It has not been installed. The main stack reserves 16,384 bytes more than the old profile default, while the other settings move worker stacks to PSRAM and release instruction RAM; no net saving is claimed without matched physical measurements. Actual startup with these defaults still needs the unavailable board.

On 2026-12-20 the long-bar reappeared with its expected USB serial. Under exclusive custody, framed hello and info succeeded: Home, no screen error, SDK-valid, machine disabled, 60,863 bytes internal free and 4,936,972 bytes external free. A previous boot diagnostic reported a failed 98,304-byte allocation; this does not establish its cause or the current image identity. OTA status was idle. The serial client closed and custody was released; another reservation was queued behind it. The corrected image was not installed, and optical output is still unverified.
