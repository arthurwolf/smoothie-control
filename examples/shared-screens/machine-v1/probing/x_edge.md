# X edge — screen design history

**Source:** [x_edge.yaml](x_edge.yaml) · ID `probe-x-edge` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `41a363c9fe17d5f4d0c10f5f10bf4451bec6c40a0c7745644b01119e5517fb11` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “X edge”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (11), `set_state` (11), `text` (11), `line` (9), `number_input` (9), `repeat` (8), `button` (5), `container` (5), `rect` (4), `canvas` (3), `navigate` (2), `back` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `X edge`, `Approach`, `X+`, `(session.p_x_edge_side ?? 0) == 0 ? "✓ X+" : "X+"`, `edge`, `X−`, `(session.p_x_edge_side ?? 0) == 1 ? "✓ X−" : "X−"`, `Gap · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`.
- Addressable binding references (sample): `(session.p_x_edge_side ?? 0) == 0 ? "✓ X+" : "X+"`, `(session.p_x_edge_side ?? 0) == 1 ? "✓ X−" : "X−"`, `session.p_x_edge_gap ?? 4`, `session.p_x_edge_ball ?? 1`, `session.p_x_edge_travel ?? 15`, `session.p_x_edge_feed ?? 60`, `session.p_x_edge_retract ?? 2`, `session.p_x_edge_safe_z ?? 0`, `session.p_x_edge_depth ?? 4`, `session.p_x_edge_error ?? 3`, `session.p_x_edge_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/x_edge_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 638. The idle CNC views contain X edge and a lower Back only, from 800×480 through the 360 circle and the 256×144 and 640×172 rectangles. The authored Approach buttons carry checkmarks and set numeric side 0/1; the two schematics change tip position from x=7 to x=46 while keeping the same outline. These are proposal choices, not signed jogging commands. Recover the missing body before judging control density. Proposal 1: segmented_control · revise | root_1_0_1_0 | Retain the visible Approach heading. Use an outlined two-item group with explicit local bind x_edge_side_choice and controlled text(session.p_x_edge_side ?? 0) for validated values. Guard change mappings '0'→0 and '1'→1. Preserve X+ and X− exactly, supplement selected state with a textual cue if contrast is insufficient, and show invalid imported choice explicitly. | Segmented_control's accessible label is not painted, the generated buttons use item text as their names and its highlight is a translucent border rather than a checkmark. A replacement must not lose the signed cue or silently select the first option on invalid data. Proposal 2: stack · revise | picture_side0 | Compare segment centers with the two 52:44 fit-meet drawings in measured shells. If alignment or association fails, retain one individually labeled button per illustrated approach tile rather than presenting detached pictures. Keep both graphics noninteractive and verify the sign convention before changing artwork. | Segment cells have grow 1 but no zero basis; their widths can follow their caption measurements. A separate equal-width picture row does not guarantee alignment. Proposal 3: select · revise | p_x_edge_system | Keep p_x_edge_system 54–59 integer entry. Where a fixed supported set is verified, use a filled Draft work system select with a unique string bind and explicitly guarded numeric change mappings. Reflect the effective session value and show invalid or unsupported targets locally without frame activation. | Select cannot filter a dynamic option collection and cannot replace the original exact numeric editor. Proposal 4: scroll_area · accept | p_x_edge_gap | Resolve the disappearing body before changing density. Place approach first, followed by Gap, radius and all remaining labeled exact fields, then Extra settings and Review in one vertical fill area. Keep Back fixed and use a right exit on short landscape if measured to fit. | Recovers the first decision and maintains access to the offscreen routes. Proposal 5: panel · accept | probe_preview | On 800×480 use a plain growing row with the editor and separate preview pane. Give the editor a usable minimum width; put the preview in the continuous form on constrained variants. Preserve all guard and drawing expressions. | Allows the operator to compare selected side and planned geometry without sacrificing precision. Proposal 6: empty_state · accept | probe_preview | Show a small X-edge preview unavailable state only when no usable drawing exists. Keep approach and draft edits available subject to existing guards. | Distinguishes unavailable planning data from a blank route. Checks/uncertainties: Trace surfaces.yaml setting x_edge before its push. Test profile eligibility, direct opening and changed context, including machines without a supported X probe. | Test both sides, restored X−, invalid stored values, selection versus focus, sign glyphs and mirrored artwork. Verify no jog or probe request. | Test gap 0.01–9999, Search minimum/step, negative clearance and all frame selections. Navigate through x_edge_extra.yaml and review.yaml, retaining exact edits, scroll and focus. | Check touch swipe, wheel, keyboard, rotary, joystick and two-button reveal, particularly Approach on 144p and the bar exit. Compare valid, missing and stale projection layers. | The actual physical approach convention, dynamic work-system support, populated layout and preview producer are unresolved.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
