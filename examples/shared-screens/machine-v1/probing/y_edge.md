# Y edge — screen design history

**Source:** [y_edge.yaml](y_edge.yaml) · ID `probe-y-edge` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b901c24e3a1efe4544217d22ed99eb099dd90bd6647dae5e2da11510f2c1e7ea` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Y edge”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (11), `set_state` (11), `text` (11), `line` (9), `number_input` (9), `repeat` (8), `button` (5), `container` (5), `rect` (4), `canvas` (3), `navigate` (2), `back` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Y edge`, `Approach`, `Y+`, `(session.p_y_edge_side ?? 0) == 0 ? "✓ Y+" : "Y+"`, `edge`, `Y−`, `(session.p_y_edge_side ?? 0) == 1 ? "✓ Y−" : "Y−"`, `Gap · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`.
- Addressable binding references (sample): `(session.p_y_edge_side ?? 0) == 0 ? "✓ Y+" : "Y+"`, `(session.p_y_edge_side ?? 0) == 1 ? "✓ Y−" : "Y−"`, `session.p_y_edge_gap ?? 4`, `session.p_y_edge_ball ?? 1`, `session.p_y_edge_travel ?? 15`, `session.p_y_edge_feed ?? 60`, `session.p_y_edge_retract ?? 2`, `session.p_y_edge_safe_z ?? 0`, `session.p_y_edge_depth ?? 4`, `session.p_y_edge_error ?? 3`, `session.p_y_edge_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/y_edge_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 640. Y edge and bottom Back are the only visible controls at 800×480, 360 round, 256×144 and 640×172. Approach and Gap are absent. The supplied picture_side0 and picture_side1 drawing coordinates are identical to the X-edge pair, with left/right tip displacement, not a demonstrated Y axis convention. Choosing Y+/Y− is an inert draft selection; a joystick or axis_pad would change the task into movement. Proposal 1: segmented_control · revise | root_1_0_1_0 | Keep a visible Approach caption and explicit Y+ and Y− item texts. Use a unique local string bind, controlled text(session.p_y_edge_side ?? 0) for recognized values and guarded mappings '0'→0 and '1'→1. Show invalid values separately; preserve a noncolor selection cue or retain the original checkmarked buttons. | The component does not draw its group label or offer separate per-item accessible-name props. Its empty selection visually defaults to item one, and the border alone may be insufficient to distinguish selection from focus. Proposal 2: stack · revise | picture_side1 | Confirm the actual projection and sign convention before reusing either canvas. Show accurately oriented diagrams with explicit Y identity, aligned to measured segment centers; if unsupported, retain signed selectable labels and the validated plan without misleading thumbnails. Do not reverse physical direction for mirrored language layout. | Equal external picture cells need not match segment widths. The same left/right graphics on X and Y risk suggesting the wrong physical motion. Proposal 3: select · revise | p_y_edge_system | Retain p_y_edge_system 54–59. Offer a filled Draft work system select only for verified literal choices, using a separate local string choice, controlled text(session.p_y_edge_system ?? 54) and explicit guarded numeric changes. Report invalid stored IDs without silently selecting another. | The static select item list cannot dynamically filter unsupported work systems, and the control does not provide exact numeric entry. Proposal 4: scroll_area · accept | p_y_edge_gap | Diagnose hidden or collapsed ancestors. Restore a vertical fill area starting at Approach and Gap, preserve all nine exact field bindings and units, and keep Extra settings and Review reachable below. Reserve a fixed Back outside, testing a right exit on short panels. | Recovers the entire workflow without shrinking labels or introducing page controls. Proposal 5: panel · accept | probe_preview | Use a stretched plain row on 800×480 with the wider editor beside the guarded fit-meet canvas. Stack the illustration in the scrolling area on smaller roots where the side-by-side view would damage input fit. | Keeps the Y plan available while editing instead of dedicating the whole body to an empty canvas. Proposal 6: empty_state · accept | probe_preview | Show Y-edge preview unavailable in the preview region when the geometry is absent or unusable, with a specific cause only when available. Preserve valid setup and navigation guards. | Explains absence without inventing path or position data. Checks/uncertainties: Follow surfaces.yaml's y_edge assignment and push; compare direct, initialized and unavailable-axis fixtures across all applicable consumers. Inspect body guards and size selection. | Test Y+/Y−, invalid and restored side, X/Y session isolation, native minus glyph and diagram correspondence in both themes and mirrored layouts. | Check Gap and radius hundredths, Search 0.01 minimum, negative clearance and work-system cancellation. Verify no motion, offset or frame command. | Exercise swipe, wheel, keyboard, rotary, joystick and buttons to initially hidden y_edge_extra.yaml and review.yaml pushes, Back and resize. Check first decision at 144p, round chord and bar rail. | The physical Y projection, supported axis and frame set, actual preview freshness and populated layouts cannot be established from the idle images.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
