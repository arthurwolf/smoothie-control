# Motion and coordinates — screen design history

**Source:** [coordinate-center.yaml](coordinate-center.yaml) · ID `universal-small-coordinate-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `60e84d3bbdf800bb2a25687da316caa14b4fb6c45d3616ff87cb4692801471e9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu grouping everything about positioning, such as jogging, homing, axis readings, work coordinates and Z offset.

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `navigate` (42), `container` (36), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Motion and coordinates`, `Jog X`, `Reference`, `Axis positions`, `Select work system`, `Home Z offset`, `Back`, `Stop`, `Work system`, `Motion`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates

Outgoing authored navigation targets (sample): `jog-axis.yaml`, `homing.yaml`, `axis-info.yaml`, `work-offset.yaml`, `z-offset.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1906/−212).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+49/−482).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+26/−26).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+82/−18).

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

Catalogue case 384. The five destinations are clear at 800×480, although the strips are wide. All five also fit comfortably on the 360 circle. The actual defect is the 256×144 Work syst… caption beside a generously wide Axis positions. The 640×172 bar already uses three entries above two, with substantial unused area inside each left-aligned tile. Reference is navigation to homing, not a command on this hub. Proposal 1: stack · accept | n6–n10 | Try a 3+2 grid on 800×480 and retain it on the bar, with zero-basis equal-growth siblings, comfortable gaps and centered icon-caption groups. On 256×144 give Axis positions and Work system measured minimum widths in an even row and place the longer Home Z offset in the full row. Reflow four visible links into 2×2 when X is absent. Keep the compact Work system variant's actual route ID. | Makes Work system fully readable and uses the landscape width without extra menu levels. Proposal 2: scroll_area · accept | Motion and coordinates | Use one content viewport for any overflowing group, retaining the title and Back/Home/Stop outside it. Do not force scroll when all five fit; use a fade or scrollbar when needed. | Preserves touch targets and complete labels instead of ellipsis or paging. Checks/uncertainties: Match variant IDs to typed targets: the compact n8 Work system is not the regular n8 Axis positions. Check jog-axis.yaml with axis x, homing.yaml, axis-info.yaml, work-offset.yaml and z-offset.yaml. No jog, home or offset request may occur on this page. | Compare mapped X, missing X, renamed axes, pure lathe X · Radial and hybrid profiles. Preserve the present configured_axes fallback semantics and reflow four remaining links without a blank cell. | Measure equal-width micro cells against the full Work system and Axis positions captions, icon clearance, physical key badges and page-wide button fit. Compare a 3+2 landscape trial against the already usable original; keep the baseline if it reads faster. | Check touch centers and edges, arrow and encoder order, two-button traversal, joystick, host keyboard and wheel, offscreen focus reveal if translations overflow, Back and redraw/resize retention. | The screenshots do not establish actual physical hit dimensions or all variant boundaries. The historical motion joystick proposal is inappropriate for this navigation-only index; no evidence supports converting the page into direct movement controls.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/coordinate-center.yaml 7 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/coordinate-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/coordinate-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/coordinate-center.yaml 2 53.6 x 3.8

### Historical comparison or proposal — screen-layout-trials.html #saved40
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved40). Historic evidence; reconcile actual current revision before acting.

Motion and coordinates: Keep five long destinations in a list and increase label size so the axis and origin choices stand apart.

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../docs/research/screen-reviews/universal-small/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

# Universal Small coordinate center ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/coordinate-center.md). SHA-256 `6e653421556344c91d131ae181d975aea3ce3300eeab8319020abd874a661d14`. Alternate states and interactions need separate evidence. ### Historical Universal Small round operation review 360×360 browser viewport, synthetic fixture. The title truncates but all five coordinate destinations fit. Exact JPEG SHA-256 `0255d3a1284663971ee71c943f4eeead33a1bfb13f1be25b0051a74bfc4a1cb0` for universal-small. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `9a81ace747d586cab7bbf6136c1c9af7c2e380376e783a1bef6ad39f4287e380` for universal-small. All five Motion and coordinates links fit in the full-width layout. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
