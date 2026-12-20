# Historical performance execution record

## 5. Execution record

Baseline checkout ee9a2c8801658f88a28d66c42856edb08da5d0c7 plus local changes. Dispatcher manifests identify exact inputs. The checkout also received concurrent component-registry, machine, screen and fixture edits during qualification. Matched comparisons use the initial input hashes with the performance changes overlaid. Integrated checks cover the live source separately.

### Reproduction

- Target receipt 9d172e1b895e4c7f9b519d93392a78e4. Run `python3 firmware/tools/remote_validate.py target --task-dir "$RUN" --debug-usb --confirmed-board-profile waveshare-original-touch-185 --s3-usb-local-only --size-optimized` on ni-vm via the dispatcher with a fresh marked directory. Baseline app 5,942,464 bytes, SHA256 ba05dfd643ad831d31b9ec59d37f4d827e6c6a83b350755727e87e96d8fd80a9. Original round 360 × 360 only. Respect the asymmetric slots. Use rescue_client.py under custody, verify digest, active slot, supervised confirmation, disabled machine and held rescue after each run. No filesystem migration.
- With that panel, unchanged saved SD test interface and startup catalogue warning, replay `ilium resource run "$RESERVATION" -- python3 -B firmware/tools/interaction_benchmark.py --round-local-only` after reservation and status checks. Baseline harness also captured a BMP after timing. At 43 s check health, dismiss warning via Next and Activate. On Maximum speed Home, inject Next, Previous, Back to chooser, Back to Home, pointer down (180,309), cancel. Three batches of one warm-up plus ten measured cycles, each command isolated. Pair input_admitted with frame_submit and frame_complete by presentation ID within a loss-free trace window. Report first and last completion separately. This measures injected input through scheduler-observed LCD completion, including queueing. It cannot establish physical touch or optical latency. No commands to a machine.
- Browser baseline production receipt 2a7d3934301b4f6f97d10b99b65edb2f. Build native/wasm/build.sh and build_screen_compiler.sh, place the generated modules under packages/core/generated and run web/scripts/build-remote.sh in a whole dispatcher job. Extract dist.tgz under a fresh marked directory. Use `background-run bun web/scripts/interaction-benchmark.ts "$RUN" bench` and repeat with extra, profile and pilot. Chrome 159.0.8154.58 headless ANGLE Vulkan, 1440 × 1000, default printer demo, round 360 × 360 at 150%, encoder. New browser context per run. Wait for fonts. Warm the four actions once, then three batches of ten. Mouse release on Settings and Back, keydown for arrows, to destination DOM mutation and second animation frame. A presentation proxy, not a guarantee of final image decode. Heap collection outside timed cycles. Extra samples use three two-second windows each of idle, Settings animation and paired arrow bursts. Capture-phase counting fixes the original bubble listener missing handled events.
- Use medians, nearest-rank p95 and maxima. Compare batch medians for drift. Command samples include host scheduling noise. Timing controls with tracing off/on measure six admissions, not optical latency. Post-warmup idle windows and diagnostics are separate from screenshots.

### Dispositions by original number

Shared engine. Inspect runtime.cpp, bindings.cpp, input.cpp, scene_cache.cpp, invalidation.cpp and text_memo.hpp. Check with native qualification, scene cache, allocation failure and trace parity.

1. Shared immutable machine and host values, detach the binding map only on actual writes. Transaction rollback retains old values.
2. Render effects retain a const frame. Native consumers use frame() or the shared owner. Wire representation unchanged.
3. Reuse shared geometry and avoid extra copies into effects and presentation. One content vector copy remains for independent mutable interaction flags. Per-node shared allocations would add indirection and change the public node vector.
4. Route input with focus order owned by the matching retained scene.
5. Scroll routing retains parent indices for scrollable geometry. Rebuilds and unretained frames use current definitions.
6. Sorted positions support binary lookup without pointers into retired frames. No index allocated for ordinary unscrollable retained screens.
7. Cache animation requirements by definition and track visible scroll indicators.
8. Cache trigger presence across root and variants. Avoid trigger settlement when absent. Baseline trigger stage alone took about 3.94 ms per focus move.
9. Defer time invalidation to the visible render path. New scene and return paths still read current time.
10. Scroll markers use the existing interaction restamp, preserving layout. Static nodes retain geometry.
11. Reuse hint geometry and draw payloads on an untouched restamp with stable focus. Rebuild on interaction or style changes.
12. Compare theme owner first, fall back to value comparison.
13. Compare aligned prefixes directly, index only the divergent suffix and conservatively refresh on order reversal.
14. Remove exact duplicate rectangles before enforcing the damage limit. Updated exact fixture expectations require native parity.
15. Index the bounded text memo with exact equality including letter spacing, uppercase and monospace.
16. Keep old notification boxes and include both old and new ink in damage, even on final removal.

Panel. Inspect display/present.cpp, render.cpp, dialog.cpp, draw_extensions.cpp, assets.cpp, raster.cpp and main/composition.cpp. Check with host display, interactions, physical trace and framebuffer readback.

