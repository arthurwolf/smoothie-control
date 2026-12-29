# Pen and media — screen design history

**Source:** [pen.yaml](pen.yaml) · ID `plotter-pen` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `075a70ff330fbaf15030eb84794af56e9aaf8bb9d7523bef02f025ebd8bc1b4b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pen setup for a plotter, with tool choice, movement and origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (35), `container` (28), `navigate` (28), `text` (28), `back` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Pen and media`, `Pen assignments not reported.`, `Drawing coordinates unavailable`, `Pen lift not configured`, `Motion`, `Drawing origin`, `Tool numbers`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Prepare] Drawing preparation > [Pen] Pen and media
- Plot workflow > [Files] Files > [Review] Review job > [Pen / origin] Pen and media
- Plot workflow > [Files] Files > [Review] Review job > [Media setup] Media setup > [Pen setup] Pen and media

Outgoing authored navigation targets (sample): `shared/machine-v1/common/motion.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (4, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [job-review.md](job-review.md), [media.md](media.md), [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1270/−178).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+53/−308).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−36).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+614/−172).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 227. The 800×480 Pen and media page shows Pen assignments not reported, Work system unavailable and Pen lift not configured followed by Motion and Drawing origin; Tool numbers is cut at the viewport boundary. All three links fit on 360. At 256×144 Tool numbers is offscreen, and 640×172 exposes only Motion despite ample horizontal space. Preserve the difference between an unreported assignment, an unconfigured lift and missing work coordinates. Proposal 1: label · revise | n6 / n13 | Keep two short independent foreground facts only if the underlying interface limitations are verified. Use a compact stacked group and wrapping primitive text or measured labels. Do not infer a raised pen, a chosen pen number, or an available lift. Place the work-frame readout with its corresponding navigation. | The two limitation messages are static in the supplied source, not live pen-state bindings. The label component lacks a wrapping property and does not make those statements authoritative. Proposal 2: key_value · accept | n7 | Present Work plus the validated active frame and adjacent X/Y pairs using configured work_axes and exact units. Use one work-system-unavailable line when the frame is invalid; distinguish stale versus missing axis readings at point of use. | Makes the drawing frame and coordinates independently readable without substituting machine position. Proposal 3: stack · accept | n9 / n10 / n11 | At 800 and 640 place the compact observations in one column and three equal-growth linked rows in the other, retaining a consistent gap. On the circle retain the three-row layout; on micro use compact inline icon-label peers where the longest label fits. Keep all push targets unchanged. | Reveals Tool numbers earlier and avoids forcing Motion to dominate the bar. Proposal 4: scroll_area · accept | Tool numbers | Use one fill-height scrollable body when observations and links do not fit. Keep exits fixed, provide an overflow cue and reveal focused rows completely. | Preserves access when translated text or live values exceed the compact geometry. Checks/uncertainties: Exercise known G54 through G59.3, malformed and stale frame, mapped X/Y with zero, negative, missing unit or stale values, and a one-axis fixture. Never substitute machine positions. | Measure the wide split's observation and route widths at 800 and 640, full Tool numbers caption on micro and lower-chord clearance on round. Switch to one continuous top-aligned body when groups cannot fit. | Verify Motion opens shared motion.yaml, Drawing origin opens work-offset.yaml and Tool numbers opens tools.yaml. Test zero, one and multiple tool results at destination before assuming useful assignment data. | Check entry from drawing preparation, direct review and Media setup; restore caller selection, focus and scroll after detours and resizing with touch and physical controls. | No assignment list, pen-lift telemetry or supported actuation is supplied. The historical tool listbox assumes a fixed option set and would change navigation; a switch, hold button or dedicated axis control would imply unsupported actions. The third link's offscreen reach and physical layout need a populated interactive fixture.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/pen.yaml 3 69.3 x 4.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/pen.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/pen.yaml 5 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/pen.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s13
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s13). Historic evidence; reconcile actual current revision before acting.

Pen and media: A pen identifies the tool. The missing mapping now names pen lift, leaving motion, origin and tool selection unambiguous.

### Existing Markdown review (recorded at earlier revision) — pen.md
Source: [pen.md](../../../docs/research/screen-reviews/plotter/pen.md). Historic evidence; reconcile actual current revision before acting.

# Pen Source is `examples/interface-sets/plotter/pen.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `26982337ed9a4baa67bf6fc46efdb183bf4edb9d58e9042a12e9158da2e0ef43`). The historical title truncates. The clearance guidance and the first two links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `0c9fae8fd5f28b15ebb03e196feeea6b6bae10d669331a49b1f72fd6f87407b5` for plotter. The preparation note, three manual links, unavailable pen motion row and mapping explanation fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `5a367b8b215ba3443d0d439c151f181d3a9d3352202966b1586e9b4d0ee0bec6` for plotter. The loading guidance and three manual links fit. The unavailable pen motion row begins at the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B10
Actual synthetic static review at 360×360: Round pen/media screen has three explicit unavailable states and all three actions fit; the status text is readable and no unsupported pen action appears. Large bottom void leaves space for context if needed. Keep the unavailable-state wording; test tool-number and drawing-origin navigation on this geometry before changing. See docs/research/shift-notes.html#ref-R12-B10.

### 2026-12-25 · R13 R13-S9 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 075a70ff330fbaf15030eb84794af56e9aaf8bb9d7523bef02f025ebd8bc1b4b. R13-S9-F3: Pen and media states assignments not reported, work system unavailable and pen lift not configured.; R13-S9-F5: Back restores Tool numbers focus.. See docs/research/shift-notes.html#ref-R13-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S3 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 075a70ff330fbaf15030eb84794af56e9aaf8bb9d7523bef02f025ebd8bc1b4b. R21-S3-F3: Pen assignments unreported, Work system unavailable, Pen lift not configured.; R21-S3-F4: Blocked assertion mismatch; actual no-reading display retained.. See docs/research/shift-notes.html#ref-R21-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S8 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 075a70ff330fbaf15030eb84794af56e9aaf8bb9d7523bef02f025ebd8bc1b4b. R21-S8-F3: Pen and media shows unreported and unavailable state.; R21-S8-F4: Unknown modal verified.. See docs/research/shift-notes.html#ref-R21-S8, exact trace and actual capture. No production change or physical qualification.
