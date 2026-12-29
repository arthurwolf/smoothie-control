# Machine health — screen design history

**Source:** [health-center.yaml](health-center.yaml) · ID `lathe-health-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `49783e545de29891796261197eebe2b2a4c6f41ad8a1285779b1b70291c2712a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Summary of machine health with links to alarms, connection, storage, network and observations.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/health.yaml` · [health.md](../../shared-screens/machine-v1/diagnostics/health.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Settings] Settings and information > [Health] Machine health
- Lathe operating modes > [Settings] Settings and information > [All tasks] All tasks > [Machine health] Machine health

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+945/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−945).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+19/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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

None None → None; viewport None×None None, fixture None, baseline source . observed: Idle and unavailable alarm status both fit, but the bottom diagnostics cue almost touches footer. recommendation: Explicitly identify motion state; reserve scroll affordance before footer.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-39990626ab63ebbf7669f831
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-39990626ab63ebbf7669f831). Historic evidence; reconcile actual current revision before acting.

lathe/health-center.yaml: shared/machine-v1/diagnostics/health.yaml · synthetic-connected-idle-v1 Observed: Idle and unavailable alarm status both fit, but the bottom diagnostics cue almost touches footer. Recommendation: Explicitly identify motion state; reserve scroll affordance before footer.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../docs/research/screen-reviews/lathe/health-center.md). Historic evidence; reconcile actual current revision before acting.

# Machine health Historical browser capture with a synthetic controller. The connected and Idle cards fit. Compact shows Alarms and Connection, with the Machine SD caption at the scroll edge. Round abbreviates the historical title. Desktop shows all five destinations. | Initial preview | JPEG SHA-256 | | --- | --- | | 256×144 | `b4bef397a196bb7ee6132d068dd95efc40461f799758c2f95fc9f82f3c89e49e` | | 360×360 round | `d559f9bc5a82d1c56ca2bf8672048e4c3bb0bbc8d68a1a28f8e013d3d22bb3e4` | | 1280×720 | `14e1ef957b9ecd1264faf0bc15f2f657466620704d681cf4e2d0ac15415db2bc` | No control was activated. Interaction and other states remain open. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

Related proposals on resolved shared body: [health.md](../../shared-screens/machine-v1/diagnostics/health.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B5
Actual synthetic static review at 256×144: Tiny lathe health screen makes alarm status unavailable explicit and keeps four navigation rows visible. Bottom scroll marker crowds the Network observations row. Observation; check scroll reachability in interactive replay before calling it inaccessible. See docs/research/shift-notes.html#ref-R12-B5.
