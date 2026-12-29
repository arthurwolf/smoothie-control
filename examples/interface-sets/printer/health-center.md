# Machine health — screen design history

**Source:** [health-center.yaml](health-center.yaml) · ID `printer-health-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c7cd1268d73d2911176a6f9e51324a6f22dcd63402435a7d70581026c19b05e3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Summary of machine health with links to alarms, connection, storage, network and observations.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/health.yaml` · [health.md](../../shared-screens/machine-v1/diagnostics/health.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Settings] Settings and information > [Health] Machine health
- Printer dashboard > [Settings] Settings and information > [All tasks] All tasks > [Machine health] Machine health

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


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/health-center.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../docs/research/screen-reviews/printer/health-center.md). Historic evidence; reconcile actual current revision before acting.

# Health center Source is `examples/interface-sets/printer/health-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6a5b7b4bcbfdccc1e53b086eee57f38b02b94e45485cc64123ec5e6ee9e3ef3b`). The Connection value is clipped to connecte in the historical frame. Idle, Alarms and Connection remain readable. Check the connected status card in the rebuilt browser. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The rebuilt browser at 360×360 round paints the full connected value and Idle in the initial Machine health frame with a synthetic controller (scene PNG SHA256 `3fdcddfaa4791eba6caaa2be81075e0b13c0bacce85d6d6098cec2191d1f92d4`). The historical truncation did not reproduce with this build and fixture. With no controller, each card displays a complete missing-value marker (scene PNG SHA256 `c6598a773b743daa1b692dd3b90c7b574c53f3842af70c9d9edca31846392249`). The 256×144 browser replay also paints connected with a complete value clip (scene PNG SHA256 `5bab30065ca3e43dd086a0e6629b4701fb5bbd8cd83199ddde1a1e6e1c1dd421`). Historical compact Printer browser replay JPEG SHA-256 `023d683ea0d64868405f59c9a3d1150d417d0cd8ea6cc755bfefd751b4b321d1`. Connected, Idle, Alarms and Connection fit. Machine SD starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `712ba84845f9f7a5db2f44fc1297ac5886dde5a80f3c2bdad3285bb3766a89d4`. Connected, Idle and five navigation choices fit. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

Related proposals on resolved shared body: [health.md](../../shared-screens/machine-v1/diagnostics/health.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
