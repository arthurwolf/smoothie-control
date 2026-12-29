# Slot centre — screen design history

**Source:** [slot_centre.yaml](slot_centre.yaml) · ID `probe-slot-centre` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `261035402919a07b98e18b8a126a4c34948d569fa9f8df801ff4e32f697e7b0f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Slot centre”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (13), `circle` (11), `set_state` (11), `text` (11), `number_input` (9), `repeat` (8), `button` (5), `container` (5), `rect` (4), `canvas` (3), `navigate` (2), `back` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Slot centre`, `Across`, `(session.p_slot_centre_across ?? 0) == 0 ? "✓ X" : "X"`, `slot`, `(session.p_slot_centre_across ?? 0) == 1 ? "✓ Y" : "Y"`, `Slot · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`.
- Addressable binding references (sample): `(session.p_slot_centre_across ?? 0) == 0 ? "✓ X" : "X"`, `(session.p_slot_centre_across ?? 0) == 1 ? "✓ Y" : "Y"`, `session.p_slot_centre_slot ?? 16`, `session.p_slot_centre_ball ?? 1`, `session.p_slot_centre_travel ?? 15`, `session.p_slot_centre_feed ?? 60`, `session.p_slot_centre_retract ?? 2`, `session.p_slot_centre_safe_z ?? 0`, `session.p_slot_centre_depth ?? 4`, `session.p_slot_centre_error ?? 3`, `session.p_slot_centre_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/slot_centre_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 611. Slot centre and the bottom Back are clear across 800×480, 360 round, 256×144 and 640×172, but no Across choice, Slot field or proposed drawing appears. The two authored thumbnails use the same rectangular outline with a tip at the upper left or upper right; that difference alone does not demonstrate X versus Y orientation. Selecting an axis is a draft decision, not jogging. The three visible-choice controls in other probe editors support comparison, but the active segmented_control cannot contain canvases. Proposal 1: segmented_control · revise | root_1_0_1_0 | Use an outlined horizontal selector only for a verified two-axis case, retain a visible Across caption and a distinct local bind key, and guard change mappings '0'→0 and '1'→1. Bind the restored validated session choice, show invalid state explicitly, and use independently guarded existing buttons when eligibility differs. Do not derive axis direction from tip position. | Segmented_control supports literal items and an accessible group label, not an illustrated slot or runtime per-item filtering. Its empty selection defaults visually to the first choice, which could misrepresent an unavailable axis. Proposal 2: select · revise | p_slot_centre_system | Retain exact p_slot_centre_system 54–59. Offer the filled picker only for a verified static set, using a separate local key, text(session.p_slot_centre_system ?? 54) and six guarded numeric mappings. Preserve host validation and distinguish target from active frame. | A select does not support a live items binding and can appear blank for an unrecognized key. Proposal 3: panel · accept | p_slot_centre_slot | Investigate the absent selected body. Restore a growing panel with Across first, then the labeled slot quantity and Probe ball radius, remaining exact motion inputs and original pushes. Use a separate fit-meet drawing alongside at 800×480; use a right Back rail at 640×172 and a single flowing column on micro and round. | Keeps the principal directional decision visible with its geometry. Proposal 4: scroll_area · revise | root_1_0_22 | Use one labeled vertical fill viewport with nonshrinking rows, visible continuation cue and fade false where needed. Keep Back fixed and the original slot_centre_extra.yaml and review.yaml pushes. | The fade is always present when enabled and can obstruct the last action. Proposal 5: empty_state · revise | probe_preview | Use current projection validity for a local small empty_state. Show a separate confirmed Across limitation only when the profile actually excludes the operation; keep other eligible editors and the exit. | A missing preview is not evidence of missing axes or a disabled operation. Proposal 6: stack · additional | picture_across0 | Keep both source canvases in paired, equal-width shells above or beside their signed axis labels only after confirming the projection convention; preserve the 52:44 fit and noninteractive treatment. | Maintains schematic association without embedding unsupported children in the picker. Checks/uncertainties: Inspect initialized versus direct entry, all shared profiles and zero/one/two eligible axes. Check restored, invalid and reselected numeric side choices. | Test slot 0.01–9999, ball radius 0.01–50, negative clearance, zero uncertainty and all target systems. Verify no machine requests. | Check touch and physical focus versus selection, popup dismissal, round chords, bar rail, micro first decision, both pushes and Back/resize restoration. | The Slot quantity, axis eligibility contract, artwork orientation and preview producer are not established by the blank views.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
