# Probe — screen design history

**Source:** [groups.yaml](groups.yaml) · ID `probe-groups` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `1e0129e1312cb00331d00f48cf5f0428c4fd07c80566fd42d4a2f7f957ff19bd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Probe”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `button` (10), `navigate` (9), `container` (2), `back` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Probe`, `Fit T1 probe`, `Surfaces`, `Corners`, `Centres`, `Alignment`, `Inspection`, `Calibration`, `Tool setter`, `History`, `Back`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/fit_probe.yaml`, `shared/machine-v1/probing/surfaces.yaml`, `shared/machine-v1/probing/corners.yaml`, `shared/machine-v1/probing/centres.yaml`, `shared/machine-v1/probing/alignment.yaml`, `shared/machine-v1/probing/inspection.yaml`, `shared/machine-v1/probing/calibration.yaml`, `shared/machine-v1/probing/setter.yaml`, `shared/machine-v1/probing/history.yaml`.

Direct incoming source references (3, not a reachability claim): [probe.md](../../../interface-sets/universal-large/probe.md), [probe.md](../../../interface-sets/universal-small/probe.md), [probe.md](../common/probe.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 573. Probe and an upper Back button fill only the top of all four views. Seven family buttons explicitly require machine.interface_profile.probe and their respective probing.* capabilities. History has no individual visible_when in the supplied facts, yet it is also missing. Investigate the enclosing body and the fixture before treating this as a valid empty menu. Proposal 1: panel · accept | root_1_0 | Trace the actual menu body and parent conditions including probe_history. Restore a growing plain content panel. On 800×480 lay out visible destinations in two equal-width columns with usable minimum heights and gaps, in authored order. Reflow only visible entries; on round and micro use one column. Reserve a right Back region on 640×172. | Uses empty space for complete destinations while maintaining conditional ordering rather than empty grid cells. Proposal 2: scroll_area · accept | probe_history | Provide a single labeled vertical fill viewport for the final visible menu, with a scroll affordance. Keep Back outside, and keep History in the same logical list after operation families. | Makes the last destination reachable without pages or undersized buttons. Proposal 3: menu_link · revise | root_1_5 | Trial normal menu_link only on rectangular rows where every complete caption fits and a themed surface or outline makes the row identifiable. Supply a matching admitted asset, preserve each visible_when and events.activate push, and retain the original buttons elsewhere. Do not pair a second action with its overlay button. | menu_link expands to a 48-pixel row with 24-pixel icon, fixed padding, two gaps, a triangle and an ellipsizing single-line caption. Its normal surface is transparent. Translated labels or hint gutters can remove essential words. Proposal 4: empty_state · revise | probe_history | Compute final availability including ancestor conditions. Keep probe_history as its original last navigation action when available. Use an actionless named empty_state only for verified absence, or a short verified operations reason alongside History if necessary. Route directly to History only from a safe confirmed sole-link entry, never on reactive filtering. | An empty operation set is not necessarily an empty menu. History is an independently useful destination; an empty_state action would replace its original ID and may be misleading if operation capability is merely unknown. Proposal 5: heading · accept | root_0 | Keep Probe as a compact foreground heading with a matching probe symbol where it fits. Center the heading on the round chord and retain a gap to the first actual destination. | Improves task recognition without consuming an extra navigation row. Checks/uncertainties: Compare missing profile, false probe flag, unknown capabilities, all seven enabled and partial/odd combinations, with History independently visible or unavailable. Check all shared caller aliases rather than assuming every family exposes probing. | Verify surfaces, corners, centres, alignment, inspection, calibration and setter capability keys map to their respective YAMLs; Tool setter goes to setter.yaml. History pushes history.yaml. No routine dispatch or probe request. | Check wide reflow and equal targets, 640×172 side Back, 360 chords and 256×144 first full action. Traverse via touch, wheel, physical controls and keyboard through History, return, resize and remove a focused item safely. | The reason History is absent, enclosing conditions, authorization and actual package-specific availability are unknown. A navigation_rail's six-item limit and static items preclude using it for the full conditional menu.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
