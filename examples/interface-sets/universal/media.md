# Media setup — screen design history

**Source:** [media.yaml](media.yaml) · ID `universal-media` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5bcd559be857fe21fda8ecb00c4be6dee9d4a68a31de4b70c05c0a5a15024445` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of plotter media tasks (loading, pen, overrides, files, origin).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (49), `container` (45), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Media setup`, `Align media`, `Pen setup`, `Inspect drawing origin`, `Select work system`, `Drawing speed`, `Choose plot`, `Back`, `Stop`, `Work system`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Files] Files > [Review] Review job > [Media setup] Media setup

Outgoing authored navigation targets (sample): `media-load.yaml`, `pen.yaml`, `shared/machine-v1/motion/coordinate-systems.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `override-overview.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job-review.md](job-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1161/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2858/−398).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+508/−2164).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+61/−61).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+584/−326).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 486. The 800×480 six-link grid has an uneven first row: Pen setup is taller and centered, unlike Align media. On 360 the six full-width rows fit well. At 256×144 Inspect drawing… loses origin; at 640×172 the upper-right label ends Inspect drawing o… despite stacking its icon. Those are internal button truncations, not acceptable scroll cues. The two origin routes have intentionally different effects: inspection opens coordinate-systems, selection opens work-offset. A single combined picker, popup or drawer would obscure that distinction. Proposal 1: panel · revise | n6–n11 | Keep the round list and reserve its exit chord. For rectangles use explicit small-gap stretch rows or measured wrapping widths for 2×3 at 800 and 256, 3×2 at 640, and a balanced four-choice arrangement when the plotter pair disappears. Ensure child surfaces fill the row, not just the parent. Apply themed borders only where surfaces otherwise blend; keep one overflow owner. | Panel wrapping alone does not impose a stable column count or equal row heights. The six versus four visible links change how the 640 grid should be balanced, and the existing 360 surfaces are already distinct. Proposal 2: stack · accept | Inspect drawing origin / Select work system | Use equal growing row peers with a common inset and alignment. Author compact captions Inspect origin and Work system where necessary, with full accessible names. Normalize icon placement and remeasure the pinned Pen setup sizes against all visible peers. Preserve coordinate-systems versus work-offset pushes and the feed and file_mode:pick arguments. | Keeps the origin inspection distinct from changing systems without an extra popup or ellipsis. Proposal 3: scroll_area · accept | Media setup | Give the body one vertical viewport with overflow indication when the measured grid no longer fits; keep Back/Home/Stop fixed and avoid a second scrolling panel. | Preserves accessible target minima when text grows, with no unnecessary paging. Checks/uncertainties: Compare active, absent and changing plotter flags with the full and compact captions; preserve Align media and Pen setup only for plotter. Check the 256 and 640 work-system node identities by target, not by repeated n8 IDs. | Confirm media-load.yaml and pen.yaml, separate shared coordinate-systems and work-offset pushes, override-overview.yaml with feed, and controller-files.yaml with file_mode:pick. The picker is not a start operation. | Check common fitted type and icon clearance on both themes, mirrored text, hardware key badges and measured adjacent hit areas. Exercise touch, wheel, encoder, arrows, joystick and two buttons through Choose plot and restore scroll after resize. | Return to Review job without substituting its captured file; changed file context must still require renewed review. | The source of the unequal first-row height, actual pin selection on the rendered roots and nonplotter reflow are not demonstrated. No evidence supports adding a drawing-speed control directly to the menu.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/media.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/media.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/media.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #media-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#media-0-0). Historic evidence; reconcile actual current revision before acting.

