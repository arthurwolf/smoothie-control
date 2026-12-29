# Align media — screen design history

**Source:** [media-load.yaml](media-load.yaml) · ID `universal-media-load` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6bd097f39a1e11a9feb0135a49a2557f816afc7d58d0dc731bba146882590a57` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Position the plotter media and set its origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (32), `container` (32), `text` (32), `navigate` (24), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Align media`, `Manual alignment · no crop-mark sensor control`, `Drawing coordinates unavailable`, `Registration not configured`, `Motion`, `Work origin`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Drawing preparation > [Media] Align media
- Machine dashboard > [Files] Files > [Review] Review job > [Media setup] Media setup > [Align media] Align media

Outgoing authored navigation targets (sample): `motion.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [media.md](media.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1095/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2848/−312).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+137/−2253).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+55/−45).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+703/−211).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 485. At 800×480 three equally weighted status lines precede two large links. At 360 the manual-alignment limitation wraps, although there is usable space beneath the links. The 256×144 view fits two relatively short hits; on 640×172 Work origin is below a scroll cue despite available horizontal space. The screenshot does not show a valid active work system. The task needs work-frame and mapped X/Y readings, not fabricated registration coordinates, a probe heatmap or an embedded analog movement control. Proposal 1: key_value · accept | n7 | Retain the integral known work-offset check and G54–G59.3 conversion. Under that frame show X and Y pairs with bound signed values and reported units; use inline peers on wide panels and compact stacked pairs on the circle. Distinguish stale, unmapped and missing observations; retain the existing configured-axis fallback semantics. | Makes frame and coordinate identity scannable without a table or invented precision. Proposal 2: alert · revise | n7 | Use one nonclosable titleless warning in the coordinate region where it fits. Use short foreground wrapping text on 144p or crowded bar roots, distinguishing a stale work_offset from missing/invalid evidence. Show neither X/Y live values nor an implied active frame when validation fails. Keep Motion and Work origin available. | The small alert expands to at least 36 px. Giving it a full strip in addition to two limitations and the compact header may bury both available recovery routes. A missing work frame does not prove motion is prohibited. Proposal 3: label · revise | n6 / n12 | Use concise passive Manual alignment and No crop-mark control wording together, with Registration not configured retained separately under its original resolved conditions. Use primitive wrapping text when necessary. Do not infer a sensor fault, hardware absence or a registration workflow from the fixture. | The source supplies static statements, not a sensor-state binding. A label's internal text does not provide explicit wrapping, and shortening must preserve the difference between lack of sensor control and registration configuration. Proposal 4: stack · accept | n9 / n10 | Use a horizontal stack with equal growing buttons, basis zero and a measured gap at 800×480 and 640×172; use a centered column within the round chord and retain full-width rows at 256×144. Keep both original push actions. | Exposes Work origin on the short bar and uses round-panel space without another menu. Proposal 5: scroll_area · accept | Align media | Use one vertical fill viewport for the body when overflowing, with a visible affordance and no nested same-axis scrolling; leave the existing title and exits outside. | Preserves full text and targets under larger fonts rather than truncating the coordinate context. Checks/uncertainties: Exercise validated indices 1–9, especially 6/7/9, negative and fractional invalid indices, stale reports, mapped axes with absent readings, null map fallback versus incomplete map, zero and long signed values with verified units. | Verify the selected frame remains recognizable during external changes and after detours. Do not substitute machine coordinates for unavailable work coordinates. | Check both callers and separate pushes to motion.yaml and shared work-offset.yaml. Test edge hits, keyboard, rotary, joystick, two-button and touch traversal to Work origin, return scroll/focus, resize and system recovery. | Compare compact rows versus bar side-by-side with long translations and unchanged Stop route; no motion, origin or registration command on this screen. | No valid coordinates or registration-capable profile is pictured. The resolved condition for the static registration statement and actual sensor contract cannot be inferred.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/media-load.yaml 2 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/media-load.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/media-load.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/media-load.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #media-load-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#media-load-0-3). Historic evidence; reconcile actual current revision before acting.

Center the setup steps and bring progress onto one line: Layout changes · icon stack, text align Media loading offers Motion and Work origin while registration is unavailable. Center the registration status beneath the paired tiles, center the round display’s oversized left-aligned actions, and give the narrow portrait display larger exits. Keep short landscape rows inline and preserve their right-hand action rail. On Universal Large, place the progress percentage label beside its live value to reclaim vertical space for navigation, and center the state within its own group. Preserve filename space and scrolling. The generic Media title and missing narrow-screen title symbols need a separate wording and asset review. Verify unpictured compact and round roots, configured registration, long job names, rail movement across destinations, and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #media-load-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#media-load-0-4). Historic evidence; reconcile actual current revision before acting.

Center the setup steps and bring progress onto one line: Stop · 80 × 28 → 80 × 40 px Media loading offers Motion and Work origin while registration is unavailable. Center the registration status beneath the paired tiles, center the round display’s oversized left-aligned actions, and give the narrow portrait display larger exits. Keep short landscape rows inline and preserve their right-hand action rail. On Universal Large, place the progress percentage label beside its live value to reclaim vertical space for navigation, and center the state within its own group. Preserve filename space and scrolling. The generic Media title and missing narrow-screen title symbols need a separate wording and asset review. Verify unpictured compact and round roots, configured registration, long job names, rail movement across destinations, and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #media-load-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#media-load-0-0). Historic evidence; reconcile actual current revision before acting.

Center the setup steps and bring progress onto one line: Layout changes · text align Media loading offers Motion and Work origin while registration is unavailable. Center the registration status beneath the paired tiles, center the round display’s oversized left-aligned actions, and give the narrow portrait display larger exits. Keep short landscape rows inline and preserve their right-hand action rail. On Universal Large, place the progress percentage label beside its live value to reclaim vertical space for navigation, and center the state within its own group. Preserve filename space and scrolling. The generic Media title and missing narrow-screen title symbols need a separate wording and asset review. Verify unpictured compact and round roots, configured registration, long job names, rail movement across destinations, and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — media-load.md
Source: [media-load.md](../../../docs/research/screen-reviews/universal/media-load.md). Historic evidence; reconcile actual current revision before acting.

# Media load Source is `examples/interface-sets/universal/media-load.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `3250392dc8f72e740c32be3124308fd9f4a53aed5ee52ea34e3ff2babc6d300e`). The four loading steps and both links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `62ecd8280681252f3173676bfac209af86993a1cb8081bb9cd2a0b9d01011de6`. The loading instructions, both links and subdued automatic action fit. Historical desktop Universal browser replay JPEG SHA-256 `64344e3d17339b00690e99a8713a3fb27064c30b3e28e2669ee2df59a90b13d6`. Media steps, manual actions and disabled alignment fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-484-3: isolated comparison
Keep both passive facts while shortening the second; Registration not configured and all guards remain. 3/3 matching static pairs. Both wrap to two lines; no row gained. Separate Registration not configured and work-system state remain. Both wrap; no extra action revealed. Short copy fits, but neither version has a geometry issue here; sensor-specific wording is lost, so defer adoption until capability terminology is confirmed. No production change or workflow approval. Baseline `6bd097f39a1e11a9feb0135a49a2557f816afc7d58d0dc731bba146882590a57`; draft `a72e3b900e67728eecb7581a740ad07f07eb71bf945654bf9de55052b042e7ea`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-484-3).

