# Directional calibration — screen design history

**Source:** [directional_calibration.yaml](directional_calibration.yaml) · ID `probe-directional-calibration` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `42219de6df0ad9cf93f15e2b2e48a252d95db5132e1e296b6115a42399ed854c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Directional calibration”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Directional calibration`, `Ring size · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_directional_calibration_ring_size ?? 20`, `session.p_directional_calibration_ball ?? 1`, `session.p_directional_calibration_travel ?? 15`, `session.p_directional_calibration_feed ?? 60`, `session.p_directional_calibration_retract ?? 2`, `session.p_directional_calibration_safe_z ?? 0`, `session.p_directional_calibration_depth ?? 4`, `session.p_directional_calibration_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/directional_calibration_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [calibration.md](calibration.md).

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

Catalogue case 559. Directional calibration wraps cleanly onto two lines on the 360 circle but both lines are left-aligned within a narrow upper area. The 800×480, 256×144 and 640×172 views retain the full title and bottom Back. None shows Ring size, Ball radius, Review or a drawing. The normal Calibration action explicitly sets directional_calibration before pushing this screen. Proposal 1: panel · accept | probe_preview | Trace Calibration → directional_calibration and verify session.probe_routine is set before the push. Check body guards and actual bounds. Allocate a growing row panel with a form pane and separate fit-meet preview on 800×480; at 640×172 reserve a right action column. Stack the preview after entry rows on 256×144 and round, reserving the actual two-line heading height. | Brings the calibration task into the blank body and permits reference checks without resizing a pane. Proposal 2: fieldset · revise | p_directional_calibration_ring_size | Use legend 'Reference', variant plain and gap small for the two original editors on roomy views, with an inner row only where both values fit. On micro retain the two direct labeled rows without an extra legend if needed. Preserve the distinct 20 and 1 mm defaults and respective 9999 and 50 maxima. | A plain fieldset still adds medium padding and a legend. Its extra height may consume the first useful row on 256×144; it does not supply validation by itself. Proposal 3: scroll_area · accept | p_directional_calibration_travel | Use one labeled vertical fill viewport containing the reference group and remaining Search, Feed, Retract, Clearance Z, Depth and Start uncertainty rows, followed by Extra settings and Review if not fixed. Preserve Back outside the viewport and retain all numeric ranges and events. | Preserves readable targets and direct review access without hiding data behind pages. Proposal 4: empty_state · revise | probe_preview | Require the actual producer's current-routine validation before choosing canvas versus a small actionless Preview unavailable state. Retain valid optional-empty layers and keep the whole-task eligibility reason independent. | The supplied draw guards validate stride and length, not whether the plan belongs to this calibration or has enough directional information. Proposal 5: footer · additional | root_1_0_17 | Use a labeled medium footer at 800×480 with the existing Review push and Back actions. Retain Extra settings in the form, use a side action stack on the bar, and keep Review in flow above the single round Back where necessary. | Makes the transition into review visible without suggesting calibration has been applied. Checks/uncertainties: Compare Calibration entry, direct entry and mismatched routine context. Check the actual first field below the two-line round heading and long translated captions with hints. | Exercise both references at 0.01 precision, Search 0.01 versus 0.1 step, Feed 1–10000, signed clearance, positive Depth and zero uncertainty. | Swipe and physically traverse to directional_calibration_extra.yaml and review.yaml; verify push-only behavior, scroll and draft restoration, no requests on editing, and renewed review after controller changes. | The ring measurement convention, directional projection requirements, compatibility validation and missing-body cause remain unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
