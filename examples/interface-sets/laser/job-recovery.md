# Job recovery — screen design history

**Source:** [job-recovery.yaml](job-recovery.yaml) · ID `laser-job-recovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0ced85e8226834523cdac91b75692494f6f06a326105f2b405390846768f6723` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows what is known about an interrupted or failed job and links to connection, alarms and the active job.

- Route alias: `examples/shared-screens/machine-v1/jobs/recovery.yaml` · [recovery.md](../../shared-screens/machine-v1/jobs/recovery.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Job] Job > [Job recovery] Job recovery
- Laser workflow > [Job] Job > [Laser monitor] Laser monitor > [Job recovery] Job recovery
- Laser workflow > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Job recovery] Job recovery

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+642/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−648).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+2/−2).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Round recovery view communicates No active job and job path unavailable; buttons occupy almost all body, footer cramped. recommendation: Condense shortcuts, retain prominent unavailable/no-active-job distinction.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-9fc0d4fd165a14056d78a7b0
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-9fc0d4fd165a14056d78a7b0). Historic evidence; reconcile actual current revision before acting.

laser/job-recovery.yaml: shared/machine-v1/jobs/recovery.yaml · synthetic-connected-idle-v1 Observed: Round recovery view communicates No active job and job path unavailable; buttons occupy almost all body, footer cramped. Recommendation: Condense shortcuts, retain prominent unavailable/no-active-job distinction.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../docs/research/screen-reviews/laser/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

# laser job-recovery ## Exact browser initial frame match at 1280×720 desktop This image matches an [inspected initial capture](../marlin/job-recovery.md) by JPEG SHA-256 `a531eb0eb5d88ca76d54f6e9bcb3ba7165076e053d0a13b573a31b0144cdc71f`. Review of interaction and alternate states remains separate. Historical compact Laser browser replay JPEG SHA-256 `7c88dc7aba6e8d9e98371caf52ee595a95db76f3acd86dcf479a687a2097e23e`. Historical heading repeats. The disconnected-job warning and reconnection guidance fit. Historical round Laser browser replay JPEG SHA-256 `e410188aaa92b53d102856ce23cd2e0e67b06acfeea67a31d3e4dd9463a11e8c`. The historical heading ellipsizes. The interrupted-job warning and reconnect guidance fit.

Related proposals on resolved shared body: [recovery.md](../../shared-screens/machine-v1/jobs/recovery.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
