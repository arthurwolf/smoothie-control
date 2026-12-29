# Extra settings — screen design history

**Source:** [directional_calibration_extra.yaml](directional_calibration_extra.yaml) · ID `probe-directional-calibration-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `1fe79ed0678e537cd5b6048f2850f46cf073bb470e48ed24fcc86458affa264b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_directional_calibration_double ?? false`, `session.p_directional_calibration_slow ?? 30`, `session.p_directional_calibration_reads ?? 1`, `session.p_directional_calibration_spread ?? 0.02`, `session.p_directional_calibration_progressive ?? true`, `session.p_directional_calibration_protected ?? true`, `session.p_directional_calibration_measure ?? false`, `session.p_directional_calibration_check ?? false`, `session.p_directional_calibration_target ?? 0`, `session.p_directional_calibration_tolerance ?? 0.05`, `session.p_directional_calibration_history ?? true`, `session.p_directional_calibration_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [directional_calibration.md](directional_calibration.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 560. The 800×480 and 640×172 views leave nearly the entire workspace below a top Back button empty. The 360 circle and 256×144 show the same generic Extra settings state without a single preference. Restore the directional-calibration context before judging whether the settings need more controls. Protected positioning is an editable session flag, not a measured interlock. Proposal 1: scroll_area · accept | double | Follow the directional_calibration Extra settings push and inspect resolved visibility and body growth. Restore a labeled vertical fill viewport, with the routine identified in a compact existing title and fixed Back outside. On the bar test a right Back column. Preserve all switches, exact centered fields and their original session writes; maintain visible row gaps and scroll indication. | Restores the missing preferences and makes the correct routine identifiable without a new page. Proposal 2: section · accept | p_directional_calibration_slow | Use noncollapsing small-gap groups for Sampling, Positioning, Tolerance and Reporting. Pair Slow feed with Double touch, Readings with Maximum spread, and check with the signed Target and Tolerance fields. At 800×480 use related columns in one scroll flow if labels fit. Add the actual checked quantity and unit only after verifying its contract. | Separates repeatability preferences from calibration acceptance and reporting without obscuring controls. Proposal 3: alert · revise | retry_save | Use a nonclosable warning with the original retry condition, literal action_text 'Retry save' and events.action setting session.probe_retry=true. Bind the message to known storage text; retain separate wrapping status and the original retry button instead if it exceeds the component or available space. | Alert's action is inside the body column, not a separate full-width button. A long host message or absent status may make the new presentation less useful. Proposal 4: sheet · revise | restore_defaults | After confirming scope, open a separately keyed screen sheet. Author Cancel and Restore in actions, with Cancel closing only, Restore raising probe_reset once then closing, and no mutating close event. Require dismissal and focus containment on every input scheme. | The reset handler's scope and the runtime's handling of physical Back cannot be derived from the sheet template. Checks/uncertainties: Trace the directional_calibration_extra.yaml push and actual selected root. Compare populated and excluded profiles; measure 800×480 paired groups, micro first row, bar exit and round title/last-row clearance. | Confirm slow feed 5–100 by 5, count 1–5, spread 0–1 by 0.01, Target ±9999 and tolerance 0–999. Verify all seven switches invert only once and keep the parent ring settings intact. | Use swipe, keyboard, joystick, rotary and buttons through reset and retry. Verify status disappearance does not move focus onto Restore, and denial, unknown result or recovery never replays a reset. | Only idle shells are shown. The evaluation units, saved-state contract and shared reset extent are unavailable.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
