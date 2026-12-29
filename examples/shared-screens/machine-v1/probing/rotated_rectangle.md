# Rotated rectangle — screen design history

**Source:** [rotated_rectangle.yaml](rotated_rectangle.yaml) · ID `probe-rotated-rectangle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `06f5c0756900d3d60c1a7d40e5dfcd348bce314f2a92a4f368fccbad6b1c68d0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Rotated rectangle”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Rotated rectangle`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_rotated_rectangle_ball ?? 1`, `session.p_rotated_rectangle_travel ?? 15`, `session.p_rotated_rectangle_feed ?? 60`, `session.p_rotated_rectangle_retract ?? 2`, `session.p_rotated_rectangle_safe_z ?? 0`, `session.p_rotated_rectangle_depth ?? 4`, `session.p_rotated_rectangle_error ?? 3`, `session.p_rotated_rectangle_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/rotated_rectangle_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [rotated_rectangle_geometry.md](rotated_rectangle_geometry.md).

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

Catalogue case 605. Rotated rectangle and bottom Back are the only visible elements on the 800×480 workspace and both short rectangles. The 360 circle wraps the title onto two lines and shows no Ball radius, Work system or Review. The view is visually indistinguishable from its geometry predecessor despite owning eight separate setup fields. The upstream angle, width and height are draft geometry, not measured rotation or an active work frame. Proposal 1: panel · accept | p_rotated_rectangle_ball | Resolve the selected body through the geometry push. Restore a growing plain panel containing the existing exact inputs with contrasting centred values, separate unit labels, Extra settings and Review. Pair with probe_preview at 800×480; on 640×172 prioritize the form and right action rail; stack within compact and round bounds. | Recovers motion configuration while retaining the proposed rotated shape. Proposal 2: select · revise | p_rotated_rectangle_system | Retain p_rotated_rectangle_system as the exact 54–59 integer editor. Where the supported set is verified and fixed, offer a filled select with literal G54–G59 items, a separate screen bind key, controlled text(session.p_rotated_rectangle_system ?? 54) and explicitly guarded numeric change actions. Handle unsupported or invalid restored IDs visibly, without coercion or frame commands. | Select has fixed decode-time items and enabled flags, a maximum of twelve options and a controlled string value. It cannot filter a live controller list through items bindings. An unknown nonempty value matches neither an item nor the placeholder. Proposal 3: key_value · accept | probe_preview | Add a compact 'Draft geometry' pair derived from the retained angle, width and height session keys when present, showing signed degrees and mm. Use a stacked variant on round if needed; do not label these as measured or invent missing direct-entry context. | Allows confirmation of the upstream shape before reviewing motion without duplicating its editors. Proposal 4: scroll_area · revise | root_1_0_17 | Use a labeled vertical fill scroll_area with small gap, fade false if necessary, nonshrinking field rows and an unobscured continuation cue. Keep both original pushes and fixed Back. | The static fade can cover Review at the end of the narrow viewport. Proposal 5: empty_state · revise | probe_preview | Use a bounded small neutral preview replacement only after checking the current rectangle projection's usable layers and validity. Keep form eligibility independent and give a verified task-specific reason for genuine unavailability. | Missing optional layers do not certify a drawing failure. Proposal 6: heading · additional | root_0 | Use Rotated rectangle with Probe settings as subordinate context on wide roots; use a compact distinctive rectangle-settings heading with the full task accessible name on constrained roots. | Makes the transition from rotated_rectangle_geometry.yaml perceptible without a wizard or extra history entry. Checks/uncertainties: Compare geometry push and direct entry across size selectors and callers. Inspect actual form bounds, wide pane minima, bar rail, first micro field and round chords. | Check angle −360/0/+360, unequal dimensions, all six target systems, invalid stored IDs, Search 0.01 minimum, signed clearance and zero uncertainty. | Test popup cancellation if used, swipe/physical traversal through Extra settings and Review, restored scroll and exact drafts, and no request from either push or frame editing. | No populated diagram, actual per-frame support, active-frame signal or parent visibility predicate is shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
