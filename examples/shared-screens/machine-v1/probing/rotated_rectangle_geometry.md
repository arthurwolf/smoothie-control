# Rotated rectangle — screen design history

**Source:** [rotated_rectangle_geometry.yaml](rotated_rectangle_geometry.yaml) · ID `probe-rotated-rectangle-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4e2dfb92c23fd702a5bf686f6eb377d8d6dca7217f54ac25b853e65762da6eed` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Rotated rectangle”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `text` (4), `container` (3), `line` (3), `number_input` (3), `set_state` (3), `button` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Rotated rectangle`, `Angle · °`, `Width · mm`, `Height · mm`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_rotated_rectangle_angle ?? 0`, `session.p_rotated_rectangle_width ?? 28`, `session.p_rotated_rectangle_height ?? 20`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/rotated_rectangle.yaml`.

Direct incoming source references (1, not a reachability claim): [alignment.md](alignment.md).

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

Catalogue case 607. The 800×480, 640×172 and 256×144 captures show Rotated rectangle above blank space and bottom Back; the circle wraps its title over two lines. No Angle, Width, Height, Probe settings or schematic appears. Although there is only one onward push, three independent geometry drafts make this a real decision rather than a bypass candidate. A knob would obscure the distinction between signed −360° and +360°; the primitive exact input is preferable. Proposal 1: panel · accept | p_rotated_rectangle_angle | Check resolved root and visibility through the routine entry. Restore a growing geometry panel with exact Angle, Width, Height and the existing Probe settings push. At 800×480 put the fit-meet canvas alongside; on 640×172 use compact rows and a separate right exit. Stack on micro and round. | Makes the primary geometry decision visible while retaining the distinct settings route. Proposal 2: fieldset · revise | p_rotated_rectangle_width | Use a plain fieldset with gap small and an explicit row stack of equal-growing labeled width/height shells on roomy roots. On short or narrow layouts use aligned shells directly if the legend displaces Angle or an entire input. Preserve both hundredth-mm editors and their draft events. | Dimensions is a valid grouping, but fieldset is a vertical container with medium padding and no size prop; a plain variant does not remove that overhead or create equal columns. Proposal 3: label · accept | root_1_0_0 | Use a foreground 'Angle · °' label paired with the signed integer input. If confirmed by the routine, name the positive rotation convention briefly; never normalize signs or silently wrap ±360. | Retains exact intent that a circular knob could obscure. Proposal 4: scroll_area · revise | root_1_0_6 | Use a named vertical fill scroll_area only in overflowing layouts, with no second vertical scrolling panel. Disable the fade where it masks controls. Keep Probe settings after the fields and make the drawing reachable by physical scrolling, with Back stationary. | A default fade is drawn even when the final item is fully scrolled into place. A trailing passive drawing also needs a physical reading path. Proposal 5: empty_state · revise | probe_preview | Determine current drawability independently from editing eligibility and retain all count/stride guards. Use a small neutral Preview unavailable in place of the drawing only; show a task-wide limitation only when independently confirmed. | Optional empty projection layers are not equivalent to an invalid rectangle. Proposal 6: heading · additional | root_0 | Distinguish Rotated rectangle geometry from its following Probe settings destination, using a compact measured heading on 144p and a centered two-line treatment on round. | The two supplied routes otherwise paint the same title and exit. Checks/uncertainties: Compare intended entry and direct entry with valid and missing routine context; inspect parent allocation at the four sizes and variant cutovers. | Exercise signed angles −360, −1, 0, 1 and 360, unequal 0.01–9999 dimensions and zero rejection. Check no normalization, field crossover or fabricated rotation convention. | Check touch, wheel, keyboard, rotary, joystick and buttons; push rotated_rectangle.yaml once, return with field focus, geometry and scroll retained. Verify no machine request. | Compare valid, empty, partial and malformed drawing layers in both themes. | The positive-angle reference, preview producer and cause of the blank editor are not supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
