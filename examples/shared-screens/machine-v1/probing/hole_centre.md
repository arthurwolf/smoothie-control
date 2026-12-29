# Hole centre — screen design history

**Source:** [hole_centre.yaml](hole_centre.yaml) · ID `probe-hole-centre` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e2307ecf49de7ef5b876ded23e8cbf90f27efab88a1edc0d27d132229d3f40fd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Hole centre”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Hole centre`, `Bore diameter · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_hole_centre_bore_size ?? 20`, `session.p_hole_centre_ball ?? 1`, `session.p_hole_centre_travel ?? 15`, `session.p_hole_centre_feed ?? 60`, `session.p_hole_centre_retract ?? 2`, `session.p_hole_centre_safe_z ?? 0`, `session.p_hole_centre_depth ?? 4`, `session.p_hole_centre_error ?? 3`, `session.p_hole_centre_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/hole_centre_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [centres.md](centres.md).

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

Catalogue case 575. Hole centre has only the task name and bottom Back at 800×480, 640×172, 256×144 and 360 round. The authored form combines bore diameter, probe radius, travel parameters and a proposed work system. The first two are easy to transpose; the target system is a draft, not the controller's active frame. Missing illustration data cannot explain all nine absent editors. Proposal 1: panel · accept | probe_preview | Trace the missing parent body, then restore a growing editor pane and independent 120:100 meet canvas on 800×480. Use a side action column on 640×172 and a single form-first layout on 256×144 and round. | Returns useful setup controls to the empty center while retaining the spatial preview. Proposal 2: scroll_area · revise | p_hole_centre_bore_size | Use one labeled vertical fill area with gap small, nonshrinking exact rows and an unobscured scroll cue. Keep Extra settings and any in-flow Review fully revealable with fade false or adequate trailing clearance. | A fixed 20-pixel fade can obscure the last control on the short viewport. Proposal 3: fieldset · accept | p_hole_centre_ball | Use a plain small-gap Bore and probe group for Bore diameter · mm (1–500, 0.1) and Ball radius · mm (0.01–50, 0.01). Share width only where both labels and values fit; bind any group error to verified validation. | Reduces radius/diameter confusion without guessing a controller-safe geometry rule. Proposal 4: select · revise | p_hole_centre_system | Keep p_hole_centre_system as the primary exact 54–59 integer input. Where all six codes are verified valid, trial a separately keyed select with literal G54–G59 items, controlled value mapped from the same validated numeric session value, and guarded change mapping each key back to its integer. Do not overwrite an unfinished numeric edit. Omit the alternate picker if synchronization or supported-set filtering cannot be guaranteed. | The selector uses a static item array and screen string state; no live per-item capability binding or automatic numeric synchronization is supplied. Duplicate editors risk inconsistent drafts. Proposal 5: key_value · revise | p_hole_centre_system | Add an Active work system key_value only after identifying the observation and freshness contract. Otherwise keep the proposed system clearly labeled and use a local No reading only where an observation is actually expected. | No authoritative active-frame binding is included. Proposal 6: footer · accept | root_1_0_19 | Put Back and Review in the wide footer, separate from parameter editing. On short bars use right-side actions; on circle and micro retain Back alone outside the list if necessary and include Review after Extra settings. | Clarifies the next safe step while preserving readable buttons. Proposal 7: empty_state · accept | probe_preview | Use a small local Preview unavailable state when there is no usable geometry. Preserve length/divisibility protections and do not mask a valid form with the fallback. | Keeps absent drawing data distinct from unavailable machine capability. Checks/uncertainties: Follow Centres → hole_centre.yaml with probe_routine=hole_centre. Compare missing and valid projections, actual ancestor guards and all size roots. | Test bore 1–500 by 0.1 and ball 0.01–50 by 0.01; check Search minimum, signed clearance, zero uncertainty and invalid combinations without inventing geometry gates. | Exercise G54–G59, invalid restored codes, popup dismissal if used, swipe, encoder, joystick, buttons and keyboard. Preserve focus, scroll, number drafts and target through hole_centre_extra.yaml and review.yaml. No offset, frame-change or probe request; re-review changed context. | Active-frame telemetry, allowed systems by profile, geometry validation and the cause of the blank editor are unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
