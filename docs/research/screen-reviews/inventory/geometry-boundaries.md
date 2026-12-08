# Authored viewport boundaries

History: see [geometry-boundaries.archive.md](geometry-boundaries.archive.md).

This cross-check reads variant predicates from the authored route inventory. The count is per route, regardless of how often the same bound appears in its variants. Several bounds can be active on one route. A neighboring dimension only exercises a transition when the other predicates and capability guards select the intended root.

| Predicate | Pixels | Routes | Neighboring pixels |
| --- | ---: | ---: | --- |
| `max_height` | 159 | 1449 | 158, 159, 160 |
| `max_height` | 200 | 33 | 199, 200, 201 |
| `max_width` | 200 | 1 | 199, 200, 201 |
| `max_width` | 319 | 1449 | 318, 319, 320 |
| `max_width` | 699 | 131 | 698, 699, 700 |
| `max_width` | 799 | 33 | 798, 799, 800 |
| `min_height` | 160 | 3 | 159, 160, 161 |
| `min_height` | 201 | 1 | 200, 201, 202 |
| `min_height` | 420 | 33 | 419, 420, 421 |
| `min_height` | 900 | 27 | 899, 900, 901 |
| `min_height` | 1200 | 27 | 1199, 1200, 1201 |
| `min_width` | 320 | 133 | 319, 320, 321 |
| `min_width` | 700 | 1 | 699, 700, 701 |
| `min_width` | 1100 | 33 | 1099, 1100, 1101 |
| `min_width` | 1800 | 27 | 1799, 1800, 1801 |
| `min_width` | 3000 | 27 | 2999, 3000, 3001 |

Cross-checked 2,056 inventory rows. Verify shape, orientation, priority and capability at each tested coordinate. The earlier compact 256×144, round 360×360 and 720p initial browser images cover representative sizes. They leave authored edge transitions open. Browser host breakpoints are recorded in the [coverage matrix](../coverage.md).

## Current research-led geometry inventory

