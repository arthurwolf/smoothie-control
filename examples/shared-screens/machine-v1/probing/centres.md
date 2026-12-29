# Centres — screen design history

**Source:** [centres.yaml](centres.yaml) · ID `probe-centres` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `398564569d91c5620d4a3aa76e9d0f261a076fe9e14a96bdf6f83051143481ff` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Centres”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (22), `circle` (10), `container` (8), `button` (7), `canvas` (6), `navigate` (6), `set_state` (6), `back` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Centres`, `Hole centre`, `bore`, `Round boss`, `boss`, `Box centre`, `box`, `Pocket centre`, `pocket`, `Slot centre`, `slot`, `Outside width`, `Back`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/hole_centre.yaml`, `shared/machine-v1/probing/round_boss.yaml`, `shared/machine-v1/probing/box_centre.yaml`, `shared/machine-v1/probing/pocket_centre_geometry.yaml`, `shared/machine-v1/probing/slot_centre.yaml`, `shared/machine-v1/probing/outside_width.yaml`.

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

Catalogue case 554. Centres and Back are the only painted elements across 800×480, 360 round, 256×144 and 640×172. Back is near the top, leaving even the wide workspace unused. This is not a partial final row. The six source choices distinguish internal and external geometry; Pocket centre has a different route structure from Box centre. Proposal 1: panel · revise | root_1_0_0 | Check the Centres push, resolved parent visibility, child rectangles and clipping first. On the full wide layout use a column panel with three equal growing rows, paired in the supplied order, and measured cell minima. Reflow surviving entries without holes, reverting to a list if necessary. Keep each 52:44 canvas beside its own named action; implement one tested hit surface per composite, not a second focusable icon. | No body collapse or individual routine filters are established by the excerpts. A plain panel is a filling container, not a two-column grid or combined picture/button control. Proposal 2: scroll_area · accept | root_1_5_0 | Use one bounded vertical fill viewport on overflow, with one column on the circle and 256×144. On the short bar test two columns beside a right Back column; retain bottom Back on taller views. Apply page-wide caption fit including offscreen buttons, keeping a visible gap and scroll affordance. | Supports every feature by touch and physical focus without shrinking targets or adding pages. Proposal 3: empty_state · accept | root_0 | Only when the final eligible routine set is empty, replace the list with a compact named reason for unavailable centre probing; keep Back. For one eligible safe route assess bypass only with the correct probe_routine assignment and stack behavior. | Separates a genuine profile limitation from the observed blank layout. Proposal 4: stack · additional | picture_hole_centre | Compose each caption and trailing schematic in an aligned small-gap row, reserving the drawing width before sizing text. Compare the aperture against a verified solid-boss drawing and the box against a verified pocket drawing. Use text alone when a distinct schematic is unavailable. | The ring and rectangle shown in source do not alone disambiguate the four related routines. Checks/uncertainties: Check Probe → Centres eligibility and actual visibility for zero, one, odd and six entries across calling profiles. Do not automatically choose a routine on a capability change. | Verify hole_centre, round_boss, box_centre, pocket_centre, slot_centre and outside_width session values; only pocket_centre pushes pocket_centre_geometry.yaml among these six. Preserve the other five direct targets. | Measure two columns beside the bar exit, both round edge hits and micro first full row. Exercise keyboard, two-button, rotary, joystick, wheel and touch through Outside width and back, retaining scroll and focus. Confirm navigation alone sends nothing. | Only two schematic definitions and no populated menu are available. The exact internal/external references and any routine-level gating require confirmation.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