17. Retain unaffected plans on consecutive frames with valid fonts, theme, geometry and asset owners. Rebuild decorations and merged hints.
18. Skip planning for an unchanged eligible frame. Still update frame ownership and diagnostics.
19. Pin arriving images until the renderer consumes the batch in the current turn. Flush on the last completion.
20. Same-owner arrivals damage image and canvas clips. A changed revision or overlay retains the conservative fallback.
21. Coalesce metric invalidations and skip placeholder-sized or explicitly placed canvas images.
22. Reuse resolved gradient stops and direction by immutable theme, preserving viewport-dependent sampling.
23. Restrict background grid drawing to intersecting strips.
24. Mirror exact circular insets from half the rows. 180 unsigned 16-bit entries on the round panel.
25. Begin list painting at the first clipped row. Skip invisible chooser rows.
26. Resolve drawing colors in the draw plan.
27. Fill the common ellipse interior by runs. Preserve four-sample coverage along edges.
28. Retain existing planned text metrics and skip off-strip Back and list captions. Live input values, errors and wrapping still use the current font and bounds. An additional global label cache risks stale edits and duplicates retained strings.
29. Reuse dialog layout by frame, theme and font state until dialog changes.
30. Swap a separate preview plan in only for preview painting and discard it at close.
31. Drop decoder source cache and free encoded capacity only after compact conversion has closed the decoder.
32. Inspect alpha per source row using stride. Store RGB565 alone only for fully opaque pixels.
33. Share pending frame with presentation. Keep independent ownership while reads are outstanding.
34. Retain ink boxes instead of old plans and reuse current vector capacity.
35. Trim unusually large plans after a major shrink. Keep transient scratch local where retaining peak capacity would cost more.
36. Share read identity during completion and deduplicate requests. Keep separate cache lookups for admission and pinning, which have different lifetimes.
37. Retain verification. A path or previously cached digest cannot establish identity of newly read mutable bytes. No extra framebuffer, speculative cache increase or DMA relocation.

Browser. Inspect scene_renderer.ts, node_reconciler.ts, accessibility_bridge.ts, text_measurement.ts, create_browser_application.ts and wire_codec.ts. Check with browser platform tests, production replay and delayed asset cases.

38. Compare full node signatures including asset generation and layout dependencies. Reconcile ordering and removals independently of revision gaps.
39. Preserve text and image children when content is unchanged. Focus alone updates accessibility on buttons.
40. Reuse rotated caption elements.
41. Compute zoom once before writes and share the ratio with allocation checks and canvas painting.
42. Skip unchanged canvases, including backing store resizing.
43. Keep valid leases and release replaced or disposed owners. Reject obsolete completions.
44. Coalesce image repaints within a microtask while allowing later arrivals to paint progressively.
45. Reuse encoded hint URLs until the canvas is drawn again. Clear former owners.
46. Patch changed accessibility attributes and keep live input secrecy synchronized.
47. Resolve focus via the reconciler map.
48. Scope one runtime snapshot to the dispatch and its consumers, clearing it in finally.
49. Share frozen preference snapshots until a writer replaces them.
50. Parse binary-free replies directly. Escaped keys and possible byte objects retain the decoder.
51. Cache baseline metrics and invalidate on font or theme generation changes.
52. Update static surface styles only when viewport or theme inputs change.

Additional changes. Avoid refreshing a departing chooser before its Back callback stages the next frame. Schedule browser dispatch at the end of the current event with a task yield for budget overflow. Increase the USB client reply allowance for real health reports. Remove the generated Home navigation target from two passive context screens rather than broadening the allowed actions.

### Bug evidence

- B1 and B2 confirmed. Idle shortcut ignored live notifications and final removal lost old ink. Motion toast cases exercise a deadline, fade, rejection, expiry and exact previous-box damage. No optical comparison implied.
- B3 confirmed. Scene cache tests mutate wrap, overflow, alignment, line count, rotation and icon stacking independently with unchanged bounds.
- B4 confirmed. Equal counts cannot distinguish replacement. Display fixture swaps an entry at constant cardinality and checks full invalidation, plus same-owner arrival damage.
- B5 confirmed. Retry transient failures once immediately, then permit a new attempt on a future frame after 5 s. Preserve permanent digest rejection until package change. Display fixture checks both paths.
- B6 confirmed. Same theme identifier could reuse stale metrics. Scene cache tests change three individual typography fields.
- B7 and B8 confirmed. Delayed image tests in 090-canvas-primitives-unit.test.ts cover pending canvas resources across revisions and icon geometry after replacement.

### Production browser measurements

Integrated build 88d398c739cc4a7a842f9714aa53c2ec, shared engine source f0908ea4c5d99f3805ffc7b21b78e4c83cca3b32b8a48eb543f2b5febe107e79. The compiler source hash also checked. The initial renderer-only iteration (fc9261ad46ed4ad5b276dcad6215ad64) took 73.05, 68.05, 42.65 and 43.8 ms respectively. The input scheduling change was important. With the original registry plus the scheduling change these became 63.4, 56.05, 23.95 and 25.6 ms. Integrated results below include the checkout's updated registry. All runs used the same printer demo flow.

Each row covers 30 timed actions per build in ms, excluding warm-up. The editing mode additionally scrolls by encoder focus until Wi-Fi is exposed, opens the network name field, checks each draft edit and backs out. That paired supplemental run used the frozen baseline bundle after implementation.

| Action | DOM median before → after | Presentation median before → after | Reduction | p95 before → after | Worst before → after |
|---|---|---|---|---|---|
| Settings | 64.9 → 43.5 | 73.65 → 61.30 | 16.8% | 145.7 → 113.3 | 146 → 141.7 |
| Back | 52.6 → 47.95 | 64.45 → 55.95 | 13.2% | 105.5 → 80.7 | 136.2 → 86.4 |
| Next | 17.3 → 6.9 | 42.40 → 21.50 | 49.3% | 49.4 → 29.3 | 50.2 → 35.6 |
| Previous | 20.35 → 7.1 | 44.40 → 25.70 | 42.1% | 47.5 → 38.9 | 47.5 → 40.4 |
| Insert | 2.2 → 2.15 | 23.95 → 22.15 | 7.5% | 35.2 → 34.2 | 38.1 → 34.2 |
| Erase | 2.45 → 2.3 | 26.75 → 23.30 | 12.9% | 36.2 → 35.6 | 37.3 → 37.3 |

