# Eccentricity — screen design history

**Source:** [eccentricity.yaml](eccentricity.yaml) · ID `probe-eccentricity` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `746de4c8609c11d1ea6d215c5c7ffb50211c0f6217def07c412f292358852e29` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Eccentricity”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Eccentricity`, `Ring size · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_eccentricity_ring_size ?? 20`, `session.p_eccentricity_ball ?? 1`, `session.p_eccentricity_travel ?? 15`, `session.p_eccentricity_feed ?? 60`, `session.p_eccentricity_retract ?? 2`, `session.p_eccentricity_safe_z ?? 0`, `session.p_eccentricity_depth ?? 4`, `session.p_eccentricity_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/eccentricity_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 563. Eccentricity has the title and a bottom exit at all four sizes, but no reference fields, motion settings or diagram. The 800×480 gap is large enough that normal overflow is not a sufficient explanation; the 256×144 view has only a shallow body between header and Back. The Calibration route sets eccentricity, distinct from directional_calibration despite similar fields. Proposal 1: panel · accept | probe_preview | Check the conditional body and normal entry first. Restore a growing plain editor/preview row at 800×480, with a measured minimum for numeric labels and a meet-fit canvas. On the bar use compact rows and a right action column; on round and 256×144 place preview after the editor rows. | Makes settings usable independently of the drawing instead of dedicating an empty center to it. Proposal 2: scroll_area · accept | p_eccentricity_ring_size | Use one labeled vertical fill area for Ring size through Start uncertainty and Extra settings. Keep the existing number_input bounds, step, session state and adaptive entry; use contrasting filled fields with centered digits. | Retains exact input and access to every setting without arbitrary pages. Proposal 3: fieldset · revise | p_eccentricity_ball | Use a plain Reference dimensions fieldset with gap small and a row stack containing two measured equal-growing labeled fields on wide panels. Stack on the circle and bar when necessary; omit the extra legend on micro if it conceals Ring size. Do not add error_text without established validation and measured empty/error behavior. | The fieldset expands into a padded column, not an equal-width row, and binding an error prop creates an error node even when its expression yields an empty string. Proposal 4: footer · accept | root_1_0_17 | Place Back and Review as separate footer actions on wide rectangles; keep only Back on narrow round chord and Review immediately after Extra settings in the viewport. Use a side action stack where 172-pixel height is limiting. | Provides a clear next decision with less vertical loss than a universal footer. Proposal 5: empty_state · accept | probe_preview | Use a compact preview-only 'Preview unavailable' state if the producer supplies no usable geometry; keep all array length/divisibility guards. For a genuinely unsupported routine explain that separately in the body. | Eliminates ambiguous blank geometry without falsely reporting a result. Proposal 6: label · additional | probe_preview | Use a brief foreground 'Setup preview' caption beside the valid 120:100 canvas, with an accessible name identifying eccentricity geometry. Keep the caption and illustration together after the editors on constrained layouts. | Distinguishes a planned reference drawing from a measured offset or calibration result. Checks/uncertainties: Compare Calibration → eccentricity.yaml against direct or mismatched session entry across eligible consumers. Inspect the actual form ancestor and preview independently. | Test Ring size 0.01–9999 and Ball radius 0.01–50 in hundredths; exercise Search 0.01, Feed 1–10000, Retract 0.1–100, signed clearance, Depth and Start uncertainty without changing another routine's drafts. | Use swipe, wheel, keyboard, encoder, joystick and two-button traversal through eccentricity_extra.yaml and review.yaml. Check Back and resize restore the valid draft and position, with no machine request. | Check full and malformed projection layers, stale imagery after changing ring values, light/dark contrast and accessible bottom-chord controls. | No populated eccentricity projection, ring convention, cross-field validation or actual modal/review behavior can be verified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
