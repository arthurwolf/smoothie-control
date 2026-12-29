# All tasks — screen design history

**Source:** [workspace-guide.yaml](workspace-guide.yaml) · ID `laser-workspace-guide` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0e77f3e49d9c9cf4ca437b3e6fb2a2ae15996daa570bd0598ee71421f5d67bf6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Index of the main task areas (preparation, jobs, health, motion, observations).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (40), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `All tasks`, `Preparation library`, `Job workflow`, `Machine health`, `Motion and coordinates`, `Readings and controls`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Laser workflow > [Settings] Settings and information > [All tasks] All tasks
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [All tasks] All tasks

Outgoing authored navigation targets (sample): `laser-preflight.yaml`, `shared/machine-v1/jobs/workflow.yaml`, `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/coordinate-center-alt.yaml`, `shared/machine-v1/information/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1146/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1563/−550).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+75/−221).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+60/−60).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+47/−57).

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

Catalogue case 140. The 800×480 Laser All tasks page visually groups four unrelated links on one white block and indents Job workflow more than Preparation library, Machine health and Motion and coordinates. Readings and controls has its own surface at the lower scroll edge. The round and micro versions show all five names in compact lists; the bar shows four complete entries and a continuation cue. The final destination is not necessarily clipped permanently. This laser index differs from CNC in both its preparation and coordinate-center targets. Proposal 1: panel · revise | n9–n13 | Use explicit two-child row stacks with measured minimum widths, grow 1 and basis 0 in a plain wide panel, followed by a matching-height full-width fifth row. Keep source order and consistent icon insets/surfaces. Compare a single-column list for the bar when translated names fail. Retain the current compact lists where they fit and refit the pinned 25px/35px peers together. | A wrapping panel does not guarantee a 2+2+1 grid, and the longest captions may not fit a half-width bar tile. Its fill sizing must not suppress vertical overflow. Proposal 2: scroll_area · accept | All tasks list | Keep one labeled continuous vertical viewport when minimum button heights exceed available space. Use a visible overflow cue, with fixed bottom/side navigation. Do not let an individual caption scroll inside a button. | Makes the fifth route reachable at usable size instead of compressing micro rows. Proposal 3: heading · revise | All tasks | Keep the existing title or trial centered h2/h3 only if measured clearance improves. Retain rotated text on the bar. Rename the first destination Laser preparation to match the verified laser-preflight arrival, without altering its push. | The title already names All tasks clearly. heading has fixed level roles, not a configurable compact text role, and cannot reproduce the rotated bar title. Proposal 4: menu_link · additional | n9–n13 on 800×480 | As an alternative to the grid, compare five normal 48px menu_link rows with literal full captions, existing icons and events.activate forwarding the original pushes. Give each row a visible boundary, no current marker state. | A consistent navigation list can fit all five choices without the current false grouping or a new column traversal model. Checks/uncertainties: Verify laser-preflight.yaml, shared jobs/workflow, diagnostics/health, common/coordinate-center-alt and information/overview. Do not substitute the CNC coordinate center. | Check both entry histories, touch boundaries, focused role and marker clearance, wheel and physical traversal, offscreen fifth-row reveal, Back and resize. | Measure all four sizes, long translations and mirrored layouts; no machine requests on this index. | No scrolled end view or comparison of bar label widths is supplied. The improved choice between explicit rows and menu links requires actual measured rendering.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/workspace-guide.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/workspace-guide.yaml 7 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/workspace-guide.yaml 6 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../docs/research/screen-reviews/laser/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

# Workspace guide Source is `examples/interface-sets/laser/workspace-guide.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `15d6b55da403ffdf79afe2ec3f3ccc4d0660243775cc6d60732f32b9b5e64a1d`). The historical title truncates. The operating sequence and first two links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Laser browser replay JPEG SHA-256 `f016fef2a2f927105c9f46790e18607039d9792e1ec6306845e49db6a4517e37`. Opening guidance and both destinations fit. Historical desktop Laser browser replay JPEG SHA-256 `3f86f05a7bc97b314bf3fbecc543674e8758e43be0187b662e10db4144bf6508`. The guidance card and all seven destinations fit above the fixed footer.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B7
Actual synthetic static review at 640×172: Long bar laser workspace has four visible list entries, dedicated right navigation, and a bottom scroll marker. Rotated All tasks label consumes width but is readable. Observation; evaluate discoverability through actual navigation; no definite failure from the still. See docs/research/shift-notes.html#ref-R12-B7.

### 2026-12-25 R14 astra-139-3: isolated comparison
Rename the existing link to its actual arrival title; leave heading and navigation alone. 3/3 matching static pairs. Laser preparation replaces Preparation library and fits; the other four choices remain visible. Existing Home/Stop overlap unchanged. First link remains legible and all five destinations fit in the same space. The more specific link fits, with unchanged lower rows and scroll cue. No production change or workflow approval. Baseline `0e77f3e49d9c9cf4ca437b3e6fb2a2ae15996daa570bd0598ee71421f5d67bf6`; draft `b7b98014b35547c5820252a1bdca28fa5b69cb0b90e54611ae9ef849a63d9ef6`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r14-astra-139-3).

### 2026-12-25 · R25 R25-S14 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 0e77f3e49d9c9cf4ca437b3e6fb2a2ae15996daa570bd0598ee71421f5d67bf6. R25-S14-F3: All tasks with Job workflow; lower reading row near scroll edge.; R25-S14-F8: Back restores Job workflow.. See docs/research/shift-notes.html#ref-R25-S14, exact trace and actual capture. No production change or physical qualification.