Integrated next batch medians 21.7, 18.65, 24.35 ms. Previous 23.65, 26.65, 25.4. Settings 65.5, 50.55, 63.0. Back 55.85, 55.0, 60.75. Editing differences overlap batch noise. Browser Home PNG identical (SHA256 3dd20fdd67d1e49e7b6498a108b873b4beed5482c504a14935166eb0d9dcdf1f). No console or request errors. Post-GC DOM nodes 2,142 throughout. End heap 11,740,452 → 11,808,776 bytes (+0.58%). Optimized batch samples 11,855,692 / 11,758,584 / 11,808,776.

Six two-second windows on each build, including a reverse-order repeat. Idle surface mutations zero throughout. Animated Settings median mutations 9,945 → 76, layouts 39 → 0, script time 188.2 → 98.1 ms, task time 442.9 → 303.0 ms. Frame interval about 16.7 ms. Intervals above 25 ms numbered 2 → 5. Burst mutations 8,229 → 2,335, layouts 207 → 90, script time 159.8 → 135.6 ms. Burst task time increased from 361.9 to 440.2 ms, with wide variation (236–591 and 376–788 ms). Intervals above 25 ms fell 19 → 12. The two-second observer saw 179/180 requested keydowns in both builds, so that window does not prove complete delivery. All four isolated actions completed in all 30 cycles.

Browser type check and 447 tests passed (c0c968d25a4a431a9c04927f6325bcff). Fixed standalone input type reconciliation and missing preview counters. Updated test drivers to use the production component registry, expanded switch hit targets and painted thumbs, and visible sibling labels of transparent hit targets. Screen note comments are separated from the checked generated Wi-Fi YAML. Two read-only templates also use their existing compact title style without a forbidden node extension. The passive-action whitelist is unchanged.

The supplemental `delivery` mode arms the listener before sending keys and counts distinct changes in the focused accessibility label through one second after the last input. Both production builds received 180 of 180 keydowns. The old build exposed 2, 0, 2, 6, 2, 4 distinct focus changes per 30-key burst. The optimized build exposed all 30 in order in each of six bursts (Settings → Print → Settings, repeated 15 times). This explains why the optimized burst can do more work. The observer cannot distinguish coalesced paints from lost inputs on the old build, or prove that each intermediate frame reached the monitor. Neither run had browser errors.

### Final browser package and fresh baseline replay

Receipt c8b0541eba744adfb1a5448e0c8afbec. Rebuilt with the generated engine (SHA256 87eb621d9319b99779c35059f14e14657c32a2784ee4253749cd395b138274d6) and checked both passive templates byte for byte inside dist. Repeated bench, editing, extra, pilot and delivery. The original bundle was replayed again because host load varied. Use these pairs for the final comparison. All times are ms, 30 measured actions each. Percentages use the fresh baseline.

| Action | DOM median | Presentation median | Reduction | p95 | Worst | Final batch medians |
|---|---|---|---|---|---|---|
| Settings | 43.9 → 30.5 | 55.05 → 40.25 | 26.9% | 140.6 → 76.7 | 405.3 → 81.2 | 48.35, 39.70, 37.70 |
| Back | 43.0 → 25.25 | 55.15 → 38.45 | 30.3% | 123.5 → 57.8 | 134.8 → 105.5 | 38.40, 39.05, 38.30 |
| Next | 19.05 → 5.15 | 44.15 → 27.35 | 38.1% | 50.6 → 31.5 | 52.9 → 34.0 | 25.80, 26.25, 28.00 |
| Previous | 20.95 → 5.90 | 44.70 → 25.85 | 42.2% | 48.1 → 31.7 | 55.2 → 33.4 | 24.10, 25.00, 28.90 |
| Insert | 2.05 → 2.45 | 24.95 → 24.55 | 1.6% | 43.7 → 35.4 | 45.6 → 35.9 | 21.65, 28.10, 24.75 |
| Erase | 2.35 → 2.15 | 24.25 → 24.70 | −1.9% | 45.2 → 39.9 | 45.8 → 40.6 | 26.00, 25.50, 22.50 |

No consistent change for text editing. Same Home PNG, no errors and 180/180 ordered focus changes on the final package. Retained nodes 2,142 → 2,142 and heap 11,679,880 → 11,786,224 bytes (+0.91%). Three two-second windows each. Animated Settings median mutations 9,690 → 80, layouts 38 → 0, script 211.9 → 84.7 ms and total task time 560.4 → 223.9 ms. Burst mutations 8,229 → 2,335, layouts 207 → 90, script 147.2 → 105.2 ms and task time 342.6 → 293.7 ms. The earlier burst task-time increase did not repeat. Intervals above 25 ms numbered 3 → 0 for animation, 15 → 2 for bursts and 3 → 6 for idle, with zero idle surface mutations and layouts.

### Shared core and panel checks

- Broader check remains red. Receipt 7d06d3e5335a412b9a49adabce2b56da ran the same 12 test files with each engine against identical content. Each passed 753 of 888, with exactly the same 135 failing names. These cover operator flows, component expectations and missing referenced content. The comparison isolates engine changes, not all differences from a clean checkout. Left unrelated assertions and operator behavior intact.