Keep Choose plot in sight: Now fully in view — Choose plot The final setup action disappears below the square display and is clipped on the large split panel. Tighter spacing and modestly smaller minimum heights give all five actions a chance to fit while retaining scrolling. Taller portrait displays can use their spare height for equal, larger touch targets. On wide panels, let buttons fill their rows and center the icon-label groups so Choose plot reads as the final full-width action. Match the short landscape rows to their buttons to prevent overlap. Keep the round layout and smallest landscape grid unchanged. The narrow portrait title lacks an icon, which cannot be added through presentation fields. Unpictured roots and larger sizes need render verification. Check Universal Large eligibility above 800 × 600 separately from the generator minimum of 600 × 400, and compare companion destinations for rail stability.

### Historical comparison or proposal — astra-screen-design.html #media-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#media-0-2). Historic evidence; reconcile actual current revision before acting.

Keep Choose plot in sight: Pen setup · 380 × 90 → 380 × 104 px The final setup action disappears below the square display and is clipped on the large split panel. Tighter spacing and modestly smaller minimum heights give all five actions a chance to fit while retaining scrolling. Taller portrait displays can use their spare height for equal, larger touch targets. On wide panels, let buttons fill their rows and center the icon-label groups so Choose plot reads as the final full-width action. Match the short landscape rows to their buttons to prevent overlap. Keep the round layout and smallest landscape grid unchanged. The narrow portrait title lacks an icon, which cannot be added through presentation fields. Unpictured roots and larger sizes need render verification. Check Universal Large eligibility above 800 × 600 separately from the generator minimum of 600 × 400, and compare companion destinations for rail stability.

### Historical comparison or proposal — astra-screen-design.html #media-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#media-0-4). Historic evidence; reconcile actual current revision before acting.

Keep Choose plot in sight: Pen setup · 166 × 60 → 166 × 110 px The final setup action disappears below the square display and is clipped on the large split panel. Tighter spacing and modestly smaller minimum heights give all five actions a chance to fit while retaining scrolling. Taller portrait displays can use their spare height for equal, larger touch targets. On wide panels, let buttons fill their rows and center the icon-label groups so Choose plot reads as the final full-width action. Match the short landscape rows to their buttons to prevent overlap. Keep the round layout and smallest landscape grid unchanged. The narrow portrait title lacks an icon, which cannot be added through presentation fields. Unpictured roots and larger sizes need render verification. Check Universal Large eligibility above 800 × 600 separately from the generator minimum of 600 × 400, and compare companion destinations for rail stability.

### Existing Markdown review (recorded at earlier revision) — media.md
Source: [media.md](../../../docs/research/screen-reviews/universal/media.md). Historic evidence; reconcile actual current revision before acting.

# Media Source is `examples/interface-sets/universal/media.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `c78391e8d9893251dec10cac371256bcf894807774178bc07e0f12110bad07d7`). Load sheet / roll, Pen setup and Drawing origin fit. The following link starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `3dd85cc503311f5a9202fd51cd9ed4eba9f16e453245e5a625ff71d614f1acd8`. All five media destinations fit. Historical desktop Universal browser replay JPEG SHA-256 `44a52cd2f74d9222923221b31a72b7ef151afaaa3cf97462870477fad66a80d9`. Five media setup destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R24 astra-485-2: isolated comparison
Only existing presentation properties: alignment, icon stacking, text role and named font/icon pins. Exact ordered nodes, layouts, events, targets, arguments, bindings, guards, labels and other values unchanged. Not navigation or complete proposal qualification. 3/3 matching static pairs. Pen setup no longer dominates; all six destinations have uniform type/icon scale and are readable, but the original Pen setup was easier to spot. All six icon-caption groups now read consistently as tiles. Inspect drawing origin remains visibly ellipsized in both variants; do not approve this bar without compact label treatment. All six now use centered stacked icon-caption placement, including Pen setup. Full captions fit; existing unequal tile heights remain. No production change or workflow approval. Baseline `5bcd559be857fe21fda8ecb00c4be6dee9d4a68a31de4b70c05c0a5a15024445`; draft `28394a871e78d1b2e90eefb68ef1af1895875fbb6e37774c46ddf3d0a84e2952`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r24-astra-485-2).
