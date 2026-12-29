# Reference sphere — screen design history

**Source:** [reference_sphere.yaml](reference_sphere.yaml) · ID `probe-reference-sphere` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ae143df8af7a94064ea3529abaa8a7873c3445206b65aab0860cb79f3321af6e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Reference sphere”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Reference sphere`, `Sphere · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_reference_sphere_sphere ?? 18`, `session.p_reference_sphere_ball ?? 1`, `session.p_reference_sphere_travel ?? 15`, `session.p_reference_sphere_feed ?? 60`, `session.p_reference_sphere_retract ?? 2`, `session.p_reference_sphere_safe_z ?? 0`, `session.p_reference_sphere_depth ?? 4`, `session.p_reference_sphere_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/reference_sphere_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 600. The simulated CNC views show Reference sphere and bottom Back only. At 800×480 the entire editor/diagram region is blank; at 360 round the title wraps cleanly onto two lines, and at 256×144 and 640×172 the 48 px exit consumes substantial height. Neither Sphere nor Ball radius is visible. This is not evidence of normal list overflow or of an unsupported probe. The eight authored editors own meaningful session state; retain this destination. Proposal 1: panel · accept | probe_preview | Trace the incoming routine and selected root. Restore a growing plain panel with a left editor column and right fit-meet drawing at 800×480; use a narrower preview beside a scrolling form on 640×172 where legible. Stack preview after editors on micro and round variants. | Supports comparing physical dimensions with the proposal instead of presenting a large blank area. Proposal 2: fieldset · revise | p_reference_sphere_sphere | Use the Reference fieldset with gap small on roomy roots; on micro and constrained chords use tightly spaced labeled field pairs without a redundant legend. Preserve sphere default 18, ball default 1, both hundredth steps and independent draft change handlers. | The plain fieldset still expands to a legend plus medium padding. A repeated Reference heading can consume the first editable row on a short panel. Proposal 3: label · revise | root_1_0_0 | Verify the routine and review serialization before specifying diameter or radius. Retain wrapping primitive captions where necessary, name the probe ball radius explicitly and give each exact input a matching accessible name including mm. | The quantity represented by Sphere is not established, and label expands to a growing text child without the original explicit word wrapping. Proposal 4: scroll_area · accept | p_reference_sphere_error | Provide one continuous vertical form viewport with full focus reveal, original Extra settings and Review pushes, and Back outside the viewport. Use a compact title and right Back column on short rectangles where that gains a complete row. | Keeps exact entry and forward navigation reachable despite the two-line round header. Proposal 5: empty_state · revise | probe_preview | Use a small neutral empty_state only in the bounded preview pane when validated sphere projection is unavailable. Require an independent verified eligibility reason before replacing the form; retain Back. | An absent optional drawing layer does not establish that the complete preview or routine is unavailable. Proposal 6: stack · additional | p_reference_sphere_safe_z | Keep the Clearance Z label, signed exact editor and unit together in a stretched small-gap field shell; place Depth in a separate adjacent shell only when width permits. | Prevents confusing a signed clearance coordinate with a positive probing depth. Checks/uncertainties: Compare direct entry against the real routine-setting push on all eleven consumers, with eligible and unavailable synthetic profiles; inspect selected root, ancestor visibility and allocated body bounds. | Exercise Sphere 0.01–9999, radius 0.01–50, Search minimum 0.01 versus 0.1 step, negative clearance and zero uncertainty. Check cancellation and session isolation. | Check touch scrolling, wheel, keyboard, rotary, joystick and two-button reveal through both forward pushes, Back restoration and resizing. Verify no machine request from entry or editing. | Check sphere triples, tip pairs, path groups, malformed and oversized layers, both themes and diagram correspondence after edits. | Only idle shells are shown. The parent eligibility predicate, preview producer, sphere quantity and populated editor geometry are unavailable; the cause of the missing body is unresolved.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
