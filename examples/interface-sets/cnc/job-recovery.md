# Job recovery — screen design history

**Source:** [job-recovery.yaml](job-recovery.yaml) · ID `cnc-job-recovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `64d5c930847fd7d2ba560918ed5798e334e06b571c3b451dbcfcb8c03648533e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows what is known about an interrupted or failed job and links to connection, alarms and the active job.

- Route alias: `examples/shared-screens/machine-v1/jobs/recovery.yaml` · [recovery.md](../../shared-screens/machine-v1/jobs/recovery.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Job recovery] Job recovery
- CNC operating modes > [Job] Job > [Machining monitor] Machining monitor > [Job recovery] Job recovery
- CNC operating modes > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Job recovery] Job recovery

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


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/job-recovery.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../docs/research/screen-reviews/cnc/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

# CNC Job Recovery Reviewed the initial default-theme browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG. Round and landscape were checked in scaled previews. Exact hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). Round truncates the heading but repeats it in the body. Part of the review action is visible under the marker. Landscape shows the full action. See the [shared findings](../shared-causes.md) for the round heading and scroll marker. Alternate themes, scrolled, focused and native states remain open where applicable.

Related proposals on resolved shared body: [recovery.md](../../shared-screens/machine-v1/jobs/recovery.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
