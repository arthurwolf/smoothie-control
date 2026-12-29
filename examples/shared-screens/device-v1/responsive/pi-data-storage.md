# Data storage — screen design history

**Source:** [pi-data-storage.yaml](pi-data-storage.yaml) · ID `pi-data-storage` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9ce9b3922cd2a90f6c45e7401216d178aebc603eb97fd0c2132f8f5e4333aa30` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Data storage”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (3), `button` (2), `container` (2), `back` (1), `set_setting` (1).
- Current visible labels from authored roots (sample, not a render): `Data storage`, `No reading`, `live.pi_storage.space ?? "No reading"`, `Data storage has not been checked.`, `Check again`, `Back`.
- Addressable binding references (sample): `live.pi_storage.space ?? "No reading"`, `live.pi_storage.message ?? "Data storage has not been checked."`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (2, not a reachability claim): [pi-recovery-setup.md](pi-recovery-setup.md), [storage.md](storage.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence

No exact source-mapped review found in this pass. This is not a claim the screen was never reviewed. Check the project review index and the shared target, if one exists.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