- Native qualification a846ede7c84644b790287aa0c056b30e passed, including 684 parity cases, 54 scene-cache checks, motion toast and allocation checks. Idle test with 24 buttons made no allocations over 100 ticks. Copying the model 100 times made 2,600 allocations with or without a frame. This isolates frame-copy cost and does not count physical heap activity. Verified 682 generated fixtures. The 89 updated fixtures changed only dirty regions (135 arrays). Corrected native serialization of font size, icon stack and text rotation. Also ran 42 rescue client tests and cross-language, gesture and wire checks. Focused core rerun 91a1e69590864d97b959808aa895bd75 passed 739 tests.
- Firmware host display a0d06f2fc2664e34b237bfd3fd026678 and interactions 00cd79de86154ab881b9ae00686187b7 passed. The former includes 291 and 554 render checks and direct capture, the latter 302 interaction checks. Fixed a failure discovered during iteration when a second frame arrived before the previous refresh. Pending refresh now prevents paint-plan reuse. Reproduce using the same remote_validate.py runner with `host --suite display` and `host --suite interactions` and separate marked task directories.
- The app is larger than the 5 MiB secondary slot. To update the 6 MiB primary slot we used an existing verified original-round, machine-disabled, USB-local-only app as an intermediate supervised boot in the smaller slot. Receipt 76298beb949446a5a4ed0807253a194c, SHA256 eeb3ee83ebdea4952fdcaa229fd30b4303aab43df1b128398034a8b7fa4d6a6e. Never write these larger images to the smaller slot. No bootloader or partition changes.

### Round display, intermediate build

Receipt fa37c1a8ddfa402597768288f31df6d9, 5,953,344 bytes, SHA256 7bebead30902f1753f71cf044a5307a1b63349c0138da50aca2903d8cc65b971. All 24 SDK checks passed. The original round panel completed all 180 isolated actions. Median completion in ms for Next, Previous, chooser, Home, press and cancel was 46.50, 46.22, 88.27, 145.32, 32.98 and 31.28. The slowest press (75.01 ms) included two layout passes between submit and completion. This happened once in 30 presses and the p95 fell from 53.56 to 36.49 ms. Both builds had three actions with an extra pair of layout passes. No scheduling or animation rate was reduced. The final BMP matched the baseline.

This version left 20,539 bytes minimum free internal memory, 216 fewer than the baseline, despite 6,072 more free external bytes at the end. Linker inspection showed two software queues of 8,200 bytes each in internal memory. Only tasks access them, under the queue lock. Move these into external static storage on supported S3 configurations, retain the internal TinyUSB staging buffer and advance the queue by exactly the write count without copying the same payload back.

### Final round panel measurements

Receipt dfcc044050a04a6e889448a48307e2cb. Only usb_device.cpp changed from the intermediate target. App 5,953,328 bytes, SHA256 1abd20f4e1ef6898d89347c46a665bcfff98c293d67fd781bc3963af6511d94e. SDK tests 24/24. Linker data confirmed 16,400 bytes moved from internal to external BSS. Verified the physical trial and subsequent supervised run with trial_health=1, sdk_valid=1, machine_allowed=0. USB input and tracing disabled before closing. Confirmed held rescue, ota_0 selected, zero failed attempts, no upload. The reservation client disconnected during the run. Verified the recorded workload's exit, the panel's own recovery reply and the resource server's termination evidence before release. Custody released. No 5-inch use or machine action.

30 isolated admissions per row per build. Times in ms through last matched scheduler-observed LCD completion, including the intervening chooser refresh on baseline Home. No trace gaps or failed frames in these samples. All 180 completed on each image. Each reported asset count was zero pending. No claim of optical timing or asynchronous image completion.

| Action | Median before → after | Saved | p95 | Worst | Final batch medians |
|---|---|---|---|---|---|
| Next | 60.01 → 46.68 | 22.2% | 63.02 → 51.29 | 64.84 → 52.10 | 46.11, 46.61, 47.05 |
| Previous | 58.65 → 47.32 | 19.3% | 64.35 → 49.88 | 65.80 → 51.47 | 47.49, 47.73, 47.10 |
| Chooser | 101.91 → 88.82 | 12.8% | 161.25 → 95.25 | 171.18 → 96.68 | 90.16, 87.78, 89.60 |
| Home | 261.79 → 144.01 | 45.0% | 271.89 → 153.96 | 343.44 → 186.70 | 143.79, 144.01, 144.35 |
| Press | 50.26 → 32.78 | 34.8% | 53.56 → 37.01 | 55.43 → 37.60 | 32.88, 32.25, 32.74 |
| Cancel | 41.02 → 31.40 | 23.4% | 46.23 → 35.68 | 46.96 → 37.63 | 33.16, 31.20, 31.22 |

First completion equalled last except on baseline Home, where median first completion was 167.17 ms, p95 173.40 and worst 175.29. The first frame refreshed the departing chooser. Final Home took one completion instead of two. Damage calculation during return fell from 8.35 to 0.92 ms. For Next, median admission to submission went from 33.24 to 23.53 ms and submission to observed completion from 25.75 to 22.95 ms. Model copy 2.86 → 0.65, trigger settlement 3.94 → 0.03, render 4.45 → 3.80 and commit 2.44 → 0.54 ms. Stage medians do not add exactly.

Six-command admission time with tracing off 312.72 / 310.76 → 247.57 / 244.63 ms, with tracing on 316.80 / 310.45 → 249.90 / 242.56 ms. Each traced burst had six admissions and six completions. No completed frames in three two-second idle windows on either build. The final 360 × 360 BMP was identical on all three performance builds (SHA256 d095c175c94b78405dc972aa0fe4216c992d1ca29dace483ff9b35c85689bfb6).

