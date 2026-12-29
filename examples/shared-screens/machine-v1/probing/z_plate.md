# Z plate — screen design history

**Source:** [z_plate.yaml](z_plate.yaml) · ID `probe-z-plate` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7a408c5060de227157222280e49889007e0ddd2fda3346994c3a31d9a37714dc` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Z plate”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (11), `number_input` (10), `set_state` (10), `circle` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Z plate`, `Plate thickness · mm`, `Lift · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_z_plate_plate ?? 3`, `session.p_z_plate_lift ?? 10`, `session.p_z_plate_ball ?? 1`, `session.p_z_plate_travel ?? 15`, `session.p_z_plate_feed ?? 60`, `session.p_z_plate_retract ?? 2`, `session.p_z_plate_safe_z ?? 0`, `session.p_z_plate_depth ?? 4`, `session.p_z_plate_error ?? 3`, `session.p_z_plate_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/z_plate_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 642. Z plate has a compact single-line title and bottom Back on all four views, with no Plate thickness or Lift visible. The 800×480 workspace and round middle are empty, and on 256×144 and 640×172 an exit occupies much of the available height. Surfaces sets z_plate before the push. This is a draft with ten inputs; a Z jog control cannot substitute for Lift or Clearance Z, and the plain Z surface routine is not equivalent. Proposal 1: fieldset · revise | p_z_plate_plate | Use a small-gap plain Plate group on roomy roots, with explicit stretched field shells for Plate thickness and Lift. On constrained roots retain adjacent labels and fields without the repeated legend when necessary. Preserve thickness 0–100 and lift 0.01–9999 in 0.01 steps, including real zero thickness and independent fallbacks 3/10. | A second Plate legend beneath Z plate adds medium padding even in the plain fieldset, potentially pushing the first exact field below the micro viewport. Proposal 2: scroll_area · accept | p_z_plate_lift | Investigate the absent parent's conditions and viewport height. Use one labeled fill scroller for all ten authored inputs and Extra settings; preserve signed Clearance Z, units and change handlers. Keep Back outside and use a right-side exit on short landscape where feasible. | Restores first-entry usability and complete physical access without shrinking the later fields. Proposal 3: panel · accept | probe_preview | At 800×480 allocate a stretched plain editor pane beside the existing preview with a measured minimum editor width. Stack the preview after the plate group on compact roots if the required input area cannot fit beside it. | Supports comparison of the entered plate dimensions and the planned path with no artificial plot. Proposal 4: select · revise | p_z_plate_system | Keep p_z_plate_system integer input 54–59 and its original draft action. Where the supported fixed set is confirmed, add a labeled filled picker using literal keys '54'–'59', a distinct screen bind and controlled text(session.p_z_plate_system ?? 54). Guard numeric changes and show unsupported or invalid values explicitly. Never command a work-system change. | Select cannot bind an evolving supported-item list or provide the existing numeric text-entry route. A nonempty unmatched value can appear blank. Proposal 5: empty_state · accept | probe_preview | Use a small neutral Plate preview unavailable replacement only when usable drawing data is missing. Keep the editor present and retain existing operational guards. | Avoids mistaking the white workspace for a valid blank plan. Proposal 6: footer · accept | root_1_0_21 | Place Back and Review in a labeled fixed footer on roomy rectangles. On the circle reserve Back alone on its lower chord; retain Review in the scroll area or a measured short-bar action column. Preserve the existing navigation actions. | Makes the next decision available without a long scroll, while keeping it distinct from Z movement. Proposal 7: stack · additional | p_z_plate_retract | Keep the separate Retract and Clearance Z exact fields with their own persistent mm captions in a stretched small-gap group; do not merge them with Lift. | Preserves the distinction between the plate-specific lift, generic retract and signed clearance. Checks/uncertainties: Compare surfaces.yaml → z_plate.yaml against direct and unavailable entries across callers. Inspect resolved body and first complete thickness field on 144p, bar rail and round-safe hit bounds. | Exercise valid zero thickness, lift lower bound, radius hundredths, Search minimum/step, negative clearance, zero uncertainty, all frame choices and exact cancellation. | Test swipe, wheel, keyboard, encoder, joystick and two-button access through Work system, z_plate_extra.yaml and Review, with focus and scroll restored on return and resize. | Check current, partial, malformed and stale diagram layers, both themes and no inferred clearance. No motion or offset application on editing/navigation; renew downstream review after context changes. | The plate safety prerequisites, live frame support, projection producer and actual body layout are unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
