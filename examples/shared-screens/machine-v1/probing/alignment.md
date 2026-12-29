# Alignment — screen design history

**Source:** [alignment.yaml](alignment.yaml) · ID `probe-alignment` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cdf5c7d5351c7f3c2258f850defec3403f0a47e2b22b962059c80a4f55307150` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Alignment”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (19), `circle` (11), `container` (7), `button` (6), `canvas` (5), `navigate` (5), `set_state` (5), `back` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Alignment`, `Edge angle`, `edge`, `Rotated rectangle`, `box`, `Two-hole alignment`, `pattern`, `Surface inclination`, `plane`, `Angled slot`, `slot`, `Back`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/edge_angle_geometry.yaml`, `shared/machine-v1/probing/rotated_rectangle_geometry.yaml`, `shared/machine-v1/probing/two_hole_alignment_geometry.yaml`, `shared/machine-v1/probing/surface_inclination_geometry.yaml`, `shared/machine-v1/probing/angled_slot_geometry.yaml`.

Direct incoming source references (1, not a reachability claim): [groups.md](groups.md).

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

Catalogue case 539. Alignment paints only the heading and Back in all four simulations. At 800×480 the wide Back strip immediately follows the title and leaves almost the entire body blank; the same collapse appears on 360 round, 256×144 and 640×172. Five authored routine choices exist, so this is not a demonstrated empty list and not an ordinary continuation below a scroll edge. The supplied diagrams also need independent review: Rotated rectangle draws an axis-aligned outline, and Two-hole alignment draws one ring with four points. No matching Angled slot picture is shown. A generic chart or leveling_heatmap would misrepresent these operation-specific geometries. Proposal 1: panel · accept | root_1_0_0 | First trace the caller, routine capability filters, selected roots and measured parent bounds for all five authored buttons. Restore the permitted controls to a plain growing panel between root_0 and a separately reserved root_2; do not force visibility past unknown prerequisites. Preserve each original session write followed by its exact geometry push. | Addresses a body that currently paints no controls, rather than disguising a missing-data or layout failure with decorative content. Proposal 2: empty_state · accept | root_0 | When final valid visible-routine count is genuinely zero, center a compact 'No alignment routines available' state with the verified reason if supplied. Use 'Alignment options unavailable' for unknown provider state. Do not show this merely because a populated container failed layout. | Explains a legitimate empty view without incorrectly declaring the probe unsupported. Proposal 3: stack · revise | picture_edge_angle | Keep one keyboard/touch target per routine and place its passive schematic to the right within a measured group. If a whole-row hit is required, use a single authored button hit region over passive caption and drawing with the exact accessible name and ordered actions. Redraw two distinct holes and a genuinely rotated rectangle using verified geometry; provide a verified angled-slot schematic. Trial two columns at 800 only if full names and source order survive. | stack only lays out children and creates no shared hit target. A canvas beside a button will not automatically activate that button. The supplied pictures are not faithful enough to approve as-is. Proposal 4: scroll_area · revise | root_1_4_0 | After resolving the missing body, use one labeled vertical fill scroll_area with measured inset and fade:false if the engine already supplies a cue. Keep Back separately reserved and trial a short-bar right column. Use natural-height nonshrinking rows and reveal complete focused choices. | The default fade is an unconditional 20 px overlay, potentially obscuring the last schematic or button. A growing viewport cannot repair an ancestor that is hidden or measured at zero. Checks/uncertainties: Compare direct preview and real admitted caller paths with supported, filtered, unknown and changing routine availability across the eleven families. Inspect selected root and actual ancestor/child bounds. | For edge_angle, rotated_rectangle, two_hole_alignment, surface_inclination and angled_slot verify session.probe_routine is written before exactly the matching geometry push. No probing request on entry or choice. | Test zero/one/five eligible cases, picture edge taps, long translations, both chords, swipe cancellation and physical focus to Angled slot, then Back and resize. | No parent visibility, routine eligibility source, populated render or actual input hit regions are provided. The cause of the Back-only view remains open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