| Memory in bytes | Baseline | Final | Difference |
|---|---:|---:|---:|
| Minimum free internal | 20,755 | 38,343 | +17,588 |
| End free internal | 20,967 | 38,667 | +17,700 |
| Largest internal block | 12,800 | 30,720 | +17,920 |
| End free external | 5,223,144 | 5,219,436 | −3,708 |
| Largest external block | 4,456,448 | 4,587,520 | +131,072 |
| Main stack high-water free | 49,880 | 50,584 | +704 |

Internal minimum and largest block were stable over all 12 readings on each build. Final external free ranged from 5,209,352 to 5,221,540. The 16,400-byte relocation is exact. Heap differences also include allocator and boot variability. Keep the extra headroom for fragmentation and transfers. No extra permanent frame cache. No leak apparent over these runs, no long-term guarantee.

### Acceptance limits

All 52 decisions and eight defect verdicts are recorded. The measured interactions improved on both platforms. Full workload coverage remains open. The round display boots a saved test interface with a catalogue repair warning. Its Home and chooser do not match the browser printer demo. We preserved the user's storage and interface choice. The console lacks a temporary package override. No matched physical Home–Settings, continuous scroll, editing, changing telemetry, notification animation, cold/warm image-heavy or drawing-heavy screen timings were obtained. Delayed assets, preview and notification cases have automated coverage only. Browser editing includes scrolling into view without a separate scroll timing. Raw touch-to-light timing, bytes on the panel bus, separate DMA-capable heap and external low-water marks, cache occupancy, physical allocation counts and long-duration drift remain unmeasured. Use a disposable non-persisting interface and identical added instrumentation on both images for those comparisons. No inference from compilation or unrelated simulator results. The wider test failures above also remain open.

## 6. Additional panel optimization pass

Implemented in the working tree after the first physical comparison. The timings above do not include this pass. Verify as a group against that firmware and use targeted tests for correctness.

53. USB queue writes use one contiguous copy plus a second only at wraparound.
54. USB receive reads and transmit staging share a bounded two-span copy. Short writes still consume only accepted bytes.
55. Skip the initial transmit capacity query when the queue is empty. Preserve the final drain check.
56. Size the incoming frame asset vector from the prior pin count, bounded by the new node count.
57. Size partial repaint scratch from the actual count of nonempty ink boxes.
58. Build the asset lookup key with one capacity reservation, shared with insertion.
59. Collect hint indices during node planning, eliminating a full frame traversal.
60. Borrow the theme identifier from the immutable frame.
61. Borrow authored node text roles instead of copying their strings.
62. Resolve the typography token once per node plan.
63. Share one typography lookup across measurement operations.
64. Compute line spacing from the already selected face in both paths.
65. Bypass rounding for unit line height.
66. Bypass letter-spacing arithmetic and rounding at zero tracking.
67. Skip theme map traversal when font selection has an explicit pixel size.
68. Measure non-uppercase strings by reference without a temporary copy.
69. Transfer line strings directly to the retained layout.
70. Skip formatting underlying values for busy buttons.
71. Borrow input captions, masks and placeholders while painting strips.
72. Size the secret mask from UTF-8 character starts before filling.
73. Only look up muted ink for placeholder rendering.
74. Resolve fallback foreground and border colors only when needed.
75. Avoid the focus palette lookup for a resolved custom focus color.
76. Reserve gradient capacity from its stop count and resolve each stop without constructing an optional string.

Also guard button icon geometry with no asset reference before dereferencing. Keep the existing clipping, color fallback order, zero-tracking semantics and USB buffer capacity. The isolated demo builds use the recorded manifests, a nonpersistent built-in candidate when there is no pending switch, and extra internal DMA and external minimum-free counters. These benchmark-only changes are excluded from normal firmware.

### Follow-up qualification and latest device state

The physical state below supersedes the first comparison. Display receipt a743599f1e814ae59fcbbd723b2d0cbe passed 291 display checks, direct framebuffer capture and 554 pure renderer checks. USB receipt fc74103c27024176b9ec233aa35d53d1 passed the extracted real queue and pump with full, empty, wrapped, peek, partial-consumption, busy and idle cases. Both TinyUSB source hashes matched. The first direct Python dispatcher invocation was rejected and the whole job used the supported shell runner.

With the same round target options plus `--reuse-emulator-toolchain` for the pinned mirrored tools, each of these builds passed 24 SDK tests. Only install after digest verification. The mirror avoided the original dependency download failure. Retired the two obsolete build attempts after the successful replacements. The dispatcher preserved c7ee463385254f0697fb4342c52cbeab on an exit-status mismatch.

| Purpose | Receipt | App SHA256 |
|---|---|---|
| Instrumented original | 62e71c029bea4dd49b78e5b7b6613cbb | 8e95de030b349d805dde6dda7521afa89a41b206227bff4fa40203e2675d6d44 |
| Instrumented optimized | 56409e10b19347d4afd35c4b5093ccb8 | 763e4f5252ef4cacbd04bbc9399fde346a3528950e0b00345ce8107fefebff5a |
| Normal local-only follow-up | 7086072bffbb4b4282ad85ef7cca4add | 9ea66947e65d6d95368a24f2dc8057ae8347c9199f36c2a319dbec489cd52761 |

Use the round replay command above with `--printer-demo` after `--round-local-only` for the two instrumented builds. The printer demo opened without modifying the saved selection. Verified screen captures for the Settings button at (228,250), four Next inputs including a scroll, and Back at (137,312). Direct scroll and generic Back did not achieve these transitions. Measure from pointer release admission, identify the destination instance at nav_present and match its zero-pending frame submission to completion. The session used a dedicated supervisor with the same sequence and a post-run capture.

