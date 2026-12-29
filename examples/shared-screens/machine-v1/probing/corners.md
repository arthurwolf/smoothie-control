# Corners — screen design history

**Source:** [corners.yaml](corners.yaml) · ID `probe-corners` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `def438eee05a300dfbe5482529ce7f033979cd5fce05a6d12992f58546cbb197` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Corners”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (11), `container` (5), `button` (4), `canvas` (3), `circle` (3), `navigate` (3), `set_state` (3), `back` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Corners`, `Outside corner`, `corner`, `Inside corner`, `pocket`, `Angled corner`, `Back`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/outside_corner.yaml`, `shared/machine-v1/probing/inside_corner_geometry.yaml`, `shared/machine-v1/probing/angled_corner_geometry.yaml`.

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

Catalogue case 558. Corners has only its heading and Back near the top of all four views. There are no visible diagrammed actions even on 800×480. Source distinguishes Outside corner's direct editor from Inside and Angled geometry routes. The inside drawing closes a rectangle but leaves the tip at the same outside coordinates as the outside-corner symbol, which deserves review before reuse. Proposal 1: panel · revise | root_1_0_0 | Trace the actual groups.yaml corner guard and any inner guards. Use a plain row panel with equal growing, zero-basis cells and measured minima on 800×480. On the bar use three columns only if label, drawing, key gutters and right Back fit; otherwise use one vertical list. Retain one accessible navigation action per tile and verify the internal-face and oblique artwork against the actual routines before changing coordinates. | The excerpts do not show three separate eligibility predicates, and the current schematic coordinates do not establish the controller's approach convention. Three columns on a 640×172 bar may leave insufficient width for captions and pictures. Proposal 2: scroll_area · accept | root_1_2_0 | Use one vertical fill viewport on 256×144 and round or whenever controls overflow. Keep each row at a readable height with page-wide label fitting and Back fixed outside, using a right Back column on the bar if needed. Avoid forcing three columns on narrow layouts. | Preserves an accessible last choice without a carousel or smaller targets. Proposal 3: empty_state · accept | root_0 | Show a small named Corners-unavailable reason only if filtering truly leaves no choices. For exactly one eligible safe navigation route, evaluate direct routing while retaining its session initialization and one-step return; do not treat the screenshot alone as evidence. | Explains genuine unavailability without hiding valid routines or silently changing command behavior. Proposal 4: stack · additional | root_1_1_0 | Pair the Inside corner caption with picture_inside_corner on a quiet shared surface using a centered small-gap row. Use equivalent composition for Outside and Angled, keeping the actual button hit region unambiguous, and omit unverified imagery rather than implying a chosen quadrant. | The task is selecting a feature type, not choosing one of the four approach directions handled later. Checks/uncertainties: Check all three session writes followed respectively by outside_corner.yaml, inside_corner_geometry.yaml and angled_corner_geometry.yaml. Focus, scrolling and selection must not request motion. | Compare zero, one and three eligible destinations and changed profiles. Bypass only a genuinely redundant safe route while preserving routine initialization and one-step Back. | Evaluate 360-round upper and lower chords, 256×144 first visible choice and bar width. Check touch on caption versus image, keyboard hints, encoder, joystick and two-button traversal to Angled corner and restoration after return. | The inner menu conditions, actual image placement and angled-corner geometry are not provided.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
