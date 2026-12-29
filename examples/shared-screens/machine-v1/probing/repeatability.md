# Repeatability — screen design history

**Source:** [repeatability.yaml](repeatability.yaml) · ID `probe-repeatability` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8c5f477b35909e38b76bbbd8c008193432e7a6671e91a3ea6c1f3ad9d6724867` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Repeatability”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (10), `text` (10), `circle` (9), `number_input` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `segmented_control` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Repeatability`, `X spot · mm`, `Y spot · mm`, `Samples`, `12`, `16`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_repeatability_x_spot ?? 0`, `session.p_repeatability_y_spot ?? 0`, `choice`, `text(session.p_repeatability_samples ?? 8)`, `session.p_repeatability_ball ?? 1`, `session.p_repeatability_travel ?? 15`, `session.p_repeatability_feed ?? 60`, `session.p_repeatability_retract ?? 2`, `session.p_repeatability_safe_z ?? 0`, `session.p_repeatability_depth ?? 4`, `session.p_repeatability_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/repeatability_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 602. At 800×480 Repeatability has a blank region above the bottom Back; the 360 circle has a single-line title and a lower-chord exit. At 256×144 and 640×172 neither spot coordinate nor the Samples choice is visible. The authored 8/12/16 segmented control is a good match for three discrete choices, but its label is accessible only, not painted by the template. A requested sample count is not a measured series. Neither the historical probe/leveling histogram nor a leveling heatmap has the required result data here. Proposal 1: panel · accept | samples | Resolve the actual body selector and restore a growing plain layout. Put the location pair first, then the labeled 8/12/16 selector, followed by the existing motion fields. At 800×480 use a separate fit-meet preview column; at 640×172 keep the first decisions left and Back on a right rail. Stack on round and micro. | Makes the distinguishing test parameters available before common motion settings. Proposal 2: fieldset · revise | p_repeatability_x_spot | Use a plain Draft spot fieldset with small gap and equal-width X/Y shells on wide roots. Stack the existing signed ±9999 mm, 0.01-step editors on narrow roots, omitting extra legend overhead where necessary. Preserve the zero defaults and both draft handlers; specify a frame only from the routine contract. | The coordinate pair needs a persistent identity and units; a fieldset's fixed legend and medium padding can obscure the first input on micro. Proposal 3: scroll_area · revise | p_repeatability_error | Use a labeled vertical fill scroll_area with small gap, no nested scrolling and fade false where it masks focused content. Retain a visible scroll affordance and fixed Back. Keep repeatability_extra.yaml and review.yaml as separate pushes. | The supplied fade is an unconditional 20 px bottom overlay, including at the end of the list. It may obscure the last Review row. Proposal 4: empty_state · revise | probe_preview | Determine drawability from current routine-specific projection data, preserving all layer guards. Replace only the failed preview with a small neutral state; show a separate verified task limitation only when the form itself is ineligible. | The preview's generic sphere or holes layers can legitimately be absent for a spot test. Proposal 5: label · additional | samples | Supply a visible Samples caption above the segmented_control; keep bind: choice and the existing controlled text value. Guard change with the three recognized string keys before converting to 8, 12 or 16. | The component does not draw its group label, and the present catch-all maps an unexpected key to 16. Checks/uncertainties: Inspect direct versus initialized repeatability entry and resolved ancestor rectangles for each size and shared caller. | Test mixed signed spot values, zero, hundredths, sample defaults and invalid restored selection; distinguish selection from focus and verify no request on selection. | Check wheel/swipe and physical focus through Start uncertainty, both pushes, return and resize; retain exact drafts and sample choice, including when preview updates. | The coordinate frame, actual sample acquisition contract, preview generation and reason for the blank middle are not evidenced.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
