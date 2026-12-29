# Step height — screen design history

**Source:** [step_height.yaml](step_height.yaml) · ID `probe-step-height` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b8df9a3726e895ab5a80cef22265bfafefd1f0d077936aecbaf1b5af70f0db56` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Step height”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Step height`, `Step z · mm`, `Spacing · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_step_height_step_z ?? 3`, `session.p_step_height_spacing ?? 10`, `session.p_step_height_ball ?? 1`, `session.p_step_height_travel ?? 15`, `session.p_step_height_feed ?? 60`, `session.p_step_height_retract ?? 2`, `session.p_step_height_safe_z ?? 0`, `session.p_step_height_depth ?? 4`, `session.p_step_height_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/step_height_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [surfaces.md](surfaces.md).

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

Catalogue case 613. Step height has a single-line heading and bottom Back at all four sizes. The 800×480 center is totally blank and neither the 360 middle chord nor the 256×144 or 640×172 first view shows Step z or Spacing. Surfaces explicitly writes step_height before pushing this route. The proposed step height, sampling spacing and signed clearance are different quantities; a z_control or axis_jog_steps substitution would introduce machine requests and is unsuitable. Proposal 1: panel · accept | probe_preview | Trace the resolved layout and visibility from the actual routine entry. Restore a growing plain body; use editing and preview columns at 800×480, a compact form and right Back rail at 640×172, and a stacked form then diagram within round and micro bounds. Retain the guarded fit-meet canvas and all original numeric and route actions. | Makes the proposed geometry visible alongside the movement parameters without creating a chart. Proposal 2: fieldset · accept | p_step_height_step_z | Put 'Step Z · mm' and 'Spacing · mm' first in a compact plain fieldset. Preserve the exact 0.01–9999 step-height editor, clear edit fill and centred values. Keep ball radius and signed Clearance Z separately labeled, not in the height field. | Distinguishes the proposed step from movement depth and actual Z position. Proposal 3: stepper_input · revise | p_step_height_spacing | Trial the companion only on a roomy row where it saves interaction. Give it a unique screen bind key, min 5, max 12, step 1, decimals 0, unit ' mm', wrap false and controlled value session.p_step_height_spacing ?? 10. On change copy only a validated local integer to the session. Keep exact editing authoritative and omit the helper if synchronized cancellation or focus cannot be guaranteed. | The eight integer spacing choices make a stepper plausible, but it cannot share the number_input's internal draft directly and its noneditable central value would duplicate an exact field. Proposal 4: scroll_area · revise | root_1_0_19 | Use a named vertical fill scroll_area with small gap, nonshrinking field groups and no nested scroller. Disable fade where it masks the final action and provide a visible continuation cue. Keep Back outside. | The global fade covers the trailing 20 px, even at scroll end, and may obscure Review on 144p. Proposal 5: empty_state · revise | probe_preview | Use a small neutral preview replacement only for a verified unusable current step projection. Preserve valid partial layers, exact input access and independent task-eligibility checks. | Generic preview array presence is not a measure of step validity. Proposal 6: divider · additional | p_step_height_travel | Use a small unlabeled separator between the geometry/probe radius group and Search/Feed where it materially helps scanning, without extra top padding on micro. | Makes the beginning of motion parameters distinct from the proposed step height. Checks/uncertainties: Follow surfaces.yaml → step_height.yaml and compare direct entry across eligible shared hosts. Check title, first full field and actual selected body bounds. | Test height 0.01–9999 by 0.01, spacing 5–12 including fallback 10, Search minimum 0.01 with step 0.1, negative clearance and zero uncertainty. | Test swipe, wheel, Enter, encoder click versus focus and joystick/buttons through step_height_extra.yaml and review.yaml; retain drafts, focus and scroll on return and resize without machine requests. | Check asymmetric step projection and stale/missing/malformed layers in both themes. | Only idle shell views are provided. The preview's physical interpretation and the runtime's ability to coordinate simultaneous exact/step controls are unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
