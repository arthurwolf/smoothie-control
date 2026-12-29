# Drawing preparation — screen design history

**Source:** [drawing-preflight.yaml](drawing-preflight.yaml) · ID `universal-drawing-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a6733f75a5d2813ad039110810481281148b6b801c6901920b745679cb50dd5c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a pen plotter job, covering media, pen, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (40), `text` (16), `back` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Drawing preparation`, `Machine type not detected`, `Detect machine`, `Media`, `Pen`, `Drawing origin`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Drawing`, `Drawing prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Drawing preparation
- Machine dashboard > [Tasks] Choose operation > [Plotting] Drawing preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Drawing preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `media-load.yaml`, `pen.yaml`, `shared/machine-v1/motion/coordinate-systems.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1533/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3137/−746).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+544/−2516).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+52/−36).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−24).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+363/−38).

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

Catalogue case 472. The 800×480 drawing preparation grid already uses four well-balanced, centered stacked icons and labels. Retain it as the comparison baseline. At 360 Choose file has smaller type than Media, Pen and Drawing origin. At 640×172 its folder and caption are left-aligned unlike the other three; 256×144 already fits four compact inline destinations. These are independent links, not ordered checklist steps. The real drawing-origin target is coordinate-systems.yaml, not a command or the work-offset selector; historical wizard/stepper patterns would falsely imply completed preparation. Proposal 1: alert · revise | prepare-machine-unknown / prepare-detect | Use the existing non-ready predicate with a short status-specific message and a single events.action push to discovery.yaml where measured to fit. Keep the existing separate Detect machine button on constrained or long-translation roots if the alert action would shrink. Preserve the original profile gating independently. | The alert supports the action, but the action is below the message and limited to 16 characters. Its expanded button has no guaranteed minimum touch height. Loading and failure should not both read as a failed machine detection. Proposal 2: panel · revise | n6–n9 | Retain the existing roomy grid and author a conditional first row for the plotter-only pair, collapsing the row when both children disappear. Use explicit measured rows for 256 and bar, retain the circle list, and add one continuous overflow region only when status or translated content needs it. | The demonstrated rectangular grids are already viable. A wrapping panel defaults to clipping, and equal growth without measured column widths cannot guarantee a 2×2 layout or a usable two-item fallback. Proposal 3: stack · revise | n9 / Choose file | Set the bar button's own alignment to center and keep its inline icon, measuring the pinned 21/26 pair with the other destinations. Refit round peers using the same eligible text role including Choose file, retaining its full hit box and a destination-specific accessible name. | A stack around n9 does not center the button's internal folder and text, and a pinned caption will not participate in common fitting. Checks/uncertainties: Check ready plotter, hybrid, ready nonplotter and non-ready variants via all three paths, including retained exits after filtering and discovery. | Confirm media-load.yaml, pen.yaml, shared coordinate-systems.yaml and controller-files.yaml with file_mode:pick; preserve the original plotter session/epoch visit write only. | Exercise touch and physical traversal, resize and return. No selection may move axes, operate a pen or start a file. | Only the populated plotter menu is visible. Hidden-row collapse, detection fit, exact font overrides and visit-trigger timing require runtime inspection.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/drawing-preflight.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/drawing-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/drawing-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #drawing-preflight-0-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#drawing-preflight-0-7). Historic evidence; reconcile actual current revision before acting.

Give drawing setup a compact job dashboard: Layout changes · icon stack, text align, text role Drawing preparation is a choice between four peer setup actions, with Back and Stop always available. On Universal Large, place State and Progress beside their live values to recover vertical space for job navigation while keeping the filename on its own full-width line. On the narrow portrait display, use the generous tile height for stacked symbols and larger exits. On the long landscape bar, center the four action groups and enlarge their lettering while retaining the right exit rail. Give the shortest rectangular display clearer separation below the title and above the exits. Preserve the balanced square, normal panel and round layouts. The narrow portrait title lacks a symbol and cannot gain one through presentation edits. Unpictured compact rectangular and round variants remain unverified, particularly round-edge key hints. Check companion frames for rail movement, long job names and populated running states. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #drawing-preflight-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#drawing-preflight-0-3). Historic evidence; reconcile actual current revision before acting.

Give drawing setup a compact job dashboard: Stop · 80 × 28 → 80 × 40 px Drawing preparation is a choice between four peer setup actions, with Back and Stop always available. On Universal Large, place State and Progress beside their live values to recover vertical space for job navigation while keeping the filename on its own full-width line. On the narrow portrait display, use the generous tile height for stacked symbols and larger exits. On the long landscape bar, center the four action groups and enlarge their lettering while retaining the right exit rail. Give the shortest rectangular display clearer separation below the title and above the exits. Preserve the balanced square, normal panel and round layouts. The narrow portrait title lacks a symbol and cannot gain one through presentation edits. Unpictured compact rectangular and round variants remain unverified, particularly round-edge key hints. Check companion frames for rail movement, long job names and populated running states. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #drawing-preflight-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#drawing-preflight-0-4). Historic evidence; reconcile actual current revision before acting.

Give drawing setup a compact job dashboard: Layout changes · gap Drawing preparation is a choice between four peer setup actions, with Back and Stop always available. On Universal Large, place State and Progress beside their live values to recover vertical space for job navigation while keeping the filename on its own full-width line. On the narrow portrait display, use the generous tile height for stacked symbols and larger exits. On the long landscape bar, center the four action groups and enlarge their lettering while retaining the right exit rail. Give the shortest rectangular display clearer separation below the title and above the exits. Preserve the balanced square, normal panel and round layouts. The narrow portrait title lacks a symbol and cannot gain one through presentation edits. Unpictured compact rectangular and round variants remain unverified, particularly round-edge key hints. Check companion frames for rail movement, long job names and populated running states. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — drawing-preflight.md
Source: [drawing-preflight.md](../../../docs/research/screen-reviews/universal/drawing-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Drawing preflight Source is `examples/interface-sets/universal/drawing-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `afe5670539c678b4bdf17c51fc6d319f1c479cf447c7672eb47dbb8b52761f9e`). The title, setup card and Media card fit. The Pen section begins at the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `55707971674bf7a0b79a62c3d0b78b6cab0d4db850ef76c059ee53b4baefeaea`. Historical title repeats. The opening warning and first guidance step fit through the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `bfe5191d77d2ca4d6aa9a9d28794e77a7de10052cd8106671fd8bf9d64908655`. Media, pen and origin inspection cards and all four related actions fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R24 astra-471-3: isolated comparison
Only existing presentation properties: alignment, icon stacking, text role and named font/icon pins. Exact ordered nodes, layouts, events, targets, arguments, bindings, guards, labels and other values unchanged. Not navigation or complete proposal qualification. 3/3 matching static pairs. Choose file now matches the other text and icon scale. Existing column/chord and exits preserved; modest fit-only improvement. Choose file moves toward the peer alignment, but the lower row still does not center both captions as cleanly as the upper row. Full captions visible; partial improvement. Choose file uses common text role and slightly larger icon; original already fit. No geometry or route improvement. No production change or workflow approval. Baseline `a6733f75a5d2813ad039110810481281148b6b801c6901920b745679cb50dd5c`; draft `f7e0f9132564905d866fc9738facfe6e6ec7ffb37a45af31ff03e7eb58e2afb3`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r24-astra-471-3).
