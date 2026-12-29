# Machine diagnostics — screen design history

**Source:** [diagnostics.yaml](diagnostics.yaml) · ID `universal-diagnostics` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f5083ca811d554c2602cdd9769ac4a542efa79df9bd39713c74aa2d56e3d52e2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Machine health readings in one place, with links to alarms, inputs, power, network and detection.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/overview.yaml` · [overview.md](../../shared-screens/machine-v1/diagnostics/overview.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Diagnostics] Machine diagnostics
- Machine dashboard > [Settings] Settings and information > [Health] Machine health > [Diagnostics] Machine diagnostics
- Machine dashboard > [Settings] Settings and information > [Manual console] Manual console > [Diagnostics] Machine diagnostics

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1218/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1218).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+19/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−2).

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

3.49-inch bar, landscape universal/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/diagnostics.yaml 10 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../docs/research/screen-reviews/universal/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

# Diagnostics Source is `examples/interface-sets/universal/diagnostics.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `3d547383bde5e33e7813c2597a73e6508341d1599c4c71171db612d9bcbe2878`). Inputs, Power and Network fit under the two-line title. Subsequent content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `e30d4019c0e4c1630c05e26e260c225386d561b3d138e5976c1c91616dd670a1`. Three links and the missing SD reading fit. Historical desktop Universal browser replay JPEG SHA-256 `4d7f02ff9555bf4356d823516e4e31beb93c0ad48cb5ed2c5cb04193362ca1f9`. Diagnostic navigation and status cards fit above the fixed footer. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Related proposals on resolved shared body: [overview.md](../../shared-screens/machine-v1/diagnostics/overview.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
