# Job recovery — screen design history

**Source:** [job-recovery.yaml](job-recovery.yaml) · ID `printer-job-recovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `854c429b796579630c7c2b0a4b662d4ce16f2176946605679b483ca04cc084d4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows what is known about an interrupted or failed job and links to connection, alarms and the active job.

- Route alias: `examples/shared-screens/machine-v1/jobs/recovery.yaml` · [recovery.md](../../shared-screens/machine-v1/jobs/recovery.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Job] Job > [Job recovery] Job recovery
- Printer dashboard > [Job] Job > [Print monitor] Print monitor > [Job recovery] Job recovery
- Printer dashboard > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Job recovery] Job recovery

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

None None → None; viewport None×None None, fixture None, baseline source . observed: No active job and path unavailable are clear, but the four recovery shortcuts occupy almost the entire portrait body. recommendation: Use smaller shortcut rows and keep recovery status/prominent next steps first; consider explanation of why recovery is unavailable.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-38
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-38). Historic evidence; reconcile actual current revision before acting.

After an interruption: The recovery route fits the status, guidance and first action together on a short display. Session transcript line 59790. Job and running screens keep the completion status, guidance and first action visible together on short displays. Before route examples/interface-sets/printer/job-recovery.yaml · source SHA-256 5ba1befdf9f2c6723cfcd2c36fbb5b9c5d4c62394636449fe40dad6722e5fa28 After route examples/interface-sets/printer/job-recovery.yaml · source SHA-256 50f572c5402a754239f57ee87c6f1c4303feba32df1665f6b27014cc9ee704ec

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../docs/research/screen-reviews/printer/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

# Job recovery Source is `examples/interface-sets/printer/job-recovery.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `df94e15de6419e895643260bc3987ac7a50ebfc9e245090a3ef17468178b21fc`). Both cards fit. Reconnection and inspection guidance is readable. The lower link needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `03909fe6155cec05d967b7c0fdf63c04e0cb33daa88ee82407411ad32850d5ba`. Historical heading repeats. The reconnection guidance continues below the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `421d597cea322bf9b7655d2e100837301371a4c748455c1b16aa8d622e739ab4`. Historical heading repeats. Both recovery guidance cards fit.

Related proposals on resolved shared body: [recovery.md](../../shared-screens/machine-v1/jobs/recovery.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
