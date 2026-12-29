# Bolt circle — screen design history

**Source:** [bolt_circle_geometry.yaml](bolt_circle_geometry.yaml) · ID `probe-bolt-circle-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c623acc346c2ca5dcf5ca485f5abbd95a47f0d01a7eacbc3ac5b25fdf0a32e5d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Bolt circle”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `set_state` (5), `text` (5), `number_input` (4), `rect` (4), `container` (3), `line` (3), `button` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `switch` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Bolt circle`, `Holes`, `Pitch diameter · mm`, `Hole diameter · mm`, `First angle · °`, `Clockwise`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_bolt_circle_bolts ?? 6`, `session.p_bolt_circle_pitch ?? 24`, `session.p_bolt_circle_hole ?? 9`, `session.p_bolt_circle_first_angle ?? 8`, `session.p_bolt_circle_clockwise ?? false`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/bolt_circle.yaml`.

Direct incoming source references (1, not a reachability claim): [inspection.md](inspection.md).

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

Catalogue case 548. The Bolt circle geometry simulation shows only the title and bottom Back on 800×480, 360 round, 256×144 and 640×172. Four exact inputs, Clockwise and Probe settings exist in source. The layout must first recover those controls independently from the diagram. The fit:meet preview is a plan based on draft geometry, not proof of measured holes, completed protection checks or controller motion. The hole count 3–24 makes a stepper plausible, but the existing number_input already has step 1 and supports direct entry. The pattern is not a distribution, so pie/donut charts are unsuitable. Proposal 1: panel · accept | probe_preview | Trace the eligible bolt_circle geometry root and check ancestor bounds. At 800×480 use a growing plain row with the exact fields and Clockwise on one side and a fit-meet drawing on the other. At 640×172 reserve a narrow Back column; at 256×144 and round prioritize rows and place the drawing in the continuous flow. Keep the form independent of preview availability. | Makes pattern changes inspectable without trading away exact editing or the way out. Proposal 2: scroll_area · accept | p_bolt_circle_bolts | Allocate one labeled vertical fill viewport for overflowing rows. Keep persistent quantity names and units, centered contrasting number fields, the full Clockwise row and the existing Probe settings push. Leave Back fixed. | Preserves a single physical traversal order and makes the onward action reachable on short panels. Proposal 3: stepper_input · revise | p_bolt_circle_bolts | Retain p_bolt_circle_bolts as the sole exact editor. Trial supplementary step controls on 800 only if a populated comparison demonstrates faster correction without displacing the diameter inputs. Bind to the same validated numeric session count, use a unique local numeric bind key and change write, wrap:false, min:3, max:24, step:1. Prevent conflicting edits while exact entry is unresolved; omit the extra control otherwise. | A second controlled stepper can clamp a bad restored count and duplicate the displayed value. Its generated decrease/increase buttons do not edit the number_input's intermediate draft, and encoder navigation requires separate focus and click. Proposal 4: empty_state · accept | probe_preview | Show compact Preview unavailable only for a confirmed missing or malformed projection. Preserve the current array bounds including 96 hole coordinates; require the generated projection to match the draft before presenting it as current. | Avoids mistaking an empty or outdated pattern for a valid one. Proposal 5: fieldset · additional | p_bolt_circle_pitch / p_bolt_circle_hole / p_bolt_circle_first_angle / clockwise | Use a plain small-gap Pattern group with persistent names, original inputs and the controlled full-row Clockwise switch. Keep the action to bolt_circle.yaml separate; avoid additional range conversions. | Makes pitch diameter and individual hole diameter visibly distinct and associates direction with the signed first angle. Checks/uncertainties: Exercise count default 6 and endpoints 3/24, pitch 6–200 mm default 24, hole 1–30 mm default 9, first angle −360…360 default 8, and both directions. Keep the integer and decimal steps unchanged. | Inspect 96-coordinate hole cap, 48-coordinate path cap, missing and malformed geometry, changed drafts and long translated labels. Verify preview version and actual orientation without assuming all travel is illustrated. | Test touch versus swipe, physical focus, exact keyboard edits, Back and resize through Probe settings. Preserve routine context and no actuation on navigation. | Actual body eligibility, physical drawing legibility, projection update behavior and interaction benefit of a supplementary stepper are unshown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
