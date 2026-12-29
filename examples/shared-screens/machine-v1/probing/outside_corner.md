# Outside corner — screen design history

**Source:** [outside_corner.yaml](outside_corner.yaml) · ID `probe-outside-corner` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `98a2039870032655c96f866cec33fb86e39f6e46fe200086c30fe5619e4cca61` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Outside corner”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (15), `set_state` (15), `circle` (13), `text` (13), `number_input` (11), `repeat` (8), `button` (7), `container` (7), `canvas` (5), `rect` (4), `navigate` (2), `back` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Outside corner`, `Approach`, `X+ Y+`, `corner`, `X− Y+`, `X+ Y−`, `X− Y−`, `Gap · mm`, `Step x · mm`, `Step y · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`.
- Addressable binding references (sample): `(session.p_outside_corner_side ?? 0) == 0 ? "✓ X+ Y+" : "X+ Y+"`, `(session.p_outside_corner_side ?? 0) == 1 ? "✓ X− Y+" : "X− Y+"`, `(session.p_outside_corner_side ?? 0) == 2 ? "✓ X+ Y−" : "X+ Y−"`, `(session.p_outside_corner_side ?? 0) == 3 ? "✓ X− Y−" : "X− Y−"`, `session.p_outside_corner_gap ?? 4`, `session.p_outside_corner_step_x ?? 10`, `session.p_outside_corner_step_y ?? 10`, `session.p_outside_corner_ball ?? 1`, `session.p_outside_corner_travel ?? 15`, `session.p_outside_corner_feed ?? 60`, `session.p_outside_corner_retract ?? 2`, `session.p_outside_corner_safe_z ?? 0`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/outside_corner_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 586. Outside corner has a blank central editor and bottom Back at 800×480, 640×172, 256×144 and 360 round. This direct routine combines four signed approaches, eleven numeric inputs and two onward links. The four authored diagrams move the tip around an unchanged L, so they cannot be assumed to demonstrate the correct contacted faces. The operator needs to compare all four options before reviewing the geometry. Proposal 1: panel · accept | probe_preview | Diagnose root selection, final body visibility and measured height using a populated outside-corner fixture. Give the editor a growing plain pane beside the existing guarded preview at 800×480. On the bar reserve fixed right Back/Review space; on 256×144 and round use a single body column with appropriate chord insets. | Prioritizes setup over an otherwise empty workspace without making the preview a prerequisite for displaying fields. Proposal 2: radio · revise | Approach | Keep four diagrammed, labeled controls with one focus stop each. Prefer preserving the existing numeric buttons and adding a stable non-color selection marker if the glyph fails. Trial four radios only with distinct literal options, a shared screen bind, session-based selected comparisons and explicit select assignments 0–3. Keep drawings beside the associated hit and verify their physical orientation, including mirrored layouts. | Individual radios can be controlled through selected but cannot contain the existing canvases, and their overlay hit areas exclude sibling pictures. The original buttons already store the correct numeric choice and display a check. Proposal 3: fieldset · accept | p_outside_corner_gap | Group Gap, Step X and Step Y under Geometry · mm with persistent labels and centered contrasting exact entries. Keep all three ranges 0.01–9999 and step 0.01; retain the distinct draft keys. Leave Ball radius and subsequent probe inputs separately labeled with original units and limits. | Prevents confusing axis-specific geometry steps with the generic search distance. Proposal 4: select · revise | p_outside_corner_system | Keep the exact p_outside_corner_system editor with visible Proposed work system and G prefix. Trial a controlled select only for verified supported codes, with guarded G54–G59-to-integer change mappings, explicit invalid state and no conflicting unfinished editor. Do not issue a WCS command. | A second static six-option selector cannot provide live per-item capability filtering and has independent string state. Proposal 5: scroll_area · revise | Review | Use a labeled vertical fill viewport, small gaps, nonshrinking rows, fade false or measured trailing clearance. Preserve Extra settings then Review pushes and fixed Back; keep Review fixed only where it does not displace primary choices. | The fixed fade can cover the last of this unusually long form's controls. Proposal 6: empty_state · accept | probe_preview | Use a small Preview unavailable substitute only for confirmed absent or invalid outside-corner geometry. Retain valid optional-empty arrays, preserve existing length guards and discard stale imagery after approach changes. | Distinguishes missing preview from a verified safe route. Checks/uncertainties: Follow Corners → outside_corner.yaml, preserving probe_routine. Check 0 X+ Y+, 1 X− Y+, 2 X+ Y−, 3 X− Y−, repeat selection, invalid restored state and distinct focus. No jog requests. | Compare two-by-two wide options, bar layout, single-column micro and chord-safe round choices. Verify touch on caption/artwork, swipe without activation and complete physical traversal. | Exercise unequal X/Y steps and Gap 0.01–9999 by hundredths, radius, Search minimum, negative clearance and G54–G59. Verify outside_corner_extra.yaml and review.yaml retain all drafts and guards, with no replay after context change. | The actual approach convention, active frame, allowed systems, drawing-producer identity and cause of the missing form are unknown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