### 2026-12-25 R17 astra-484-4: isolated comparison
Two equal-width action peers in a common row at 800 and 640; preserve exact actions and observations above; leave round column unchanged. 3/3 matching static pairs. Intentional unchanged circle; full-width rows and all statuses remain. Useful improvement: Work origin is now completely visible next to Motion without scrolling. But the wrapper visually merges the two controls; need distinct outlines and actual focus/return test. Equal-width row fits and preserves statuses, but the two controls have merged visually. Reject this specific styling until separation is restored. No production change or workflow approval. Baseline `6bd097f39a1e11a9feb0135a49a2557f816afc7d58d0dc731bba146882590a57`; draft `6f3bf870143ad30f10950c3c11178797bb8e888e8b41281dda515c267407a9f7`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-484-4).

### 2026-12-25 R18 astra-484-4: separate media controls and read-only actual UI proof
R17 merged-looking wrapper replaced with transparent surface plus 12 logical-pixel gap. Both routes now visible without scrolling; original Work origin required scroll/focus reveal. The gap separates the controls and Cross focus/return works. Two visibly distinct equal-width tiles with readable icon/caption, all status text retained. The original already showed both routes; the new layout leaves more spare height. Cross focus/return works. Both before/after on 640×172 and 800×480 completed actual UI Cross traversal (Down/Up vs Right/Left), Enter on n10/n9, Work origin and Motion, Back restored exact n10/n9, and returned Home, with read-only isolated plotter fixture. No commands other than approved observations; no production changes, physical proof or full locale/input approval. Baseline `6bd097f39a1e11a9feb0135a49a2557f816afc7d58d0dc731bba146882590a57`; draft `a2bd4856c295aedaaa5c04e0441bc81eff2412da08b431eab6eec98bb5153d5a`. [Paired screenshots, videos and logs](../../../docs/research/astra-visual-pilot-2026-12-24.html#r18-astra-484-4).