The current census covers 2,091 routes, including 1,498 with adaptive variants, 1,983 adaptive route and argument cases and 7,768 alternate declarations. Of these, 5,274 are candidates at the twenty named presets and 1,079 have literal-false guards. Of the 1,415 declarations outside those categories, 1,190 are the paired short-round recovery variants on 595 screens. The only round size in the twenty-preset census is 360 × 360, outside their 160–240 px range. Their simulated navigation and browser checks are tracked in the [short-round recovery ledger](motion-status-initial-dispositions.md#short-round-fallback-in-alternate-layouts). The other 225 still require separate boundary or priority accounting. The audit matched all 1,498 adaptive source digests to the checkout. The previous census recorded 6,129 alternate declarations. At density 1, the static candidate scan accounts for 5,028 declarations eligible at the twenty named presets, 1,079 literal-false guards and 22 roots whose selection occurs at intermediate sizes. All 22 intermediate roots belong to Work coordinates and Machine SD across eleven packages. Their 308 marked-root comparisons at fourteen boundary geometries still match the current source and engine digests and each intermediate root was selected. The preceding census had 5,434 declarations, including 4,523 eligible, 889 literal-false and the same 22 intermediate roots. Compared with the preceding table, 454 routes have at least one changed exact-preset candidate set. Refreshing 493 changed cases reconciled all 1,971 adaptive keys and 128,255 comparisons to current sources. The engine selected all 5,028 eligible alternate roots. A separate 120-comparison Pi capability replay selected the three remaining bases for Login, Controller profile and Ethernet. Selection proof is separate from painted, input and operator workflow checks.

The catalogue now contains 2,090 authored routes, of which 1,496 declare adaptive variants. The 5,374 variant declarations include 2,006 with an expression or density predicate. Every declaration fits the dimensions and shape of at least one of the twenty catalogue presets when evaluated by geometry alone. Of the conditional declarations, 889 have a literal false condition and can never win selection. They are retained as generated source and excluded from effective render coverage. Evaluate the remaining predicates and competing priorities before counting selectable roots. The subsequent file-picker layout adds 11 declarations, one per bundled package, at rectangular widths of at least 420 and heights of 160–240. This brings the source declaration count to 5,385 without changing the route count. The current short-file-list interaction replay covers all eleven new roots.

The current tree adds thresholds at 240 px maximum height, 360 px minimum height, and 420 and 720 px minimum width beyond the historical table. Check pixels on both sides when a threshold can change the winning root. Geometry eligibility only narrows the candidate set. During replay verify the actual selected root after priority, expressions and density. For example, override editing depends on both selected parameter and machine capability, and generated plotter guide roots in the CNC package declare an always-false condition. In the ledger, prove inapplicability of such roots from reachable inputs before closing their rows.

### Observed layout selection pilot

The current WebAssembly engine selected the expected Universal Home root in 15 machine-disabled cases spanning printer, unknown and hybrid profiles. The 256×144 and 319×160 rectangles selected two different compact roots. At 320×160 and on the 360 px round display, printer and hybrid selected their respective adaptive roots, while unknown selected the base root. At 640×172 the higher-priority short-wide root won in all three profiles.

The probe compared the original YAML to an in-memory copy with distinct root IDs. After restoring the root ID and its derived accessibility label, all rendered nodes matched the original in every pilot case. No diagnostics, machine requests or plugin requests were emitted. This establishes that the probe can distinguish roots sharing the same authored ID on Universal Home. Apply the same frame comparison to each route before treating its marker as valid coverage. The extended harness passed 239 paired renders across six route and argument keys, including both Job review return arguments. The [full replay](programmatic.md#adaptive-layout-selection-across-the-exact-presets) passed all 1,971 route and argument keys belonging to the 1,498 authored routes with alternates. The other 593 keys have no alternate declaration. Alias destination navigation, intermediate dimensions and profiles outside these fixtures retain their own coverage requirements.

## CNC Preferences and Running adjustments

### Short rectangular panels between catalogue presets

The current WebAssembly replay repeated all 308 marked-root comparisons for Work coordinates and Machine SD across eleven interface families and fourteen boundary geometries. All 22 source hashes and the engine fingerprint matched the checkout. The selected root in every scene matched the retained boundary replay, including both intermediate short-round roots and the adjoining width and height transitions.

The retained CNC browser frames expose a remaining readback issue at 160 px round. Back, Stop and Choose system are readable, but the Work offsets status line paints “Active work coordinates:” without the active G54 value. The same fixture shows the full value at 240 px. This status is the information the operator needs before changing the coordinate system. The short-round generator abbreviates the heading and chooser caption but preserves the long readback label. Reproduce the active and unknown states with current browser font measurement, then verify the shared short-round status across all eleven consumers.

The shared generator now uses “Active: G54” through “Active: G59” or “Active: unknown” on the short-round root. A parsed comparison of the eleven regenerated screens verified that only the readback wording and text binding changed. The 66-frame browser check covers unknown, G54 and G59 at both round boundaries. The five-target refresh for all eleven screen packs is also in progress.

Work coordinates and Machine SD use the priority-26 root in rectangles 160–240 px tall, including at 319 px wide. The priority-25 root wins on round displays 160–240 px in diameter, outside the 20 exact presets. With the current engine and all 22 source digests verified, 308 marked-root comparisons passed at 14 sizes, including 159/160 and 240/241 px height transitions. The short-round footer and caption repair passed [browser and pack verification](short-round-layouts.md). In addition, both workflows passed 33 current machine-simulated interactions each at 320×160, 360×172 and 419×240 across the eleven packages. The sub-320 px interaction replay reproduced two defects on Universal at 319×160. Work coordinates clips G59 to 4 px of its 28 px height. Machine SD clips Review selected job after selecting a file. Both occurred in the old priority-25 rectangular selection. The generator now selects the existing short rectangular layout throughout the 160–240 px height band, with the original priority-25 root available for round layouts. All 22 regenerated route sources differed only in that selection predicate, and the package and interface manifests compared equal. Replays passed for both workflows across all eleven packages at 256×160, 280×160, 319×160, 319×240, and 320×160, for 110 journeys including simulated G59 selection, file selection and Review, and caller focus restoration. A current Chromium capture found that Refresh files and Review job wrapped in Machine SD at 256 and 280 px on all eleven packages. The shared author now uses visible Refresh and Review captions and retains the descriptive accessibility labels. The final Chromium replay passed all 110 frames with zero caption findings and matching source digests, including the selected-job state and all six work-coordinate choices. The two workflows still pass 110 simulated journeys. After the caption change, refreshed evidence includes 440 exact-preset frames and 528 controller-state frames for the 22 affected routes, with matching source digests. Source and artifact readback verified 110 screen packs across those routes and five targets. Work coordinates uses board and adaptive build receipts `fedd7c70f90f41c6a1a2c39c5ce83c0a` and `adb06de6d982447dbfbb7af22072bb72`. The final Machine SD sources use build receipt `8adf4660a5f8445187c8ece5295b66b0`. Physical input remains open.

The current Chromium renderer checked 110 frames across both routes and all eleven packages at 319×160, 320×159, 320×160, 320×240 and 320×241. Within the new boundary, each Machine SD frame exposes Refresh, Select and Review with a complete file row. Each Work coordinates frame exposes all six shortcuts and Set G54 origin. At 320×160, 360×172 and 419×240, 33 simulated Machine SD journeys checked partial results, file selection, review, focus and draft restoration, and disconnect. Another 33 Work coordinates journeys checked simulated G59 selection, suppression of the already-active action and focus restoration after opening Set G54 origin.

Native frame-dump build receipt `ccb218aaaf574f3fa7e63dab9783417a` rendered both routes in Blueprint at 318/319/320×240 and 360×158/159/160. All 12 captures completed with zero failed reads or missing assets. Reproduce with `frame_dump --run examples/interface-sets/cnc ROUTE.yaml OUTPUT WIDTH HEIGHT --theme themes/blueprint-dark.yaml`.

- Preferences initially shows all four preset links at widths 318–319 and heights 158–159. At 320×240 and 360×160 the default root consumes more vertical space for its heading, advisory, and footer. The preset links are below the initial viewport.
- Running adjustments shows both links across the tested width boundary. At 360×160 the default root initially shows Adjust feed % while the second link is below the viewport.
- Confirming wheel and focus reachability at the boundaries remains open. These are native-renderer observations.

A three-detent wheel replay in the body exposed all four preset labels at 320×240 and 360×160 and exposed both Running adjustments links across the two captured states. The preset buttons at 360×160 still meet the lower clip in that wheel position. Full-button reveal by focus remains open.

## Exact-size initial frames

The native frame-dump executable from qualification receipt `ccb218aaaf574f3fa7e63dab9783417a` loaded the current authored YAML at 600×450, 800×480, 640×172 and 172×640. All 20 output dimensions and asset counters matched and every frame was inspected at native scale. The CNC routes used Blueprint Dark. The printer demo used Material Dark.

- [CNC About](../cnc/about.md), [Preferences](../cnc/preferences.md), [Connection](../cnc/connection.md) and [Tune](../cnc/tune.md).
- [Printer demo Wi-Fi](../demo/wifi.md).

The portrait long-bar width selects the single-line compact heading even at 640 px height. About, Preferences and Tune reproduced ellipsis there. See the [compact-width title repair](../host/portrait-title-fit.md) for the measured layout pilot. The 640×172 initial frames depend on continuous scrolling for content below the footer boundary. Focused, wheel and alternate states need their own captures.

## Focus at the short landscape boundary

See [retained evidence](geometry-boundaries.archive.md#focus-at-the-short-landscape-boundary).

### Native spacing pilot

See [retained evidence](geometry-boundaries.archive.md#native-spacing-pilot).

### Applied shared spacing

See [retained evidence](geometry-boundaries.archive.md#applied-shared-spacing).

### Long-bar demo navigation pilot

See [retained evidence](geometry-boundaries.archive.md#long-bar-demo-navigation-pilot).

### Full authored engine geometry baseline

See [retained evidence](geometry-boundaries.archive.md#full-authored-engine-geometry-baseline).

### Compact browser capture reconciliation

See [retained evidence](geometry-boundaries.archive.md#compact-browser-capture-reconciliation).

### Home screen visual dispositions

See [retained evidence](geometry-boundaries.archive.md#home-screen-visual-dispositions).

### Round browser source reconciliation

See [retained evidence](geometry-boundaries.archive.md#round-browser-source-reconciliation).

### Absolute move footer

See [retained evidence](geometry-boundaries.archive.md#absolute-move-footer).

### Compact caption and focus checks

See [retained evidence](geometry-boundaries.archive.md#compact-caption-and-focus-checks).

### Alternate round layout modes

See [retained evidence](geometry-boundaries.archive.md#alternate-round-layout-modes).

### Focus contrast on accent-filled controls

See [retained evidence](geometry-boundaries.archive.md#focus-contrast-on-accent-filled-controls).

### Back on compact Ethernet and Pi Login

See [retained evidence](geometry-boundaries.archive.md#back-on-compact-ethernet-and-pi-login).

### Retained focus after resize

See [retained evidence](geometry-boundaries.archive.md#retained-focus-after-resize).

## Current authored adaptive reconciliation

A fresh source census found 2,091 authored routes and 51,280 route, argument and preset combinations across twenty exact viewports. Of the 1,498 authored sources with adaptive roots, 1,971 distinct route and argument combinations have candidate records. Static viewport eligibility agrees with the prior inventory on all twenty presets. The 6,129 alternate declarations include 1,079 literal-false guards and 5,028 alternates potentially selected at a named preset.

Comparing current source digests with prior winner records identified 77 changed cases and 1,894 unchanged cases. The changed cases are the revised Job and Motion sources. This is a source reconciliation. Measured selection still needs a current-engine replay, including the 77 changed cases and an engine-equivalence check before reusing prior results.

The 77 changed Job and Motion cases passed 3,640 viewport and synthetic-profile comparisons. The replay checked each selected root against its static candidates and compared its rendered nodes with the unmodified source. Current source digests matched all 77 records. The engine is the qualified revision preceding the Recovery guidance request-lifetime fix. Selection equivalence across the two engine revisions remains open.

The same 77 current sources passed the expanded controller-state replay over all twenty named presets. The 9,240 frames covered connecting, partial observations, running, alarm, disconnected and error states. The results reconcile to all 120 expected preset and state combinations for each source and reported zero diagnostics, execution issues or visible enabled consequential actions during connecting, disconnect or error. This check uses the qualified engine revision preceding the Recovery guidance request-lifetime fix.

The Work offsets catalogue refresh reproduced all 22 named compact and round browser images byte-for-byte. The final change is confined to the alternate root that cannot win at either named capture geometry. The catalogue records the eleven final source hashes and retained identical image hashes.

The final short-round browser sweep passed 66 current-source frames with exact engine and image hashes. Active unknown, G54 and G59 fit above Choose system at both 160 and 240 px across all eleven interface families. Back and Stop were fully visible. Visual inspection of the 160 px CNC unknown and G59 frames confirmed that the readback and chooser remain legible above the fixed footer.

The final boundary replay matched all 22 source hashes and repeated all 308 selections with identical results on the current engine. All 55 rebuilt packs matched their final source and receipt hashes across five targets (ni-build receipt `d4a4d431c81c4222813017d4ae3c427e`).

The CNC Machine SD rotary pilot found a separate readback issue at 160 px round. With a partial listing and a selected path, the 16 px filename line has 9.125 px visible at entry and 8.125 px visible when Review receives focus. At 240 px the line stays fully visible. An in-memory candidate put the existing exact path directly above a shorter Review caption and kept both fully visible at entry and on focus at both diameters. Before applying the change to the shared author, check long paths, partial and stale listing visibility, and return focus. The candidate has no production source or pack qualification yet.

The shared author now uses the existing exact path directly above Review in the short-round layout and retains the listing status above it. Parsed regeneration reconciled all eleven Machine SD documents to that change alone. The catalogue and all eleven package manifests matched byte for byte. Browser paint and five-target pack qualification remain open.

The current WebAssembly rotary replay passed 66 combinations across eleven families, two diameters and three listing states. Complete and partial listings exposed the exact path at entry and when Review received focus. Review opened the job review route and Back restored the caller and Review focus. A disconnected listing showed the stale-list text and suppressed Review. The simulated controller supplied the selected path directly, so this check covers readback and navigation without exercising the selection request or the Job review draft.

A separate current-source journey replay passed 44 connected cases across the same families and diameters. Highlighting issued no request, Select issued one request for the exact path, the simulated acknowledgement and controller snapshot exposed Review, and Job review received the matching path and returned focus to Review. The 22 disconnected checks suppressed Review. Approaching Review from the file list left the selected-path row outside the visible area at 160 px in all 22 connected cases, while the path was fully visible at 240 px. Keep that focus-direction issue open.

Headless Chromium produced 66 current-source frames with matching image hashes. Short and long selected paths were fully painted at entry at both diameters. All 22 long paths wrapped without losing a character, confirmed by comparing the painted text after removing only renderer-inserted line breaks. The initial 160 px clip shows only part of Review, with Back and Stop fully visible. Rotary focus fully reveals Review. Partial and stale listing messages were fully visible at entry. The 160 px CNC long-path capture was also inspected visually.

The final Machine SD screen-pack build returned all 55 expected packs across eleven interface families and five targets. Receipt `63265ea8e90d446da1369f688c7c45fb` passed. The returned file digests, embedded integrity hashes, source digests and target identifiers matched.

An in-memory fixed-preview prototype kept the selected path preview, focused Review, Back and Stop fully exposed in all 44 connected simulated journeys. It hid the preview and Review in all 22 disconnected checks. Chromium captures exposed the tradeoff at 160 px: duplicating the path below the scroll area paints the path twice and leaves only a thin list window. Moving the path into the fixed preview avoids the duplicate but still crowds the scroll window and caps the exact readback at two lines. Neither candidate was promoted. The focus-direction issue needs a solution that reveals the contextual path with Review when both fit and preserves continuous scrolling for longer paths.

A second in-memory prototype stretched Review beside the path in the scrolling list so the two share a reveal height. All 44 connected simulated journeys kept both bounds visible on return, but Chromium's actual font wrapped the long path to four lines in the 160 px CNC layout. Only 44.53 of 57.59 px were visible at entry, and the final filename characters were clipped. Keep the full-width path above Review. The simulated text measurement alone cannot qualify a focus reveal design.

The browser catalogue reproduced all 22 named compact and round Machine SD captures byte for byte after the short-round change. The capture source and resolved route matched the checkout in all eleven families. Updated the authored and resolved digests for those eleven catalogue rows and retained the identical image hashes. A full catalogue hash scan immediately before the refresh found these were the only changed sources among 2,569 cases across 2,091 source documents.

The CNC Machine SD browser mode pilot captured 48 current-source frames with matching image hashes. Exact chord and Safe square each ran both connected listing fixtures at 160 and 240 px in all four shipped themes. The filename fit in all sixteen chord frames and all eight Safe square frames at 240 px. All eight 160 px Safe square frames clipped the last part of the filename at entry. Four Corner or Fractal float depths ran the same fixtures and diameters under Blueprint Dark. All sixteen filenames fit, but at 160 px the first Corner floats mode wrapped the Back and Stop captions in both frames. Visually inspected the Light Safe square and Blueprint Dark Corner floats long-path captures to confirm both findings. The selected path uses the foreground and background tokens, which measure 14.43:1 or higher in all four themes. Open repair and interaction checks remain for the two affected 160 px modes and their consumers.

Increasing the bottom inset made the Corner floats footer labels fit, but tightened the scroll window enough to clip the long path in that mode. Explicit single-line centered captions kept the original geometry and resolved the wrapping in a six-frame CNC pilot across Exact chord, Corner floats ×1 and Safe square at 160 px. Promoted that narrower change in the shared author and verified that all eleven generated documents differ only in the two short-round footer captions. All 22 named compact and round browser captures reproduced byte for byte, and the catalogue now records the current source digests. The 160 px Safe square path and reverse focus direction remain open. Five-target pack verification is running.

The final Corner floats ×1 Chromium sweep verified 44 frames at 160 and 240 px with two listing states across all eleven interface families. The first browser process closed during capture. The retry kept seven verified cases and captured the other 37. The combined records matched all current source and image digests. Back and Stop both remained fully visible with single-line captions in every frame.

The final footer build returned all 55 Machine SD packs across five targets. Build receipt `23e04f19cfec4eb6818a2b3e554b2004` passed, and the returned files, embedded source digests and pack integrity hashes verified against the checkout.

A subsequent spacing change in the short-round Machine SD root reduces the bottom inset, row gaps and minimum header height. The six-frame 160 px Chromium pilot kept the full path and fixed footer visible in Safe square, Exact chord and Corner floats ×1. The 43.20 px long-path row in Safe square now fits at entry, compared with 30.14 px visible previously. Regeneration changed only those four spacing properties across all eleven interface families. The broader two-mode browser and simulated journey checks are underway. Review can still require scrolling, and the reverse-focus readback issue remains open.

The two-mode simulated journey passed all 132 cases with current source digests. The 88 connected cases selected the exact path, opened Job review and returned to Review focus. The 44 disconnected cases suppressed Review. Reverse-focus path visibility still failed in all 160 px cases and in the 240 px Safe square cases. All 22 named compact and round browser captures reproduced byte for byte and the case ledger carries the new source digests.

The final spacing change preserved all 308 marked-root selections across the 22 source files and fourteen intermediate sizes. A 12-frame CNC Chromium measurement checked whether the filename and Review can be revealed together under real font metrics. Both fit in ten cases. At 160 px, the long path and Review need 75.20 px together, while Safe square offers 56.34 px and Corner floats ×1 offers 67.53 px. The shared focus code currently uses only the target button bounds. A contextual reveal should use the combined bounds only when the scroll window can contain them and preserve the ordinary button reveal and continuous reading for larger paths.

The spacing revision passed the 88-frame Chromium sweep over eleven families, two diameters, two round modes and two connected listing states. Every selected filename and both fixed footer controls fit at entry, and source and image digests matched.

The shared engine now has source support for an opt-in focus context on a button. Machine SD's generator uses the selected path as Review's context on the short-round layout. Native qualification includes fitting, oversized and missing context cases. The native and WebAssembly build is running. Generated screen promotion, current-engine interaction checks and pack verification must follow before closing the focus finding.

All eleven screen documents have been regenerated with the focus-context reference. The 22 named browser captures reproduced byte for byte and the case ledger carries the updated source digests. The first engine build stopped before compilation because its source snapshot failed verification. An isolated retry and the 55-pack build are running. The interaction fixture reproduced the original bug on the old engine at 160 px in Corner floats ×1: a fitting readback left only 4 px visible after returning to Review. Use the same fixture after the rebuilt engine is available to check fitting, oversized and disconnected paths.

The current exact-preset candidate census recovered 1,498 adaptive sources and 1,976 route and argument combinations from the 2,091-source catalogue. Compared with the candidate table used by the running replay, 250 current sources had 266 changed preset candidate lists, affecting 294 route and argument cases. One example is CNC Alarm review at 640×172: the retained table allowed only the base, while the current source declares the priority-26 short rectangle. The five CNC cases that first showed candidate mismatches passed 100 comparisons against the regenerated table. A targeted replay of the 294 cases is running. Reconcile results by current source digest and candidate-list equality before reusing the wider replay.

The targeted replay completed all 294 cases and 5,880 comparisons successfully. Every case matched its current source digest and contained results for all twenty exact presets. The recorded WebAssembly digest matches the checkout. The other 1,682 keys still need reconciliation against the wider replay.

The separate Machine SD pack build passed. Its receipt `1dffd7cd169b4a368b0448b2424faa37` covers 55 packs for eleven interface families across adaptive, round 360, and the 172×640, 600×450 and 800×480 rectangular targets. All returned artifact hashes, embedded source digests and payload integrity hashes matched. Each adaptive pack includes Review's selected-path focus reference. The shared-engine build and the focused interaction replay remain separate verification steps.

The replacement shared engine passed native scene-cache tests, the WebAssembly control suite and the cross-language runtime trace. Build receipt `37de0142c4b4458ea30e4deac8e25678` matched all three returned artifact digests and the current engine source fingerprint. All 176 simulated Machine SD journeys passed across eleven interface families, two short-round diameters, two round modes and four controller states. Fitting filenames remained visible when Review regained focus, long filenames fell back to revealing Review alone, and disconnected cases suppressed Review. The replay measures the scroller's actual reveal window, which reserves six pixels at each end for scroll markers. Chromium confirmation with real font metrics remains open.

The wider exact-preset replay completed 1,976 cases. Its 294 reported error keys exactly match the targeted replay that passed after replacement of the stale candidate lists. Together the results cover all twenty presets for each case. The checkout comparison found 51 route and argument keys with later source changes. Those keys still need current-source replay, and the supplemental state results are accounted for separately from the twenty-preset baseline.

The focused refresh passed 3,900 comparisons for all 51 source-changed case keys on the rebuilt engine. Combining that refresh with the retained replay and the 294 corrected candidate cases reconciles 1,976 unique route and argument keys across 1,498 authored sources. Every row matched its current source digest and had a result at each of the twenty exact presets, for 39,520 baseline comparisons. The combined evidence also contains 90,995 supplemental state comparisons. Their applicability is recorded by the individual rows. The engine change only adds opted-in focus reveal on input, so it leaves the initial layout selection tested by the reused rows unaffected.

Chromium verified 264 Machine SD cases with the rebuilt engine and real font metrics. The matrix covered all eleven interface families at 160 and 240 px in Exact chord, Safe square and Corner floats ×1. Moving rotary focus back to Review revealed the selected filename in all 88 fitting cases. Review stayed fully visible in all 110 cases where both could not fit. Review was unavailable in all 66 disconnected cases. Every case matched its current source digest and the browser build receipt `e9aecd20bf0a4edfaebd36315d930328` matched all five returned artifacts. This closes the short-round filename and Review reveal finding in the shared engine and Chromium capture. Physical display and encoder acceptance are tracked separately.

### Bed and calibration recovery at the short-height transition

A Chromium replay with the current packaged engine and no reported bed or probe reproduced the fully hidden Available tools link on CNC at 360×160, 640×160 and 640×172. At 360×159 the existing micro layout already showed the link.

The generator now gives the unavailable branch a compact rectangular root at heights 160–240 and puts Available tools before the explanatory notes. This affects CNC, laser, lathe, plotter and the three Universal families. The other four families do not have this unavailable branch. An isolated before/after generator comparison found exactly seven changed sources, each with a single added fallback variant. The existing available roots and micro layout were preserved.

Chromium passed all 28 current-source checks across the seven families at 360×159, 360×160, 640×160 and 640×172. The accessible recovery control was unique, enabled and unclipped in every frame. Its height was 18 px on the existing micro root and 28 px on the new short root. This checks initial visibility and accessibility tree exposure. Activation, return focus and physical touch remain separate.

All 35 replacement packs compiled remotely in dispatcher receipt `23f2b99681ec4797abe0e758aa2bb6db` with verified cleanup. Readback matched the current seven source hashes, artifact and payload checksums, and route and target identities across the adaptive target and four panel layouts. The compact and round browser catalogue rows were refreshed with 14 Chromium captures. The source and image digests, viewport dimensions and assigned themes matched on readback.

The current packaged engine passed 126 recovery journeys across seven families, six viewports and touch, two-button and encoder input. The original Bed and calibration instance opened Available tools with no machine request. Back returned to that same instance, and focused input returned to the exact Available tools control. The synthetic runtime used deterministic measurements. Physical input remains open.

### Bed and calibration profile changes

A same-instance synthetic replay found that the newer short fallback could win variant selection after a printer profile became available at 640×172. It also exposed the same generic unavailable message when disconnected, waiting for the profile or handling a failed read. The short fallback now explicitly requires that the calibration condition be false. The Universal families distinguish disconnected, loading, read failure and a ready non-printer profile. If the read fails, Machine configuration takes the place of Available tools and opens the existing diagnostics route. The fixed non-printer families explain that calibration is unavailable in the selected interface.

All 72 observations passed across the three Universal families and four viewports, including reconnect with a valid printer profile and a second disconnect while the same screen instance was open. At all twelve family and viewport combinations the failure action opened Machine configuration and Back restored its focus. The current sources also passed all 126 Available tools return journeys across seven families, six viewports and touch, two-button and encoder input. No navigation emitted a machine request. Physical input remains open.

The amended variants produced 35 replacement packs across the adaptive target and four panel layouts in receipt `70b1ac41587b428dbcbb9f77ff3dd61b`. Remote cleanup, artifact and payload checksums, target and screen identifiers, and current YAML source digests all matched. The seven compact and round catalogue pairs were refreshed against the current packaged engine. Two Chromium sessions closed during capture. The retained seven verified frames and seven fresh isolated frames reconcile the full set of 14.

The current-source census accounts for the 225 remaining declarations. Of these, 203 require geometries outside the named presets and 22 lose to unconditional higher-priority variants on the named presets. The existing replay matches the current engine and source bytes for 72 declarations, including all 22 named-preset priority cases. A shared-engine refresh covers the other 153 and checks the older priority-32 unavailable variants at wider-than-240 px round geometries, where the compact recovery variants cease to apply.

The refresh passed 882 marked-root comparisons for 153 declarations. Combining those results with 72 exact-source and exact-engine matches accounts for all 225 declarations. The refresh observed the higher-priority compact recovery roots on square panels and the earlier fallback at 241 × 240 and 319 × 240. It also checked the adjacent maximum width and height. This establishes selection and scene equivalence during the probe; painted appearance and input remain separate evidence.

The wider-round Chromium attempt reached target compilation and returned `target_invalid`: compiled round targets require equal width and height. The unequal-width engine witnesses are synthetic geometry checks, outside the compiled target set. On valid square round targets, 63 of the 90 older priority-32 fallback declarations are covered by an always-applicable higher-priority fallback. The other 27 have complementary higher-priority availability guards that cover the same valid 160–240 px range. These 90 declarations therefore have no separately selectable compiled round case. The rendered evidence for the selected compact roots remains in the short-round recovery ledger.

The [compact round paint review](motion-status-initial-dispositions.md#g54-origin-confirmation-on-the-smallest-round-panel) matches current source and engine digests for 660 cases across 33 square-round declarations. It checks full headings and footer labels in six layout modes and both end diameters. The three route groups are Zero origin confirmation, Controller and Tools. A separate available-profile review found 30 compact round declarations on nine machine-operation routes. Eighteen retained declarations still have the same selected variant and document metadata as the 216 verified Chromium checks. Later edits to their unavailable branches account for the different file digests. The other twelve declarations passed 144 current-source Chromium checks across Chuck and stock, Turning reference and Turning datum in four families. Together the 360 checks cover available-profile heading and footer paint for these 30 declarations at both end diameters and across all six modes.

The ninety square-round fallback consumers share twelve exact sets of the selected compact roots, document bindings and package theme bytes. All 27 higher-priority square-round competitors require a machine capability absent in the unavailable fixtures. The grouped Chromium replay is checking the twelve source representatives in each applicable unavailable state. Navigation coverage is recorded separately in the recovery ledger.

The browser and desktop hosts use the same display presets and expose only a square round viewport. The compiled target validator also requires equal round dimensions. The prior 90 fallback declarations remain in source for compatibility with direct-engine callers; their synthetic unequal-dimension witnesses are excluded from bundled host paint coverage. The updated named-preset replay retains 864 exact-source cases and 228 cases whose only source changes are the excluded short-round recovery variants. It refreshes 887 changed cases and adds four newly explicit argument cases.

### Drawing setup recovery at 160 px

The grouped Chromium replay retained 640 results across twelve equivalent source and theme groups, including 64 matching pilot records. Its 32 reported failures all involved Drawing setup on Universal Small and Universal Large with a ready profile lacking plotter support. The verifier expected “Not supported” while both current source bindings specify “Missing from profile.” A four-case replay with the correct reason showed that the reason is readable in chord and Safe square. Chord passed for both packages. Safe square still clipped the Tools action in both packages at 160 px. In those two renders the 28 px Tools button started at y=96.03 px and the Back and Stop footer started at y=105.58 px. Correct the verifier expectation and repair this overlap before accepting the two routes.

The generator now uses “No plotter” for the ready-without-plotter case in the compact round Drawing setup recovery layouts. Structural comparison found this binding value was the only change in six round variants across Universal, Universal Small and Universal Large. All four targeted Chromium renders passed their geometry assertions at 160 px. In Safe square, Tools now ends 1.94 px above the footer in both reproduced consumers. The forked pilot retained the parent matrix’s 640-case exit check and exited 1 despite reporting four results and zero findings; correct its expected count for subsequent replays. The wider geometry sweep and package qualification are open.

The named-preset catalogue replay verified all six current Drawing setup captures at 256×144 rectangular and 360×360 round. All PNG digests matched their prior entries, and all three source and resolved digests in the catalogue now match the repaired files. The compact round overlap is covered separately by the 160 px replay.

The source-matched Chromium sweep passed all 48 ready-without-plotter recovery cases across Universal, Universal Small and Universal Large. It checked all six round layout modes at 160 and 240 px, plus Safe square and Corner floats ×1 at 176 and 177 px. Each case kept “No plotter,” Tools, Back and Stop fully visible. Current source and shared engine digests were verified. Compiled pack and physical acceptance remain separate.

The shared engine passed 48 matching simulated encoder journeys for the same three sources, diameter boundaries and layout modes. With a ready machine profile lacking a plotter, each journey opened Drawing setup, focused and activated Tools, opened the actual extensions route and returned with the same focused Tools action and scene. A second Back restored the original caller frame and focus. No machine, plugin or diagnostic effects were emitted.

The compiled Drawing setup sweep returned all 15 expected packs across the three Universal sources and five targets (ni-build receipt `5ed11eefeee84e5d9695ff02e810f21b`). Verification matched the current source and artifact digests, pack identities, 15 dependency records and 125 links, with verified dispatcher cleanup. The initial monitor had retained the Job workflow artifact list and reported failure despite exit zero. The corrected probe checks the actual 15 Drawing setup artifacts.

Reconciliation by interface, route, simulated controller state, diameter and layout mode yields 656 distinct recovery paint cases. The new sweep supersedes 32 ready-without-plotter findings and adds 16 Universal renders. Of the 656, 560 match current source bytes. The other 96 are retained renders for disconnected, loading and profile-read-failure states in Universal Small and Universal Large. Their binding branches, layout, actions and themes are identical under the structural source comparison. The only modified binding result is the ready-without-plotter branch, covered by the current sweep. All 656 accepted cases expose the reason, recovery action, Back and Stop.

Universal Drawing setup passed 48 additional current-source Chromium cases across the same compact round dimensions and modes. The disconnected and loading states displayed Tools. The profile-read failure displayed Controller. Each case kept its reason, the recovery action, Back and Stop fully visible. The combined recovery census is 704 cases, with 608 matching current source bytes and 96 retained from unchanged binding branches.

### Current integer display classification

The digest-matched census found 9,314 alternate declarations on 1,509 authored sources. Static ordering identifies 5,925 possible candidates at the twenty named presets and 2,299 more at supported integer display geometries between presets. The other declarations include 1,079 literal-false guards and 11 shadowed by earlier applicable declarations. This census uses the compiler's integer dimensions and equal sides for round displays. Its predicate comparison treats distinct expressions as potentially independent, so complementary guards and expressions that reduce to a constant can leave false positives. The live replay tests the selected layouts and their rendered nodes rather than treating static candidates as verified screens.

The first classifier assertion counted the grand total twice. The corrected census completed with no source drift or errors and supplied 1,978 route and geometry groups containing 2,499 route and argument cases for shared-engine replay.

### Current layouts between named presets

The shared-engine replay checked all 1,978 groups and completed 9,380 scene comparisons with zero failures. The original and root-tagged sources produced identical scene nodes after restoring the root identifier. The replay matched the current engine SHA-256 `c8109e2d75a6eee4ab971cc60b1e46ee5622345595d2a02b9436cdc7a76d419d` and checked the source digest before each replay. It observed 2,209 of the 2,299 candidate declarations. A second check matched the remaining 90 source digests and proved each declaration shadowed throughout its applicable integer geometry cells by higher-priority constant, identical or complementary guards. This accounts for every off-preset candidate in the current census. The replay establishes selected layouts and shared-engine scene equivalence. Chromium paint and input coverage are tracked in the screen and host dispositions.
