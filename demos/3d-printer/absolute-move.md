# Absolute move — screen design history

**Source:** [absolute-move.yaml](absolute-move.yaml) · ID `absolute-move` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `09d3ea046761f9ddcb8341c0dd62d7f5a2531650f63fd140087d87beb7cdb099` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move the tool head to a chosen XY position by tapping a map of the machine bed. The tap must be armed first, so check the arm state, the position readout and what happens when the position is unknown.

- Root kind: `container`.
- Component/node kinds in current source: `line` (90), `set_state` (90), `container` (40), `text` (33), `button` (18), `navigate` (13), `number_input` (12), `menu_link` (7), `back` (6), `canvas` (6), `rect` (6), `icon` (5), `divider` (1).
- Current visible labels from authored roots (sample, not a render): `arrows move`, `Absolute move`, `DEMO · No machine commands`, `Simulated work coordinates (mm)`, `Simulated work area`, `Target X (mm)`, `Target Y (mm)`, `Move`, `Move to target`, `Back`, `XY`, `Edit target coordinates`, `Demo printer`, `Single extruder`, `Status`, `Paused`.
- Addressable binding references (sample): `screen.target_x ?? session.x ?? 0`, `screen.target_y ?? session.y ?? 0`.
- Current variant roots: 5 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 20, "max_width": 799}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Move axes] Move axes > [Absolute move] Absolute move
- Printer status > [Prepare] Prepare > [Move axes] Move axes > [Move X] Move axis > [Absolute move] Absolute move

Outgoing authored navigation targets (sample): `move.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (2, not a reachability claim): [demo-move-axis.md](demo-move-axis.md), [move.md](move.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1380/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+51/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+16/−9).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: M demos/3d-printer/absolute-move.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: demos/3d-printer/absolute-move.yaml
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: f='demos/3d-printer/absolute-move.yaml'

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 1. The simulated 220 × 220 mm bed is severely distorted at 800×480 and almost unusable at 640×172 and 256×144, where the map is reduced to a horizontal sliver. The 360 round view has more usable area but still shows only Work, the map and an ambiguous XY button. The supplied canvas has no arm predicate: press drafts coordinates and activate writes session coordinates. This contradicts the screen note. Neither joystick nor axis_pad is suitable; both issue real relative movement requests. Proposal 1: panel · accept | absolute_work_area | Use a plain row panel at 800×480 and 640×172: aspect-preserving bed on the left, Work/Target, exact entry and Move on the right. Put persistent exits on a short-panel rail. At 256×144 prioritize exact entry with a labeled Map alternative; retain a chord-safe map on round. Match pointer normalization to actual bed bounds and reject margin presses. | Restores useful Y resolution without removing spatial input. Proposal 2: label · revise | binding-481072b0547e16e0 | Establish the demo position initialization contract first. Render Work from the existing 900 ms interpolation and Target from the two screen targets, with one decimal and mm. Use wrapping primitive text where needed, distinct marker shapes, and a separate short mode label. Suppress invalid positions rather than drawing an invented origin. | The existing interpolation and inputs explicitly fall back to zero. That does not establish whether zero is the intended initial simulated position. The label expansion also has no configurable text wrapping. Proposal 3: toggle_button · revise | absolute_work_area | Use an outlined toggle_button with bind: map_armed, initial: false and a visible armed-state label. Gate selection on valid coordinates, idle animation and screen.map_armed. Record a candidate on press and accept it only on a verified valid tap, rejecting margins and cancelled drags. Remove canvas session writes. Disarm on selection, exit and context invalidation through supported actions. Move alone starts the existing local animation. | A toggle can maintain arming state, but it cannot itself cancel a drag or detect exit. Canvas press fires before the interaction is known to be a deliberate selection. Proposal 4: fieldset · revise | absolute_target_x | Use the plain fieldset only where measured height permits, with a literal Target (mm) legend. Retain both original number_input IDs, bounds, increments and independent change handlers. Use compact labeled stacks on short roots, explicit invalid-state feedback where available, and gate Move on a complete valid pair outside the animation lock. | The fieldset has fixed medium padding and its error text is not a validation mechanism. A whole-fieldset disabled binding could also prevent correcting invalid input. Proposal 5: scroll_area · accept | absolute_target_y | Use one labeled vertical exact-controls viewport where height is insufficient, with Back and Move outside when possible; do not put the pointer map inside a competing vertical drag region. | Keeps full-sized editors usable on short panels. Checks/uncertainties: Check corner mapping, inverted Y, all margins, drag cancellation, 0/220, coincident markers and the animation lock. | Exercise exact entry by keyboard, encoder and buttons; preserve drafts across map switches and resize. | Verify menu Back replaces move.yaml, history Back pops, and no machine requests occur. | The supplied captures do not show the exact-entry panel, arm lifecycle, gesture cancellation contract or initial session defaults.

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-32
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-32). Historic evidence; reconcile actual current revision before acting.

Absolute move in the demo: The demo adds an XY work area and a numeric target editor reached on the first activation. The movement and reported position are simulated. Earlier workflow shown on Move axis . Session transcript line 5209. The printer demo's Absolute move screen opens numeric target entry on the first activation. Before route demos/3d-printer/move-x.yaml · source SHA-256 9f39a6fb4a3ae3e4bebac421451f263fdd58c858938005fd8f7eab61208e3fd5 After route demos/3d-printer/absolute-move.yaml · source SHA-256 f2072524b854d3657529b456245f71d95b6bb5531d70c9b85190ca4f02b9b76f

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
