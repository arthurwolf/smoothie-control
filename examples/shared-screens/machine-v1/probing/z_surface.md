# Z surface — screen design history

**Source:** [z_surface.yaml](z_surface.yaml) · ID `probe-z-surface` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b2af030c22121aedf266c32a79b3a132285caa0a880fe74860590b89baf9458f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Z surface”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (11), `number_input` (10), `set_state` (10), `circle` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Z surface`, `X spot · mm`, `Y spot · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_z_surface_x_spot ?? 0`, `session.p_z_surface_y_spot ?? 0`, `session.p_z_surface_ball ?? 1`, `session.p_z_surface_travel ?? 15`, `session.p_z_surface_feed ?? 60`, `session.p_z_surface_retract ?? 2`, `session.p_z_surface_safe_z ?? 0`, `session.p_z_surface_depth ?? 4`, `session.p_z_surface_error ?? 3`, `session.p_z_surface_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/z_surface_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 644. All four simulated views show Z surface and bottom Back without any X spot, Y spot or setup field. The large rectangle has ample room for pair and planned diagram; 360 round has a single-line heading and a vacant middle chord. At 256×144 and 640×172 preserve a complete editable first row rather than the existing empty band. The zero spot defaults are proposals, not current X/Y observations. Neither an axis_pad nor a z_control is appropriate because both issue motion requests. Proposal 1: fieldset · accept | p_z_surface_x_spot | Group X spot and Y spot under Draft spot with mm visible at each field. Keep both signed −9999…9999 inputs and 0.01 precision; identify the verified reference frame without assuming the selected work system defines it. Never substitute actual axis readings for the draft. | Makes the intended location clear as a pair and prevents interpreting zero defaults as telemetry. Proposal 2: stack · accept | p_z_surface_y_spot | Use a stretched row stack with equal child grow and basis 0 for the two coordinates when both signed values, labels, units and edit hints fit. Switch to a tight column within the safe chord on smaller roots. | Supports comparing both coordinates together without sacrificing signed precision. Proposal 3: scroll_area · accept | p_z_surface_ball | Resolve the absent body gate and allocate one labeled vertical fill viewport for the spot group, remaining inputs and Extra settings. Keep exact entry, session handlers and contrasting field surfaces; place Back outside and test a right-hand exit on the short bar. | Restores all setup decisions while preserving one uninterrupted physical and touch traversal. Proposal 4: panel · accept | probe_preview | At 800×480 place the editor in a wider plain pane beside the existing 120:100 fit-meet canvas. Stack the preview below the location decision on the smallest panels; do not let an empty drawing consume the editor height. | Uses the wide space to cross-check a planned spot, rather than adding unsupported live data. Proposal 5: select · revise | p_z_surface_system | Retain p_z_surface_system 54–59 by 1 and its exact entry handler. Where the supported literal set is confirmed, offer a filled Draft work system picker with unique local bind, controlled text(session.p_z_surface_system ?? 54) and six guarded numeric change mappings. Identify invalid or unsupported saved targets locally; do not reinterpret X/Y as belonging to that frame without evidence. | A six-item select can display G-prefixed names, but the registry fixes item enablement at decode time and offers no exact numeric editor. Invalid nonempty keys can display no caption. Proposal 6: empty_state · accept | probe_preview | Use a small Surface preview unavailable replacement when no usable geometry is produced. Keep active setup controls and any established validation gates independent. | Distinguishes unavailable imagery from an absent surface configuration. Proposal 7: footer · accept | root_1_0_21 | On large rectangles keep Back and Review visible in a fixed labeled footer. On round use the bottom chord for Back alone, keeping Review in the scroll area; on the short bar use a measured right action column. Keep original push targets. | Preserves quick access to review without presenting it as executing a probe. Checks/uncertainties: Follow surfaces.yaml setting z_surface and pushing z_surface.yaml, then compare direct and unsupported profile entries across the eleven consumers. Inspect resolved root, ancestor visibility and actual shell/viewport dimensions. | Test both spot defaults, mixed signs, ±9999 and 0.01 increments. Confirm independent session writes, no use of live axes to initialize drafts and correct frame identification where provided. | Test radius 0.01–50, Search 0.01–500 by 0.1, feed units, negative clearance, zero uncertainty, work-system selection and cancellation. Check no motion, selection or offset requests. | At 800×480 check equal field widths and wide preview; at 640×172 verify the action column, and at 360 and 144p ensure both signed inputs can be revealed with units and hints. Test swipe, wheel, keyboard, rotary, joystick and two-button traversal through z_surface_extra.yaml and Review. | Check optional and malformed projection layers, no fabricated positions, Back restoration, resize, denial and recovery with changed session/epoch requiring fresh review. | The coordinate datum, target frame support, actual position channel and populated plan are not demonstrated. The reason for the blank body remains open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
