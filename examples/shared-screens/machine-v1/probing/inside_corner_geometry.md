# Inside corner — screen design history

**Source:** [inside_corner_geometry.yaml](inside_corner_geometry.yaml) · ID `probe-inside-corner-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `556ed5438fc4b728d11b1abce376302800005065fb27f98e68fab622d3c0185b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Inside corner”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (23), `circle` (13), `repeat` (8), `container` (7), `button` (6), `set_state` (6), `canvas` (5), `rect` (4), `text` (4), `number_input` (2), `back` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Inside corner`, `Approach`, `X+ Y+`, `pocket`, `X− Y+`, `X+ Y−`, `X− Y−`, `Width · mm`, `Height · mm`, `Probe settings`, `Back`.
- Addressable binding references (sample): `(session.p_inside_corner_side ?? 0) == 0 ? "✓ X+ Y+" : "X+ Y+"`, `(session.p_inside_corner_side ?? 0) == 1 ? "✓ X− Y+" : "X− Y+"`, `(session.p_inside_corner_side ?? 0) == 2 ? "✓ X+ Y−" : "X+ Y−"`, `(session.p_inside_corner_side ?? 0) == 3 ? "✓ X− Y−" : "X− Y−"`, `session.p_inside_corner_width ?? 28`, `session.p_inside_corner_height ?? 20`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/inside_corner.yaml`.

Direct incoming source references (1, not a reachability claim): [corners.md](corners.md).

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

Catalogue case 579. Inside corner geometry looks identical to its settings page in the four idle captures: title, empty body and bottom Back. The source actually provides four signed approach choices, Width, Height, a continuation and a plan. All four small drawings show the tip outside a closed rectangle; their placement should be validated before presenting them as internal approach diagrams. Proposal 1: panel · accept | probe_preview | Trace the selected YAML root, parent visibility and measured bounds with a populated routine fixture. Allocate a growing plain body below the title; at 800×480 put the form beside the existing fit:meet canvas. At 640×172 reserve a right exit strip; use a single column on 256×144 and the round safe chord. Preserve the existing guards and Back. | Restores useful space without coupling editing to preview generation; fixed responsive panes are simpler than a splitter. Proposal 2: radio · revise | Approach | Retain the four original signed buttons and their numeric session assignments as the baseline. Trial four radio nodes only if a distinct shared screen bind, unique literal options, individual selected comparisons and select assignments preserve one clearly labeled hit per option. Keep pictures passive beside the radio and verify that the entire intended target is usable. Correct internal-tip geometry only from the actual approach convention. | An individual radio accepts selected and select, but has no canvas slot. Its transparent hit button covers only the radio root, not a sibling drawing. Four default radios also add a second string state to the existing integer source. Proposal 3: fieldset · revise | p_inside_corner_width | Keep Width · mm and Height · mm on the individual fields, preserving accessible units, original 28 and 20 defaults, 0.01–9999 ranges and hundredth steps. Use a compact Dimensions group only where it does not displace the primary choice. | A shared mm legend can scroll away from a focused Height field and a plain fieldset still adds padding. Proposal 4: scroll_area · revise | root_1_0_9 | Use a single named fill viewport with measured trailing clearance or fade false, unshrunk choice and editor rows and a visible scroll cue. Keep root_1_0_9 before the preview and Back outside. | The fade is a fixed bottom overlay and can cover the continuation or a passive diagram. Proposal 5: empty_state · accept | probe_preview | In the preview region alone show a small actionless Preview unavailable state when the validated geometry producer has no usable output; distinguish an invalid draft where known. Do not interpret an optional empty holes or sphere array as failure. | Explains missing visualization without inventing a probe position or disabling valid editing. Checks/uncertainties: Verify 0 X+ Y+, 1 X− Y+, 2 X+ Y− and 3 X− Y−, including absent default 0, invalid state, repeat selection, nonzero restoration and mirrored layouts without reversing machine signs. | Compare a 2×2 wide arrangement with single-column micro/round and a bar exit rail. Check signed glyphs and selection independently of focus and hue, including touch on diagrams and physical traversal. | Test unequal dimensions, zero rejection, keyboard cancellation, resize, inside_corner.yaml push and Back. Confirm no motion, stale plan or invented internal direction. | No projection producer, approach coordinate convention or populated hit geometry is supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
