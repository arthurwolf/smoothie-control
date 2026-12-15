# Smoothie Control interaction latency and memory

Planning checkpoint, 2026-12-15. Source audit only. No baseline, implementation or measured gains from this task yet. The earlier display easy wins and performance-memory-display-cores plans are historical context. Preserve existing optimizations including compiled screens, retained scenes, partial repaint, compact raster storage and external allocation defaults. Verify against the live checkout before crediting any item.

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
