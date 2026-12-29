# Surface inclination — screen design history

**Source:** [surface_inclination.yaml](surface_inclination.yaml) · ID `probe-surface-inclination` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0b6e206c05543ebbc806c9c3590298d8eebe58562f0a318c1e9187fee9f5d73e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Surface inclination”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `text` (8), `number_input` (7), `set_state` (7), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Surface inclination`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_surface_inclination_ball ?? 1`, `session.p_surface_inclination_travel ?? 15`, `session.p_surface_inclination_feed ?? 60`, `session.p_surface_inclination_retract ?? 2`, `session.p_surface_inclination_safe_z ?? 0`, `session.p_surface_inclination_depth ?? 4`, `session.p_surface_inclination_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/surface_inclination_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [surface_inclination_geometry.md](surface_inclination_geometry.md).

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

Catalogue case 617. Surface inclination wraps cleanly on the 360 top chord, while the three rectangular captures show the heading on one line. Only bottom Back is visible; all seven exact inputs, Extra settings, Review and the schematic are absent, even at 800×480. The geometry predecessor supplies two millimetre grid dimensions, but those drafts are not measured inclination. A leveling_heatmap, histogram or line chart would incorrectly suggest measured heights or a series. Proposal 1: scroll_area · revise | p_surface_inclination_ball | Trace surface_inclination_geometry.yaml's push and actual session context, then give a measured nonzero body to a labeled vertical fill scroll_area with small gaps and nonshrinking exact field shells. Use fade false where it obscures content, preserving a visible overflow cue and the original Extra settings push. | A fixed fade can obscure the last readable row, and the ancestor layout and initialization have not been supplied. Proposal 2: panel · accept | probe_preview | At 800×480 use a growing plain row panel with a bounded form viewport and separate fit-meet drawing. At 640×172 put the exit/action rail at right and retain the drawing only beside the form if readable; stack it after the editable content on 256×144 and round. Preserve guarded layers and named probe context. | Exposes the planned path beside settings on wide panels without sacrificing the first compact editor. Proposal 3: heading · accept | root_0 | Name the step Probe settings with Surface inclination as context. On the round root center a compact heading and use the second line for routine identity rather than an ambiguous repeated geometry title. | Clarifies arrival and Back destination without adding a breadcrumb trail. Proposal 4: key_value · revise | probe_preview | Use a read-only key_value with label Draft grid and a bounded value containing X and Y mm, sourced from validated effective geometry values, including authored defaults only when the routine context establishes them. Use layout_mode stacked on narrow roots; distinguish a missing context from an invalid value. | The geometry inputs have fallbacks 32 and 24; raw session keys can be absent even after a valid default-only visit. Grid not set may therefore misrepresent the effective draft. Proposal 5: empty_state · accept | probe_preview | Show a small Preview unavailable title only in place of an unusable drawing, using explicit producer validity or validated drawable layers. For an actually unavailable routine, retain the task name and display the verified reason separately. | Distinguishes missing preview data from the inability to set probe parameters. Proposal 6: footer · revise | root_1_0_15 | Place the original Back and Review in a labeled fixed footer with explicit target minima where both fit. Use a right action column on 640×172, one lower-chord Back on 360 and body-end Review on 144p if needed. Preserve history Back and the review.yaml push, not a Check request. | The footer does not automatically give two action buttons equal usable width or reserve their value context. Checks/uncertainties: Compare direct entry and the grid editor's forward push on all eligible hosts, checking selected roots, wide pane bounds, bar width and the first complete radius row. | Test radius 0.01–50, Search 0.01–500 by 0.1, feed in mm/min, signed clearance, positive depth and zero uncertainty. Check unequal grid dimensions including default-only values. | Exercise swipe, wheel and keyboard/encoder/joystick/button traversal through surface_inclination_extra.yaml and Review; preserve drafts and scroll after resize and recovery. | Check stale, partial and malformed projection arrays against a labeled valid plan. Verify no actuation or invented inclination. | The render does not expose a populated plan, projection refresh contract or eligibility predicates. Default propagation into Review needs confirmation.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