Partial original demo results only. Settings median 365.96 ms, p95 387.09 ms (29), Home 341.68 ms, p95 467.68 ms (28). Fourth focus step including scroll 260.91 ms, p95 272.43 ms (28), with 127.6 ms median core rendering. Three one-second animated intervals produced 18, 19 and 17 completions. Minimum free internal 20,575 bytes, internal DMA-capable 12,867 bytes (overlapping), external 4,680,804 bytes. Do not compare this incomplete run with the saved-interface measurements.

At 2026-12-15 20:10:41 local time the kernel recorded a disconnect and re-enumeration as 303a:0009 on the original baseline firmware. The panel was running the third batch. Cause unknown. The ROM responded with the exact round MAC once. Watchdog reset did not restore rescue, subsequent serial communication failed, and the installed reset helper could not match the colon-form serial. No workload or reservation left on the board. The instrumented original is still selected, not the normal follow-up image. After physical reset, verify held rescue and run the paired comparison, then restore and verify the normal follow-up using the verified small fallback between primary-slot images. The 24 additional changes have no measured speedup yet.

### Preflight for resuming the physical comparison

Rechecked all three application binaries against the digests above. Compared both instrumented build manifests with their respective normal builds (9d172e1b895e4c7f9b519d93392a78e4 and 7086072bffbb4b4282ad85ef7cca4add). Each differs in exactly two files. All files in the two isolated source trees still matched their recorded build digests.

To reproduce the instrumentation in isolated copies only, in firmware/main/composition.cpp at the boot_candidates assignment, when builtin is available and ready.pending_switch is false, clear ready.entries and set ready.candidates to {kBuiltinInterfaceId}. Otherwise keep the normal assignment. In firmware/components/sc_platform/system/debug.cpp extend the composite info reply immediately before the final ext8_free field. Read int8_dma_free, int8_dma_min and int8_dma_largest via heap_caps_get_free_size, heap_caps_get_minimum_free_size and heap_caps_get_largest_free_block with MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA. Read ext8_min with heap_caps_get_minimum_free_size and MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT. The earlier diagnostic block serves a different transport.

Independent trace check found 63 isolated navigation windows including warm-ups. Each contained one admission and dispatch and an ordered activation, presentation and LCD event with matching navigation ID. Matching each submitted revision to its own scene and pending count, then following the presentation ID to completion, reproduced both provisional medians. One initial Settings warm-up lacked an asset-complete frame in the 1.1 s window. Extend cold observation with additional trace windows. No nav_origin record was emitted for these pointer releases. The samples support an isolated timing estimate only and do not pass the stricter request-origin check.

A further attempt to start the selected application via the ROM serial reset sequence failed before synchronization. The original round panel still enumerated with the bootloader identity. No flash write or reservation remained from this attempt.

## 7. Final round comparison, 2026-12-16

This supersedes the pending reset and partial run in section 6. The user's reset restored the exact round board to held rescue. Confirmed its serial and recovery protocol before use. Repeated the entire printer demo on the two section 6 instrumented images. Each batch began with a fresh supervised boot and ended in verified held rescue. No partial data from the interrupted run was included. Installed and confirmed the normal local-only follow-up (receipt 7086072bffbb4b4282ad85ef7cca4add) and reran the original saved interface. Machine disabled, input injection and tracing turned off, zero failed launches, primary slot selected, no upload, held rescue restored and custody released. The temporary demo is no longer selected. No further reset needed.

### Round printer demo

Use three independent invocations of the section 5 panel command with appended arguments `--printer-demo 0`, `--printer-demo 1` and `--printer-demo 2` under separate reservations. One warm-up cycle per boot with a 1.55 s observation window per navigation, then ten measured cycles with 1.10 s windows. Matched hardware runner also downloaded a screenshot after each batch. Tap release to target instance with zero unresolved assets and completed presentation, in ms. Each navigation had matching activation, presentation and LCD IDs, a checked destination and no trace loss. No explicit nav_origin event, so these are isolated timing estimates. Focus measures first completion submitted for a scene revision after dispatch. No optical timing implied.

| Action | Median before → final | Reduction | p95 | Worst | Final batch medians |
|---|---|---|---|---|---|
| First Settings after boot (3) | 1468.01 → 1057.30 | 28.0% | insufficient sample | 1471.38 → 1061.02 | 1052.02, 1061.02, 1057.30 |
| Warm Settings (30) | 362.42 → 309.44 | 14.6% | 396.00 → 319.90 | 495.46 → 320.37 | 312.57, 307.14, 309.10 |
| Return Home (30) | 338.13 → 293.64 | 13.2% | 449.14 → 319.98 | 465.65 → 390.63 | 294.95, 293.64, 291.00 |
| Focus 1 (30) | 88.73 → 49.88 | 43.8% | 100.60 → 61.89 | 102.16 → 62.52 | 45.88, 48.73, 54.34 |
| Focus 2 (30) | 97.45 → 65.45 | 32.8% | 112.66 → 77.54 | 113.02 → 81.18 | 65.45, 65.07, 65.28 |
| Focus 3 (30) | 106.18 → 64.88 | 38.9% | 115.86 → 78.76 | 221.23 → 81.53 | 65.86, 66.18, 64.57 |
| Focus with scroll (30) | 258.18 → 211.81 | 18.0% | 273.41 → 231.23 | 276.26 → 315.78 | 211.46, 212.91, 211.44 |

Warm first feedback medians for Settings and Home were 59.78 → 37.33 and 92.06 → 44.73 ms. Worst first feedback for Home rose 113.58 → 172.99 ms even as its p95 fell 110.00 → 64.49. Animated Settings completions over three one-second windows were 18/18/18 → 19/18/19, median intervals 56.99/56.19/56.24 → 51.03/52.98/50.95 ms. Minimum free bytes across all readings were internal 20,575 → 37,799, DMA-capable internal 12,867 → 30,091 (overlapping), external 4,706,664 → 4,749,648. All six final Home captures matched, SHA256 83539e91d24098d338ac51fc62d6673844d10d34322cf7d0f6e8635e02c5d72c. The optimized install-time screenshot differed by four icon pixels with at most nine levels per channel. The difference did not persist.

