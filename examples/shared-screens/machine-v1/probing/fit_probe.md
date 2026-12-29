# Fit T1 probe — screen design history

**Source:** [fit_probe.yaml](fit_probe.yaml) · ID `probe-fit` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ec4ad4391c02763d55e0666fa29694bb9e96bbbaf1eb0aae38626d8cacabfcc7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Fit T1 probe”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `button` (5), `machine_request` (4), `container` (3), `probe_cycle` (3), `text` (2), `back` (1), `stop` (1).
- Current visible labels from authored roots (sample, not a render): `Fit T1 probe`, `machine.probing.stage ?? "Fit T1 probe"`, `Home XYZ first. Empty spindle. T1 in first fork.`, `Back`, `Check`, `Close`, `Start`, `Stop`.
- Addressable binding references (sample): `machine.probing.stage ?? "Fit T1 probe"`, `machine.probing.review ?? "Home XYZ first. Empty spindle. T1 in first fork."`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [groups.md](groups.md).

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

No exact source-mapped review found in this pass. This is not a claim the screen was never reviewed. Check the project review index and the shared target, if one exists.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
