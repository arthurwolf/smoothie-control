# Align media — screen design history

**Source:** [media-load.yaml](media-load.yaml) · ID `universal-small-media-load` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c1c11c37ce980be1d24479b4e0117bf772a73c34e845fb06703ad326d6e1429d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Position the plotter media and set its origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (28), `container` (28), `text` (28), `navigate` (21), `back` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Align media`, `Manual alignment · no crop-mark sensor control`, `Drawing coordinates unavailable`, `Registration not configured`, `Motion`, `Work origin`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Drawing preparation > [Media] Align media
- Machine dashboard > [Files] Files > [Review] Review job > [Media setup] Media setup > [Align media] Align media

Outgoing authored navigation targets (sample): `motion.yaml`, `work-offset.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [media.md](media.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1095/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2824/−288).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+242/−2543).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+46/−39).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+610/−181).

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

Catalogue case 419. The four samples show manual alignment, Work system unavailable and Registration not configured before the two navigation actions. The 800×480 layout leaves a substantial blank region beneath two centered strips. The 360 version has a two-line limitation and short left-aligned targets, with space below. At 256×144 the manual limitation wraps and crowds the two shallow actions; at 640×172 the two controls fit below three lines in a wide body. Correct work-frame identity is the primary fact, not a sensor procedure. No valid drawing coordinates or registration data are pictured. Neither a joystick nor an axis_pad is a substitute for the existing Motion navigation, and no registration history supports charts. Proposal 1: heading · accept | n7 | For a known integral frame index 1–9, render the existing G54–G59.3 mapping as a foreground Work heading above the axis pair. Retain the Align media title; use a compact role on 256 and 640. | Makes the coordinate reference visible before positioning, without implying it can be changed here. Proposal 2: key_value · accept | n7 | Split the valid-frame expression into equal X and Y work-position pairs on 800/640, stacked or inline to measured width on compact panels. Resolve configured axes exactly as authored, distinguish stale, unmapped and absent values, and preserve each signed value/unit. | Allows a missing Y to be noticed without losing X or confusing machine and work coordinates. Proposal 3: alert · accept | Work system unavailable | Use a small nonclosable warning alert in place of the coordinate group when the frame is unavailable, with concise text such as Work system unavailable. Keep the existing Work origin button as the visible route; do not add a duplicate action. | Promotes the prerequisite without falsely disabling safe navigation. Proposal 4: label · revise | n6, n12 | Use one short mode/status line such as Manual alignment · Registration unavailable where that accurately represents the authored limitation. Retain separate concise crop-mark or configuration status only if it expresses a distinct verified restriction. Use wrapping primitive text for translations that exceed a compact label. No procedural instruction or synthetic detection state. | The proposed ‘no crop-mark control’ describes the interface and repeats the registration limitation. label also does not expose wrap or alignment controls. Proposal 5: panel · revise | n9, n10 | Use a plain filling column for context and actions, with a measured horizontal stack holding equal Motion and Work origin buttons at 800/640. On round/micro use full-width rows with usable minima. Where overflow is genuine use one vertical body viewport, with fixed external exits and no nested scroll. Preserve both original push actions. | A row panel with overflow:scroll scrolls horizontally, not vertically. Short panels already use most of their height; adding multiple lines and a warning without reserving button minima risks losing both actions. Checks/uncertainties: Exercise all nine known integral offsets, boundaries 6/7/9, invalid fractions, stale and absent frame. No prior X/Y reading may survive invalid-frame selection. Validate remapped work_axes independently, including zero and signed values and required units. | Check an unavailable configured Y versus an absent mapping; preserve known X and do not borrow machine_axes. Confirm job-review and drawing-preparation callers restore focus and valid context after navigation. | Compare micro first action and exit clearance, round chords and bar width. Verify touch, keyboard, encoder, joystick and two-button navigation to motion.yaml and work-offset.yaml; neither link itself issues motion or zero. | The source does not substantiate an automatic registration sensor or live registration state. Actual populated path, work-coordinate freshness and dynamic text fit need fixtures.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/media-load.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/media-load.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/media-load.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/media-load.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/media-load.yaml 2 53.6 x 3.8

### Historical comparison or proposal — screen-layout-trials.html #saved2
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved2). Historic evidence; reconcile actual current revision before acting.

Load media: Two tall links had labels at the left edge. Centering the symbols and names leaves the registration status separate.

### Existing Markdown review (recorded at earlier revision) — media-load.md
Source: [media-load.md](../../../docs/research/screen-reviews/universal-small/media-load.md). Historic evidence; reconcile actual current revision before acting.

# Media load Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Round browser initial frame at 360×360 (JPEG `24c18a6091af5fe3b2649e4d5ac419ce6dacd5a4ca8eb19ab4cea1418f20d852`). The heading is shortened. All four instruction steps fit, and Move carriage, Set origin, Back and Stop are visible. This capture predates the shared title and scroll-indicator repairs. ## Browser initial 1280×720 desktop All four ordered instructions and the unsupported registration guidance fit. Move carriage and Set origin are separately readable. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `6af36fb62d4457ac45c5745af3400833947c8593c8e0635575431a9f95c23a75`. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The four setup steps, two manual destinations and disabled crop-mark row fit. The capability explanation is fully visible. No control was activated. JPEG SHA-256 `6c83a97e12521bcff85fe102ceeb4f4c03e474c4f2ef61644f03bb0040cad0cc`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R17 astra-418-5: isolated comparison
Use a common balanced action row at 800 and 640, retain existing compact round and micro column; all original mappings and state unchanged. 3/3 matching static pairs. Intentional unchanged circle; existing both actions visible. Both actions already fit in before; row saves height but visually merges controls and shrinks perceived targets. Keep before unless distinct boundaries and interaction prove an advantage. Row grouping does not gain visibility at this size; introduces an ambiguous combined surface. Retain separate controls pending revision. No production change or workflow approval. Baseline `c1c11c37ce980be1d24479b4e0117bf772a73c34e845fb06703ad326d6e1429d`; draft `2a2211bea007bd054c04dbf655b0a130de57b1f3a3e2f91970ec6e572588aef6`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-418-5).

### 2026-12-25 R18 astra-418-5: separate media controls and read-only actual UI proof
R17 merged-looking wrapper replaced with transparent surface plus 12 logical-pixel gap. Both routes already fit in the original. The new layout uses less height and has distinct hit targets; safe Cross focus/return works. Little visibility gain here. Two visibly distinct equal-width tiles with readable icon/caption, all status text retained. The original already showed both routes; the new layout leaves more spare height. Cross focus/return works. Both before/after on 640×172 and 800×480 completed actual UI Cross traversal (Down/Up vs Right/Left), Enter on n10/n9, Work origin and Motion, Back restored exact n10/n9, and returned Home, with read-only isolated plotter fixture. No commands other than approved observations; no production changes, physical proof or full locale/input approval. Baseline `c1c11c37ce980be1d24479b4e0117bf772a73c34e845fb06703ad326d6e1429d`; draft `35f62f3c6822e10d9a2ae78b19f73e043f20b876adf0ac79eff1d85fee745d5d`. [Paired screenshots, videos and logs](../../../docs/research/astra-visual-pilot-2026-12-24.html#r18-astra-418-5).
