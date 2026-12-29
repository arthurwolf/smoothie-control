# Media setup — screen design history

**Source:** [media.yaml](media.yaml) · ID `plotter-media` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9f1c7958680615c8de29f2a4d869a428fa5fc0fb90758fc808d601debc738054` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of plotter media tasks (loading, pen, overrides, files, origin).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (49), `container` (45), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Media setup`, `Align media`, `Pen setup`, `Inspect drawing origin`, `Select work system`, `Drawing speed`, `Choose plot`, `Back`, `Stop`, `Work system`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Files] Files > [Review] Review job > [Media setup] Media setup

Outgoing authored navigation targets (sample): `media-load.yaml`, `pen.yaml`, `shared/machine-v1/motion/coordinate-systems.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/overrides/without-extruder/override-overview.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job-review.md](job-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1645/−232).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+67/−199).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+61/−61).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+578/−322).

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

Catalogue case 226. Media setup contains six distinct navigation choices. At 800×480 Pen setup alone is centered and taller than Align media, interrupting otherwise consistent scanning. The 360 circle fits all six rows. At 256×144 Inspect drawing… loses the distinguishing origin word, and the 640×172 bar shows Inspect drawing o… despite using a stacked icon. These are caption-fit failures inside actions, not signals that the list should scroll horizontally. Proposal 1: stack · accept | n6–n11 / Inspect drawing origin / Work system | Use equal-height row stacks with equal grow-one, basis-zero peers: 2×3 at 800 and 256, 3×2 on the bar, single-column on round. Align Pen setup consistently with peers and refit its pinned font/icon with the page group. Use visible short labels Inspect origin and Work system on constrained roots, with full accessible names. Identify buttons by their typed targets in each variant; preserve coordinate-systems versus work-offset and override:feed versus file_mode:pick. | Restores the distinguishing words and consistent scan order without hiding a task or adding another menu. If translated pairs cannot fit, prefer a full-width continuous list. Proposal 2: scroll_area · additional | n6–n11 compact fallback | If measured translations or physical key gutters prevent complete short captions in the existing grid, use a labeled vertical fill viewport with nonshrinking full-width rows, no internal button scrollbars and exits outside. Keep the successful round single-column arrangement when it fits. | Preserves the difference between inspecting and selecting a coordinate system when two-column labels cannot remain legible. Checks/uncertainties: Check the actual target per size because n8 denotes different actions in the excerpts. Preserve media-load.yaml, pen.yaml, coordinate-systems.yaml for inspection and work-offset.yaml for selection. | Confirm Drawing speed opens the without-extruder override overview with override:feed; Choose plot opens controller-files with file_mode:pick. Neither is an immediate request. | Compare 2×3 grids at 800 and 256, 3×2 on the bar and all six round entries. Measure the longest translated Inspect origin and Work system with icon, key gutter, insets and focus outline. | Exercise touch center and edge presses, rotary, joystick, keyboard and two-button traversal. Verify Back returns to the original review context and a changed file invalidates the prior Start capture. | The compact node excerpts do not establish whether both coordinate links remain present in every variant, so route equivalence must precede relabeling. A menu_link would add marker width and retain ellipsis; tabs, a drawer or a picker would obscure the already visible independent choices. No new device readings or immediate controls are justified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/media.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/media.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/media.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — media.md
Source: [media.md](../../../docs/research/screen-reviews/plotter/media.md). Historic evidence; reconcile actual current revision before acting.

# Media Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Round browser initial frame at 360×360 (JPEG `59894915dd7d34caeb0206dedc299901d4aaa4f2a0044e764ba920020f5409e4`). Media setup and the visible choices fit; the footer stays visible. This capture predates the shared title and scroll-indicator repairs. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../universal-small/media.md#historical-compact-browser-followup). No control was activated. JPEG SHA-256 `c7f0866aae260492e5566596cb6266f2db307b9dbc1474e796605ca9f0950076`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `1c3d5a9018c6c2519a56c9bc7e735fbdd4fe7d03ec71ef7fec2f4a5ac43d5c0e` for plotter. All five media setup links and both footer actions fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R24 astra-225-1: isolated comparison
Only existing presentation properties: alignment, icon stacking, text role and named font/icon pins. Exact ordered nodes, layouts, events, targets, arguments, bindings, guards, labels and other values unchanged. Not navigation or complete proposal qualification. 3/3 matching static pairs. Pen setup no longer dominates; all six destinations have uniform type/icon scale and are readable, but the original Pen setup was easier to spot. All six icon-caption groups now read consistently as tiles. Inspect drawing origin remains visibly ellipsized in both variants; do not approve this bar without compact label treatment. All six now use centered stacked icon-caption placement, including Pen setup. Full captions fit; existing unequal tile heights remain. No production change or workflow approval. Baseline `9f1c7958680615c8de29f2a4d869a428fa5fc0fb90758fc808d601debc738054`; draft `ada07af83683c6269d54cd092206d7b88e2becdce41a057b072280d744cd55f0`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r24-astra-225-1).
