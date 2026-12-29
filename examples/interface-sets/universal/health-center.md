# Machine health — screen design history

**Source:** [health-center.yaml](health-center.yaml) · ID `universal-health-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `34105aa7c42694aa705a801cf5bfb12daa1c4ef45ea76326a34b4829983aeaac` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Summary of machine health with links to alarms, connection, storage, network and observations.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/health.yaml` · [health.md](../../shared-screens/machine-v1/diagnostics/health.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Health] Machine health
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Machine health] Machine health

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

None None → None; viewport None×None None, fixture None, baseline source . observed: Idle and alarm unavailable are distinct visible rows, but bottom diagnostics immediately above footer. recommendation: Make stale/unknown status explicit; strengthen scroll cue if more actions available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-e6b3d54441188ac74e9c3e19
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-e6b3d54441188ac74e9c3e19). Historic evidence; reconcile actual current revision before acting.

universal/health-center.yaml: shared/machine-v1/diagnostics/health.yaml · synthetic-connected-idle-v1 Observed: Idle and alarm unavailable are distinct visible rows, but bottom diagnostics immediately above footer. Recommendation: Make stale/unknown status explicit; strengthen scroll cue if more actions available.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../docs/research/screen-reviews/universal/health-center.md). Historic evidence; reconcile actual current revision before acting.

# Health center Source is `examples/interface-sets/universal/health-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `5a5696335965b67c4bee726ad447ac9601d99b30267357f09016a72c3a0fbaad`). The Connection value is clipped to connecte in the historical frame. Idle, Alarms and Connection remain readable. Check the connected status card in the rebuilt browser. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The rebuilt browser at 360×360 round paints the full connected value and Idle in the initial Machine health frame with a synthetic controller (scene PNG SHA256 `85b67242bf9894291beb9c96a5de3e7c870579f8739b7b3c957f231be286a344`). The historical truncation did not reproduce with this build and fixture. The 256×144 browser replay also paints connected with a complete value clip (scene PNG SHA256 `05179daf911b50813c6c41f18c78d3d931b8271c103cdb79723b427cd4a2ce81`). Historical compact Universal browser replay JPEG SHA-256 `28e8885cff143fe78722b06468dcf608b72dae11de8d3c72a73ace14817a040b`. Connection, Idle and two links fit. Machine SD starts at the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `712ba84845f9f7a5db2f44fc1297ac5886dde5a80f3c2bdad3285bb3766a89d4`. Connected/idle cards and five destinations fit. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

Related proposals on resolved shared body: [health.md](../../shared-screens/machine-v1/diagnostics/health.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
