# Surfaces — screen design history

**Source:** [surfaces.yaml](surfaces.yaml) · ID `probe-surfaces` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0b4170f8b5faa62ccc1a0fc64d5f257e8d0396e1d5d267d95358d7b2d3cdbc48` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Surfaces”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (29), `container` (7), `button` (6), `canvas` (5), `circle` (5), `navigate` (5), `set_state` (5), `back` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Surfaces`, `X edge`, `edge`, `Y edge`, `Z surface`, `surface`, `Z plate`, `plate`, `Step height`, `step`, `Back`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/x_edge.yaml`, `shared/machine-v1/probing/y_edge.yaml`, `shared/machine-v1/probing/z_surface.yaml`, `shared/machine-v1/probing/z_plate.yaml`, `shared/machine-v1/probing/step_height.yaml`.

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

Catalogue case 623. Surfaces and Back appear at the top of every captured view, leaving most of the 800×480 rectangle and 360 circle empty. At 256×144 and 640×172 no first routine is visible either. The source specifies five navigation choices with a session assignment before each push. X edge, Z surface and Z plate have demonstrated schematics; the latter two differ by visible plate thickness. None of these choices is a jog or a probe-start command. Proposal 1: panel · accept | root_1_0_0 | Trace actual capability filtering, selected root and bounds before changing guards. In supported 800×480 layouts use a plain growing panel with two equal-width rows of peers X edge/Y edge and Z surface/Z plate, then Step height, giving visible rows equal growth and gaps. Reflow after filtering; do not reserve invisible cells. Keep Back fixed below or on the short-bar right rail. | Makes choices available in a balanced menu instead of wasting a large panel or stretching five strips indefinitely. Proposal 2: scroll_area · revise | root_1_4_0 | Use a single named vertical fill scroll_area on overflow roots with readable nonshrinking rows, small gaps, fixed Back and fade false where necessary. Retain a continuation affordance and reveal the full focused row within the viewport. | The fade always covers the bottom 20 px when enabled. It can hide the last Step height entry even at the scroll limit. Proposal 3: menu_link · revise | root_1_2_0 | Use normal menu_link only in compact cases where complete captions and a verified associated diagram fit without competing hit areas. Otherwise use the original labeled button in a coherent illustrated row. Preserve ordered session writes and matching pushes for all five IDs, with no current variant. | Menu_link is a 48 px, single-line, ellipsizing navigation row with an optional asset, not a canvas slot. It cannot itself retain the distinct source schematics and could obscure translated names. Proposal 4: stack · revise | picture_z_plate | Use an equal-sized visual stack with the existing 52:44 fit-meet canvas and caption where available, with one labeled primitive button covering the complete measured tile and the original activation sequence. Inspect Y edge and Step height separately; do not mirror or invent motion cues without verified geometry. | A stack lays out children but creates no common hit or focus target. Two of the five graphics are not evidenced. Proposal 5: empty_state · accept | root_0 | After evaluating the final eligible route set, show a centered small No surface routines state only when truly empty, with a verified profile-specific reason and Back. For one remaining safe link consider bypass only after preserving the routine assignment, guards and history; never auto-run a probe. | Distinguishes genuine lack of choices from a failed list and avoids a purposeless extra step. Checks/uncertainties: Compare final eligible routes, parent visibility and body bounds for zero, one, several and all five options on each applicable host. Bypass a genuine lone safe link only with preserved routine initialization and one-Back history. | Check session.probe_routine x_edge, y_edge, z_surface, z_plate and step_height immediately precede the matching YAML push; no request on focus, navigation or accidental swipe. | At 800×480 compare two pairs and a balanced final Step height row. At 640×172 check the fixed Back rail and label width, and at 256×144/360 round verify offscreen focus reveal and chord clearance. | Test wheel, keyboard, encoder, joystick and two-button traversal, single activation over diagram and caption, both themes, translations and restored focus/scroll after resize and Back. | The eligibility rules, populated menu, Y-edge/Step-height artwork and actual overlay hit behavior are not supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
