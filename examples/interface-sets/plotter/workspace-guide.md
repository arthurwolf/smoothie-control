# All tasks — screen design history

**Source:** [workspace-guide.yaml](workspace-guide.yaml) · ID `plotter-workspace-guide` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `049dd9ae17023834f416594bcfc580a6b6920a7ded4c7ce79bd3902916ae500c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Index of the main task areas (preparation, jobs, health, motion, observations).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (40), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `All tasks`, `Preparation library`, `Job workflow`, `Machine health`, `Motion and coordinates`, `Readings and controls`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Plot workflow > [Settings] Settings and information > [All tasks] All tasks
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All tasks] All tasks

Outgoing authored navigation targets (sample): `drawing-preflight.yaml`, `shared/machine-v1/jobs/workflow.yaml`, `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/coordinate-center-alt.yaml`, `shared/machine-v1/information/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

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

Catalogue case 234. Plotter All tasks shows four entries on one surface and Readings and controls on a separate row at the 800×480 scroll edge. Job workflow is noticeably indented. The 360 and 256×144 views show all five, though the micro targets are shallow. The 640×172 bar shows four and an overflow mark. This is a five-way launcher with stable push destinations, not a persistent workspace selector. Proposal 1: menu_link · revise | n9–n13 | Trial normal menu_link only on roomy measured roots with an appropriate visible themed background or boundary. Preserve each original events.activate push and align all leading edges. Prefer ordinary fitted buttons on compact, round and narrow bar cells. Name n9 Drawing preparation after verifying the local destination, not the printer preflight name. | menu_link is fixed at 48 px with a 24 px icon, two gaps, side padding, trailing marker and nonwrapping ellipsis. Five rows will not fit 144p or the bar vertically, and its transparent normal surface can retain the current ambiguity. Proposal 2: stack · revise | n9–n13 | Use five directly growing, equal-height button rows at 800 where the measured body fits; otherwise compare measured menu-link heights. On 640 trial two paired rows followed by a peer-height Readings and controls route, falling back to a continuous list if Motion and coordinates cannot fit. Preserve the existing single-column round and micro order. | A growing wrapper around a fixed-height menu_link does not necessarily enlarge its hit area. Five single-column rows are unnecessarily restrictive on the short bar. Proposal 3: scroll_area · accept | n9–n13 | Put overflowing rows in one vertical fill viewport with an accessible name and overflow affordance; keep the title and exits outside. Preserve list position by destination. | Retains access to Readings and controls on the short bar without paging. Checks/uncertainties: Confirm drawing-preflight.yaml, shared jobs/workflow.yaml, diagnostics/health.yaml, common/coordinate-center-alt.yaml and information/overview.yaml independently. Preserve both entry histories and original lack of arguments. | Measure all five hit rectangles and captions, especially the fifth row at 800 and long bar labels. Verify both themes and physical hints. | Exercise swipe, wheel, encoder, joystick, keyboard and two-button traversal to the last route, activation, return and resizing with retained focus/scroll. Shell controls must remain reachable. | No task navigation may issue a machine command. | No translated or active-focus render is supplied. A navigation_rail or bottom_nav would maintain unrelated selection state, and an accordion or carousel would hide a small existing set of independent tasks.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/workspace-guide.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/workspace-guide.yaml 7 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/workspace-guide.yaml 6 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../docs/research/screen-reviews/plotter/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

# Workspace guide Historical round browser first frame at 360×360 with the synthetic profile (JPEG `90882df70d31b9c14e7066149f5c7456e8543d6984064053ad5730f602543f6e`). Preparation library and Job lifecycle fit below the readable introduction. The historical title ends after Workspace and further destinations continue beyond the scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `848d70118318f2029e2de96b909814c64be548789eba8c83eac1cec7dc14ee90` for plotter. The introduction, five guide links, Plot Reference and Output Reference fit above Back and Stop. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `ba473b0c2045935ab65b2b03d8a965097ed5a0e1fdfc69f7e77318abe201632a` for plotter. Opening guidance, Preparation library and Job lifecycle are visible above the scroll cue and footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R20 R20-S8 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 049dd9ae17023834f416594bcfc580a6b6920a7ded4c7ce79bd3902916ae500c. R20-S8-F4: All tasks menu.; R20-S8-F12: All tasks.. See docs/research/shift-notes.html#ref-R20-S8, exact trace and actual capture. No production change or physical qualification.
