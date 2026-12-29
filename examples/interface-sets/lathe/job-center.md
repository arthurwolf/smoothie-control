# Job workflow — screen design history

**Source:** [job-center.yaml](job-center.yaml) · ID `lathe-job-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `97e5454ec56dcba7b9ba8edbc7a7084babbbffdad1610505d705daf6c0e9715d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for the job lifecycle (files, review, running job, cancel, recovery).

- Route alias: `examples/shared-screens/machine-v1/jobs/workflow.yaml` · [workflow.md](../../shared-screens/machine-v1/jobs/workflow.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+726/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−726).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Round job workflow 3 large buttons plus footer are entirely visible. recommendation: Preserve this compact high-level workflow; add state context only when it is meaningful.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-fdf6c5006217362dcb3c5fe1
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-fdf6c5006217362dcb3c5fe1). Historic evidence; reconcile actual current revision before acting.

lathe/job-center.yaml: shared/machine-v1/jobs/workflow.yaml · synthetic-connected-idle-v1 Observed: Round job workflow 3 large buttons plus footer are entirely visible. Recommendation: Preserve this compact high-level workflow; add state context only when it is meaningful.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../docs/research/screen-reviews/lathe/job-center.md). Historic evidence; reconcile actual current revision before acting.

# Job center Source is `examples/interface-sets/lathe/job-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `77bb33d7a120203c5d2babce83f5cd844f4919fcecf7ed060a762dd1e5028ec3`). Choose and select, Ready to start and Pause fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `dd173a46ca95189fefacb8bbf4614945dff712642e622aef86fc880723c71395`. Four lifecycle destinations fit. Cancel starts at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `ac1447b2aac6503d175d90580175fbf44261e9906d26ae77a9ebb77ffeac1f67`. All six job lifecycle destinations fit. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

Related proposals on resolved shared body: [workflow.md](../../shared-screens/machine-v1/jobs/workflow.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
