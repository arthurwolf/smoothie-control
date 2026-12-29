# Edge angle — screen design history

**Source:** [edge_angle_geometry.yaml](edge_angle_geometry.yaml) · ID `probe-edge-angle-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `75d2470c412c138979d5cc945b32e58ce243d35fee97ba054fba9d8c0ba98982` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Edge angle”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `container` (3), `line` (3), `text` (3), `button` (2), `number_input` (2), `set_state` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Edge angle`, `Angle · °`, `Line span · mm`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_edge_angle_angle ?? 0`, `session.p_edge_angle_line_span ?? 20`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/edge_angle.yaml`.

Direct incoming source references (1, not a reachability claim): [alignment.md](alignment.md).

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

Catalogue case 567. Edge angle and bottom Back are visible at 800×480, 640×172, 256×144 and 360 round. Angle, Line span and Probe settings are absent even though the authored defaults are available independently of the drawing. The focus should be the exact signed orientation and physical span, not a rotary approximation or actuator. Proposal 1: heading · accept | root_0 | Identify Edge angle geometry distinctly from the subsequent Probe settings view; center the compact heading on round and avoid a second tall title on bars. | Makes the operator's current decision explicit without a multistep navigator. Proposal 2: panel · accept | probe_preview | Trace the missing layout branch. At 800×480 use a growing row with a measured editor pane and independent 120:100 meet preview. At 640×172 try an inline editor pair with Back in a right column; at 360 round and micro prioritize geometry before the drawing. | Restores both geometry fields without sacrificing them to the preview. Proposal 3: stack · accept | p_edge_angle_angle | Group Angle · ° and Line span · mm with their contrasting, centered number_input fields, followed by the original Probe settings button. Use equal growth in a row only when both labels and signed digits fit, otherwise stack with small gaps. | Makes the geometry and continuation readable as a single operation. Proposal 4: scroll_area · revise | root_1_0_4 | Give the constrained body one explicitly bounded vertical fill viewport with a descriptive a11y.label, measured field minima and the Probe settings push before the passive canvas. Center a short fitting group only when its first row remains accessible; use start alignment on overflow. | Content sizing uses auto basis with no growth. It can work for a short group but is less predictable when a preview and two editors compete with the fixed exit. Proposal 5: empty_state · accept | probe_preview | Show a small local Preview unavailable state only when the actual geometry data cannot be drawn. Preserve all existing array guards and do not infer a live orientation. | Explains missing geometry instead of leaving an unexplained white pane. Checks/uncertainties: Inspect normal entry, missing routine context and eligible profile at each size. Check the 640×172 editor pair with visible degree and millimetre symbols, and the 360 first/last chord bounds. | Test −360, −1, 0, 1 and 360 without normalization; Line span 0.01, unequal decimals and 9999 mm. Retain fallback 0° and 20 mm as drafts, not telemetry. Check invalid input and cancel. | Verify a current illustration for both angle signs and a changed span. Preserve all length and stride guards; no synthetic orientation or stale marker. | Use touch swipe, pointer wheel, keyboard, rotary, joystick and two-button focus to root_1_0_4; confirm exactly one push to edge_angle.yaml, no machine request, and restored values, focus and scroll on Back and resize. | The shell does not show the active layout branch, actual numeric hit areas, projection ownership or supported angle coordinate convention.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
