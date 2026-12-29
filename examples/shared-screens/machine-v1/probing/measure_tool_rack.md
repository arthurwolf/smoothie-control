# Measure tool rack — screen design history

**Source:** [measure_tool_rack.yaml](measure_tool_rack.yaml) · ID `probe-measure-tool-rack` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f715d7f8069690dd0924c98b49e4d80acbbcbd535aa6fa58607e63b056a544b3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Measure tool rack”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `text` (8), `number_input` (7), `set_state` (7), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Measure tool rack`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_measure_tool_rack_ball ?? 1`, `session.p_measure_tool_rack_travel ?? 15`, `session.p_measure_tool_rack_feed ?? 60`, `session.p_measure_tool_rack_retract ?? 2`, `session.p_measure_tool_rack_safe_z ?? 0`, `session.p_measure_tool_rack_depth ?? 4`, `session.p_measure_tool_rack_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/measure_tool_rack_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [measure_tool_rack_geometry.md](measure_tool_rack_geometry.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 583. Measure tool rack wraps as 'Measure tool' and 'rack' on the circle; the three rectangles show a single title and bottom exit. No proposed interval, Ball radius, travel fields or navigation appears. The incoming rack interval is particularly important because the settings page otherwise resembles a single-tool routine. The preview is not inventory telemetry. Proposal 1: panel · accept | p_measure_tool_rack_ball | Trace the visible root with a valid rack session and inspect parent filtering and resolved size. Allocate a plain growing form pane beside probe_preview at 800×480. Use paired label/value rows at 640×172 with a right exit strip; stack in the 256×144 and round safe areas. Keep all seven exact number_inputs, contrasting fill, edit cue and current bindings. | Restores the operator task while keeping presentation separate from preview availability. Proposal 2: key_value · revise | Measure tool rack | Use a literal Proposed tools key_value with bindings.value displaying both validated endpoints from the full keys. Resolve defaults 1 and 6 only for established rack context; distinguish missing, reversed or unavailable inputs without sorting or inferring a count. Place beside the wide title or preview; do not displace the first micro editor. | The actual keys are p_measure_tool_rack_rack_start and p_measure_tool_rack_rack_end. An untouched geometry form can display 1 and 6 without writing either session key, and the order semantics are unverified. Proposal 3: scroll_area · revise | Start uncertainty · mm | Use a named vertical fill viewport with a small gap, nonshrinking rows, unobscured scroll affordance and fade false where necessary. Keep the exact change events and the measure_tool_rack_extra.yaml push. Place a passive in-flow preview after the controls on restricted layouts. | A permanent fade is not reliable evidence of overflow and can obscure the last action. Proposal 4: footer · accept | Review | At 800×480 reserve a medium footer with labeled Back and Review actions. On short bars keep the same actions in a fixed side column; on round retain one bottom Back and keep Review reachable in the body. Preserve review.yaml push only. | Reduces hunting for the next decision without suggesting automatic rack measurement. Proposal 5: empty_state · accept | probe_preview | Replace unusable preview output with a small Preview unavailable message in that pane only. Preserve existing array stride and size guards and show geometry solely for the current rack draft. | Avoids mistaking absent or stale geometry for a safe rack plan. Checks/uncertainties: Follow measure_tool_rack_geometry.yaml → measure_tool_rack.yaml with defaults, equal endpoints, reversed ranges, sparse IDs and values 1/999. Compare the exact proposed interval at Review; no tool substitutions or automatic measurements. | Exercise ball radius 0.01–50, Search minimum 0.01 against 0.1 step, Feed 1–10000, positive retract and depth, negative Z, and zero uncertainty. | Inspect 800×480 summary and drawing fit, 640×172 actions, micro first row and two-line round title. Test swipe, wheel, keyboard entry, joystick, encoder and buttons through both pushes and return/resize. | Verify stale or malformed projection suppression and recovery with changed controller identity. Review must only navigate. | A rack inventory, endpoint ordering rules, projection freshness mechanism and actual body guards are not supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
