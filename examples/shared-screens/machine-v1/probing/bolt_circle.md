# Bolt circle — screen design history

**Source:** [bolt_circle.yaml](bolt_circle.yaml) · ID `probe-bolt-circle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e2e9a4c623667d71d0524e89ebf8412e419640290901320ae705d048e0f9bbba` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Bolt circle”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Bolt circle`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_bolt_circle_ball ?? 1`, `session.p_bolt_circle_travel ?? 15`, `session.p_bolt_circle_feed ?? 60`, `session.p_bolt_circle_retract ?? 2`, `session.p_bolt_circle_safe_z ?? 0`, `session.p_bolt_circle_depth ?? 4`, `session.p_bolt_circle_error ?? 3`, `session.p_bolt_circle_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/bolt_circle_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [bolt_circle_geometry.md](bolt_circle_geometry.md).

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

Catalogue case 546. The 800×480 Bolt circle preview has a large empty working area and bottom Back. The 360 circle, 256×144 and 640×172 similarly omit the eight settings, Review, Extra settings and diagram. This is not a proven empty pattern. The companion geometry source supplies count, pitch, hole diameter, first angle and direction, making a compact draft-pattern summary plausible. The canvas supports up to 24 hole ellipses but only 12 path segments; it cannot be assumed to depict a complete sequence. A donut chart, heatmap or arbitrary radial gauge would communicate different data. Proposal 1: panel · accept | probe_preview | Check selected body, capability filtering and nonzero bounds after entering from bolt_circle_geometry. Place a growing form panel next to the fit-meet preview on 800×480 and, if measured width permits, the bar. On round and 256×144 give entry rows priority and move preview below. Keep Back outside and a right action column on the bar. | Restores the missing working region while allowing pattern inspection on wide displays. Proposal 2: key_value · accept | probe_preview | Add a Pattern pair displaying the validated current session hole count and pitch diameter with mm, stacked on narrow layouts. Bind to the bolt-circle geometry state, not measured data; show an explicit missing-context value when that state cannot be established. | Lets the operator detect an unintended pattern before Review without returning to geometry. Proposal 3: scroll_area · accept | p_bolt_circle_ball | Make the edit column one labeled vertical fill viewport, retaining all exact inputs, centered contrasting readouts and units. Keep Extra settings and Review as independent push buttons, outside scrolling where they fit, otherwise at the end. Keep variant-specific scroll context. | Every prerequisite remains reachable without pagination or smaller targets. Proposal 4: select · revise | p_bolt_circle_system | Retain p_bolt_circle_system number_input, default 54, bounds 54–59 step 1 and its original draft-to-session write. If an additional picker proves useful, offer a six-key select with explicit integer conversion and controlled session display; show unsupported values honestly. No machine frame-change request. | Replacing the numeric G-system editor would remove exact input and alter the draft type. The six allowed targets are not the nine possible active-system reports. Proposal 5: empty_state · revise | probe_preview | Use a local small Preview unavailable state only after checking the projection producer and routine/draft correspondence. Preserve independent shape guards and fit:meet. Keep the editor available even if the sketch is absent or partial. | The presence of a valid-length holes array does not establish the current pattern or whether omitted layers are intentionally unused. Checks/uncertainties: Enter from bolt_circle_geometry with a valid session. For the Pattern pair check session.p_bolt_circle_bolts is an integer 3–24 and p_bolt_circle_pitch is 6–200 mm; label as planned, not measured. Do not infer initialized context merely from defaults. | Exercise radius 0.01–50, search minimum 0.01 step 0.1, feed 1–10000, retract, signed clearance ±9999, depth, uncertainty zero and all six systems. Verify exact drafts survive Extra settings and Review. | Check 3/6/24-hole projections, missing optional layers, malformed arrays and edited direction; no fabricated path or report. | Test physical and touch focus reveal, resize, fixed Back, short-bar columns and all shared consumers. No machine request on entry, editing or navigation. | The selected root, complete routine state, preview generation and path-coverage semantics are not shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
