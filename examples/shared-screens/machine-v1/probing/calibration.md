# Calibration — screen design history

**Source:** [calibration.yaml](calibration.yaml) · ID `probe-calibration` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `37f8feca32bb0c7156438041b6bd3b2ea9fda6210ee95f7f03e666c84bd3f469` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Calibration”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (14), `circle` (13), `container` (8), `button` (7), `canvas` (6), `navigate` (6), `set_state` (6), `back` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Calibration`, `Probe length`, `surface`, `Effective radius`, `bore`, `Eccentricity`, `Directional calibration`, `Repeatability`, `Reference sphere`, `sphere`, `Back`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/probe_length.yaml`, `shared/machine-v1/probing/effective_radius.yaml`, `shared/machine-v1/probing/eccentricity.yaml`, `shared/machine-v1/probing/directional_calibration.yaml`, `shared/machine-v1/probing/repeatability.yaml`, `shared/machine-v1/probing/reference_sphere.yaml`.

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

Catalogue case 553. Calibration is legible, but the 800×480, 640×172 and 256×144 rectangles have Back immediately beneath it and no choices. The 360 circle likewise shows an upper Back strip and empty middle. The source describes six navigation actions, not a sequence of calibration steps. The ring, plane and sphere canvases are authored illustrations, not measurements. Proposal 1: panel · revise | root_1_0_0 | After resolving body eligibility, use a plain column panel with three explicit equal-growing row containers for the full six-choice wide case, each with two equal-growing cells and measured minima. For changing eligibility use a wrapping layout with measured half-row bases or the single list. Keep one actual named button per destination; use admitted operation artwork on buttons where possible, or an explicitly tested single accessible hit layer over the paired content. Preserve each session write followed by its original push. | A wrapped row panel does not guarantee two columns with zero-basis children, and panel overflow defaults to clip. Neither a panel nor a stack makes an adjacent canvas part of a button's hit area. Proposal 2: scroll_area · accept | root_1_3_0 | For overflow use one labeled vertical fill viewport, with single-column readable rows on 256×144 and 360 round, and paired rows on the bar only if captions fit. Retain page-wide button fitting including offscreen peers, visible gaps and a scroll affordance. | Avoids forcing long calibration captions into inaccessible small tiles or pages. Proposal 3: empty_state · accept | root_0 | Compute eligibility after all routine-specific filters. For a verified empty list show Calibration with a short actual reason and Back. For one safe eligible link consider bypass only if the pre-navigation session write, guards, history and return are preserved. | Explains legitimate absence while avoiding misdiagnosis of the current blank render. Proposal 4: stack · additional | root_1_3_0 | Use a transparent row stack with align center and gap small to reserve a consistent trailing schematic region beside each caption where it fits. Preserve full text for Directional calibration; do not substitute the ring symbol for this routine without verification. | Keeps the longer label readable and makes the calibration choices distinguishable rather than relying on similar circular icons. Checks/uncertainties: Check the incoming probing.calibration capability and any actual inner predicates independently. Compare zero, one, partial and six eligible routines, including direct entry without history. | Verify probe_length, effective_radius, eccentricity, directional_calibration, repeatability and reference_sphere each set session.probe_routine before pushing the matching YAML exactly once. No calibration request. | Inspect the first and last 48-pixel-class targets, translated captions and key gutters; swipe versus tap, wheel and physical focus reveal to Reference sphere, Back and resize restoration. | No populated menu, complete ancestor conditions or artwork for three routines is shown. A one-link bypass depends on caller initialization and history ownership.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
