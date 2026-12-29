# Edge angle — screen design history

**Source:** [edge_angle.yaml](edge_angle.yaml) · ID `probe-edge-angle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ba7a5e33470769f49ba9600a0b694ef0dae65fa70fb16b57cf7374213b0d8e34` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Edge angle”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `text` (8), `number_input` (7), `set_state` (7), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Edge angle`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_edge_angle_ball ?? 1`, `session.p_edge_angle_travel ?? 15`, `session.p_edge_angle_feed ?? 60`, `session.p_edge_angle_retract ?? 2`, `session.p_edge_angle_safe_z ?? 0`, `session.p_edge_angle_depth ?? 4`, `session.p_edge_angle_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/edge_angle_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [edge_angle_geometry.md](edge_angle_geometry.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 565. Edge angle has the same visible shell as its geometry route: a single title, empty center and bottom Back on the 800×480 and 640×172 rectangles, 256×144 micro and 360 circle. The absent content is seven exact probe-parameter fields and two links. The angle and span are incoming geometry drafts, not a current machine angle. Proposal 1: heading · revise | root_0 | Use one heading at root_0, for example 'Edge angle · Probe settings' at a measured h2/h3 level, or Edge angle with a compact subtitle on roomy views. Center within the actual round chord and avoid decorative icon overhead. | Adding a second stage heading would reduce an already shallow 256×144 working area; the geometry screen and settings screen need differentiation without duplicate titles. Proposal 2: key_value · accept | root_1_0_0 | Show compact Angle · ° and Line span · mm draft pairs from the corresponding p_edge_angle_angle and p_edge_angle_line_span session values, using the same resolved defaults only when part of the verified geometry flow. For unresolved direct entry identify missing geometry rather than a measured zero. | Allows checking the selected edge without going Back; costs one row or two on narrow layouts. Proposal 3: panel · accept | probe_preview | Trace why the body fails to paint; allocate a growing editor region and meet-fit preview side by side at 800×480. On 640×172 use a compact action side column; move drawing after fields on micro and circle. Keep preview data independent of editor eligibility. | Uses the blank workspace while prioritizing the first editable setting over illustration. Proposal 4: scroll_area · accept | p_edge_angle_ball | Create one vertical fill area containing the original seven exact editors with contrasting surfaces, persistent units and Extra settings. Preserve bounds, steps, keys and push target. | Makes Start uncertainty and Review reachable without shrinking field targets. Proposal 5: empty_state · accept | probe_preview | When no valid edge illustration can be supplied, replace only its region with small 'Preview unavailable' text. Retain the original geometry guards and never infer measurement success from canvas colors. | Avoids confusing an absent preview with absent probe capability. Proposal 6: footer · accept | root_1_0_15 | Place the existing Review push and Back in a fixed labeled footer where they fit. Keep Back alone on the lower round chord and Review in the scrolling flow on constrained displays; use a right action region on the wide bar. | Separates navigation from editing and actual probe initiation. Checks/uncertainties: Follow edge_angle_geometry.yaml → edge_angle.yaml and compare direct entry. Verify p_edge_angle_angle and p_edge_angle_line_span against the actual resolved geometry defaults of 0° and 20 mm only when that workflow is established; distinguish a genuine zero from absent context. | Check angle ±360, span 0.01 and 9999, radius 0.01–50, Search minimum 0.01 with 0.1 step, Feed 10000, Retract, negative clearance, Depth and zero uncertainty. Preserve draft precision rather than displaying a rounded replacement. | Inspect actual left form/right illustration bounds at 800×480, single-column 360 and micro focus reveal, and bar rail widths. Exercise swipe, wheel, arrows, keyboard entry, joystick, buttons and encoder. | Confirm Extra settings pushes edge_angle_extra.yaml and Review pushes review.yaml once without initiating probing. Compare valid and empty paths, malformed layer lengths and stale previews after a changed angle; require re-review after changed controller context. | No geometry producer or proof of initial session seeding, Review contract, actual selected root or supported host subset is supplied. The historical probe/leveling histogram and heatmap proposals lack measurement arrays here.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