### Normal firmware on the saved interface

30 measurements per action per version, ms to last completion. The previous optimized column precedes the 24 additional changes. All 180 actions completed. All original and final saved Home captures matched. Startup warning also matched. No extra permanent framebuffer.

| Action | Baseline | Previous optimized | Final | Total reduction | p95 before → final | Worst before → final |
|---|---|---|---|---|---|---|
| Next | 60.01 | 46.68 | 46.31 | 22.8% | 63.02 → 55.21 | 64.84 → 86.95 |
| Previous | 58.65 | 47.32 | 47.81 | 18.5% | 64.35 → 51.56 | 65.80 → 51.84 |
| Chooser | 101.91 | 88.82 | 87.53 | 14.1% | 161.25 → 95.21 | 171.18 → 96.44 |
| Home | 261.79 | 144.01 | 142.57 | 45.5% | 271.89 → 146.23 | 343.44 → 188.81 |
| Press | 50.26 | 32.78 | 31.30 | 37.7% | 53.56 → 35.67 | 55.43 → 35.80 |
| Cancel | 41.02 | 31.40 | 30.08 | 26.7% | 46.23 → 34.15 | 46.96 → 35.95 |

The additional pass showed small mixed changes. Press and cancel improved by 1.48 and 1.32 ms, Previous increased by 0.49 ms. One Next included two extra layout passes between submit and completion. No completed idle frames. Both traced bursts completed 6/6. Minimum free internal 38,307 bytes (+17,552 vs original), largest block 30,720 (+17,920), end external 5,219,476 (−3,668), largest external 4,456,448 (unchanged), main stack margin 50,576. See linked follow-ups for bar typing, scrolling, bus bytes, browser telemetry and test reconciliation. Physical live data, notification removal, allocation totals and long-duration drift remain incomplete.

[Bar](2026-12-16-bar-display.md) · [Scroll](scroll.md)


## Archived 2026-12-17: browser startup investigation

