# Effective radius — screen design history

**Source:** [effective_radius.yaml](effective_radius.yaml) · ID `probe-effective-radius` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0e6eba04c8def28f83742892e5b8d46b6a1208753043a0a6afcba72c9692f4eb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Effective radius”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Effective radius`, `Ring size · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_effective_radius_ring_size ?? 20`, `session.p_effective_radius_ball ?? 1`, `session.p_effective_radius_travel ?? 15`, `session.p_effective_radius_feed ?? 60`, `session.p_effective_radius_retract ?? 2`, `session.p_effective_radius_safe_z ?? 0`, `session.p_effective_radius_depth ?? 4`, `session.p_effective_radius_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/effective_radius_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 568. Effective radius is fully readable on all four sizes, but Back is the sole visible interaction. The 800×480 center is blank, the 360 circle leaves its broad chord unused, and the 256×144 and 640×172 exits reserve substantial height. The eight source editors configure calibration; Ball radius is not the reported effective radius. Proposal 1: panel · accept | probe_preview | Diagnose the selected body and normal entry. Allocate a growing plain row on 800×480, editor left and meet-fit illustration right. On the short bar reserve right-side actions and on round/micro keep the drawing downstream of inputs. Never gate the editor on canvas contents. | Uses the available space for calibration rather than an oversized blank preview. Proposal 2: scroll_area · accept | p_effective_radius_ring_size | Restore a labeled vertical viewport for the existing eight centered number_input controls and Extra settings. Retain units, exact input, state keys, bounds and steps. Add a scroll cue and keep the first reference row visible. | Preserves precision and touch targets instead of compressing eight settings. Proposal 3: fieldset · accept | p_effective_radius_ball | Group Ring size · mm and Ball radius · mm under Reference dimensions with small gap, plain framing and equal growth where both values fit. Use only established validation text; confirm ring measurement convention before specifying diameter or radius. | Reduces transposition of two different reference values without inventing a calibration formula. Proposal 4: label · revise | probe_preview | Use label with text 'Setup preview', role label and tone foreground beside a valid projection. Keep original wrapping field captions and place a verified passive edit asset in separately reserved trailing space on the field surface, without adding a tap target or reducing digit clearance. | A label can supply the preview caption, but it cannot append a trailing edit glyph to a number_input. A leading label icon would not solve the field-affordance problem. Proposal 5: empty_state · accept | probe_preview | Render a small preview-specific explanation only when no validated illustration is available. If actual profile eligibility excludes calibration, expose the verified reason independently of the preview. | Removes uncertainty about whether calibration itself is unavailable. Proposal 6: footer · accept | root_1_0_17 | Expose Back and Review in a measured footer on 800×480. Use the side column on 640×172 and retain Back alone on the lower circle/micro footer, with Review following Extra settings in flow. | Makes the next step obvious without crowding the constrained sizes. Checks/uncertainties: Follow Calibration's effective_radius session write and push; compare direct and mismatched entry, actual ancestor visibility, and supported versus filtered hosts. | Check the 20 mm Ring size and 1 mm Ball radius defaults as proposed values, their respective 0.01–9999 and 0.01–50 ranges, and hundredths. Do not infer ring diameter or a calibration formula. | Test Search minimum 0.01 with a 0.1 step, Feed 1–10000 mm/min, positive retract/depth, signed Clearance Z and zero uncertainty. Check exact keyboard and adaptive entry, invalid values and cancellation. | Traverse by swipe, wheel, arrows, joystick, encoder and buttons to effective_radius_extra.yaml and review.yaml. Verify no execution, valid draft and focus restoration, and updated review after recovery. | Inspect plan drawing visibility, malformed and stale layer suppression, translated field labels, lower chord and wide footer action sizing in native and Wasm rendering. | No populated form, projection producer, ring convention or authoritative effective-radius result is provided. A meter, stat, heatmap or histogram would require additional real data not shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