An asset pilot confirmed that checking surface `<img>` elements is insufficient for the demo: the browser uses `createImageBitmap` and had completed hundreds of decode calls by the Settings observation. The source snapshots produced different decode counts, so matched cold/slow-asset measurements remain open. See [Scroll](scroll.md#browser-asset-loading-pilot).

The browser cold-asset pilot located a potentially significant startup bottleneck: interface activation sequentially validates every package image before starting Home. Four instrumented click-to-Home-ready samples ranged 2.7–7.0 s, but the original/current snapshots contain different numbers of decoded images and the timing includes other startup work; no matched regression or isolated decode cost is established. Preserve validation, rollback and memory bounds when investigating. See [Scroll](scroll.md#browser-asset-loading-pilot).

A follow-up isolated `createImageBitmap` promise durations during startup: their sums were approximately 0.18–0.26 s per session, while the broader click-to-Home-ready endpoint took 3.3–8.1 s. The endpoint includes other work and the packages differ; further stage-level profiling is needed before attributing the delay or changing validation. See [Scroll](scroll.md#browser-asset-loading-pilot).

The startup breakdown showed the benchmark's own automatic scroll step added roughly 0.85–1.04 s after fonts were ready. Screen-ready observations ranged 1.6–4.5 s from before the automation click and still include actionability and host scheduling; they do not isolate activation. See [Scroll](scroll.md#browser-asset-loading-pilot).

An in-page click-admission pilot localized 1.58–2.24 s to the first-to-last image-decoding interval, while the sum of decode promises was 0.26–0.52 s. The interval also includes sequential content reads and scheduling; packages differ and sample counts are small. See [Scroll](scroll.md#browser-asset-loading-pilot).

Two sampled current-browser startup profiles attributed 87–124 ms to object URL creation and 0.67–2.44 s to idle samples; sampling and minified frames do not identify the idle cause. Lazy URL creation has possible validation and rollback consequences and is not yet a justified optimization. See [Scroll](scroll.md#browser-asset-loading-pilot).

Two instrumented current-browser startup pilots observed about 335 successful IndexedDB get requests by Home, with summed request durations of 394/431 ms; these include scheduling and may overlap. Click-to-Home was 1.84/2.10 s. This narrows but does not explain the sequential-validation interval. See [Scroll](scroll.md#browser-asset-loading-pilot).


## Archived 2026-12-17: completed browser and early device checks

During the startup investigation, an additional cache correctness bug was identified: evicting an image from an older content generation could discard dimensions belonging to the current generation. Metrics now use the same generation-specific key as decoded entries; a regression case exercises old-generation eviction while the current image remains live. All 479 browser tests passed in remote job 442fd3b1bdb54146beb25803ecf4bc1a, followed by type checking and a production build; its artifact collection failed because generated dependency symlinks were left in the source snapshot. Clean remote job e2474d873e774b8eae53c46f7d282dd0 passed the focused regression, type check and production build and verified cleanup. No startup speedup is claimed for this fix. Concurrent preparation was not adopted because it can reject otherwise valid packages near the existing memory limits.

A fresh production build containing the cache fix passed remote job 792bfc40360640e59df163a0f43129a7. Headless Chrome 159 opened the Printer demo and exercised Settings, Back, Down and Up with no console, page, network or request errors. This was one functional smoke test, not a matched performance or optical measurement.

Browser startup now avoids measurement invalidations for preloaded images belonging to neither the active nor the last painted interface. A byte-matched six-session Chrome comparison measured median demo click to Home DOM update at 2,298.9 → 959.5 ms (58.3% lower), with 329 decodes in every session and no browser errors. Clean remote job 18b6d6d99c0442e28bc81f948c967988 passed all 480 browser tests, type checking and the production build. A subsequent focused run passed 21 interface-selection tests, including a delayed image completing during a switch. This is browser DOM timing rather than optical presentation; the broader acceptance gaps above remain open. Details and individual samples are in [Scroll](scroll.md#browser-asset-loading-pilot).

Final-build browser follow-up: 240 scroll actions reached their targets; pooled second-callback medians were 33.45 → 18.50 ms down and 33.30 → 17.55 ms up. The final build delivered all 360 expected paced keyboard transitions versus 352 on the original. Forty simulated live-data updates were correct; median DOM update was 12.0 → 8.05 ms. Home and Back screenshots matched the immediate pre-startup-change build exactly; Settings differed in its fading scroll indicator. Idle, animation and memory qualifications, sample limitations and retained outliers are recorded in [Scroll](scroll.md#browser-asset-loading-pilot).

A read-only long-bar console check after 9,333 seconds of uptime reported Home, no screen error, input injection disabled, `sdk_valid=1`, `machine_allowed=0`, internal free/minimum 60,911/60,091 bytes and external free 4,764,536 bytes. The reservation was released with no screen or firmware changes. This confirms continued communication and software health, not physical visibility or a matched memory benchmark.


## Archived 2026-12-18: source and screenshot rechecks

### Source identity recheck

Rehashed the 3,150 project files in the browser production snapshot against the current checkout; all match. Its extra `.scratch-reaper` marker exists only in scratch and is not a source input. Rehashed all 1,062 entries of installed long-bar firmware build receipt ed14689fc3a04a399289aec7e52ba714 against the checkout; all match. These checks establish source identity at this point, not runtime or physical display acceptance, and do not test for newly added files outside the recorded input lists.

A first actual-browser screenshot comparison showed the same Settings controls and positions in both builds, but animation phases and a one-pixel Home screenshot-height difference prevent a pixel-parity conclusion. Details are in [Scroll](scroll.md#browser-screenshot-inspection); visual parity remains open.

A fixed-crop screenshot follow-up with the pointer moved off the panel reduced the Settings difference to 284 pixels confined to the scroll indicator; the larger earlier difference was associated with pointer hover. Home pixel differences remain unexplained, so full visual parity is still open. See [Scroll](scroll.md#browser-screenshot-inspection).

Repeated screenshot sessions show the small Settings indicator difference varies within either build; Home screenshots are stable within each build but retain 1,598 mostly low-level cross-build pixel differences. The cause and broader visual parity remain open; see [Scroll](scroll.md#browser-screenshot-inspection).

At an explicit 100% scale, original/current browser Settings screenshots for the 800 × 480 landscape preset had the same control placement and 108 differing pixels; initial Home capture height differed by one pixel, preventing a valid direct comparison. The check is limited to one viewport and two screens. Details: [Scroll](scroll.md#rectangular-browser-screenshot-check).


## Archived 2026-12-18: browser follow-up

Native base64 follow-up on browser animation and idle: two Chrome sessions per build, control/candidate/candidate/control, each with three two-second idle, animated Settings and burst windows. All sessions reported no browser errors; idle surface mutations were zero throughout. Animated Settings produced 74–76 mutations per control window and 74–78 per candidate window. Burst script-time medians were 195.75 → 150.15 ms over six windows per build, but variable scheduling, only two sessions and differing event counts prevent attributing the difference to the encoder. The burst observer recorded all 30 keys in all control windows and 28/29 in one candidate window in each session; the fixed two-second observer can end before automation sends all keys, so this is not evidence of input loss or delivery. Use the separate one-to-one paced-input test for delivery claims.

Native base64 follow-up on paced browser input: four fresh sessions in control/candidate/candidate/control order, six 30-key sequences per session at a nominal 100 ms interval. Each build received all 360 keys and produced all 360 expected focus transitions; all four sessions exited successfully with no browser errors. Pooled keydown-to-focus median/p95/worst was 6.75/11.8/19.9 ms control and 7.1/12.9/28.0 ms candidate. Results share two sessions per build, so they cannot rule out small tail changes or establish physical input delivery. This separately confirms delivery at the tested rate; it does not interpret the timed burst-window counts above as dropped input.

Native base64 visual follow-up compared pre-encoder and current builds in Chrome at the same fixed 540 × 540 panel crop after pointer removal and a 1.2 s settling delay. Home and returned Home were RGB-identical; Settings differed in 60 pixels within a 14 × 7 px part of the scroll indicator, whose fade phase can differ. Both sessions had no browser errors. This is a limited screenshot comparison, not visual parity for all screens or a physical panel test.

Native base64 retention follow-up: four fresh Chrome sessions in candidate/control/control/candidate order, each performing 500 Home–Settings–focus cycles and collecting garbage every ten cycles. All 8,000 actions completed without browser errors; every checkpoint reported 2,149 DOM nodes. Post-collection JS heap at cycles 10/300/500 was 11,903,172/12,816,728/12,866,352 and 11,901,868/12,803,028/12,864,292 bytes for control, versus 11,892,584/12,794,984/12,854,668 and 11,892,868/12,945,656/12,920,732 for candidate. Candidate median at cycle 500 was 22,378 bytes higher; one candidate session decreased between cycles 300 and 500. These are Chrome-reported JS heap endpoints with instrumentation, not peak memory, native bitmaps, proof of leak freedom, or a full workload survey.

