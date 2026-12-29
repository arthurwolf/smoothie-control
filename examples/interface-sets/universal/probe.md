# Probe and reference — screen design history

**Source:** [probe.yaml](probe.yaml) · ID `universal-probe` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `78cb86e5ab5de8be63942b43ba63679c907465445b74571dcaeb347e55391dd9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Probe signal and Z reference readings.

- Route alias: `examples/shared-screens/machine-v1/common/probe.yaml` · [probe.md](../../shared-screens/machine-v1/common/probe.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Probe] Probe and reference
- Machine dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Probe and reference] Probe and reference
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Probe] Probe and reference

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1224/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2368/−506).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3088).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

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

3.49-inch bar, landscape universal/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #saved30
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved30). Historic evidence; reconcile actual current revision before acting.

Probe and reference: Group refresh with the probe state and Z reading. The simulated controller still reports Unknown.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../docs/research/screen-reviews/universal/probe.md). Historic evidence; reconcile actual current revision before acting.

# Probe Source is `examples/interface-sets/universal/probe.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `5de9e5fdcb22b33b6392e9742d9c4750be3e129c1c1221d7bda1253d5309e2ca`). The missing probe input, Z position and Refresh probe state button fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `e38f4ef88610a08eb6311e9c48fa092c92e7ae012c0b7dee101d77802262a517`. Probe and Z readings fit. Refresh starts below. Historical desktop Universal browser replay JPEG SHA-256 `d68b98c442c77d4f6ee2d0474e8caae2ffb10141eb46c87171afc4dea36fd05a`. Probe and Z readings, Refresh, disabled cycle and explanation fit.

Related proposals on resolved shared body: [probe.md](../../shared-screens/machine-v1/common/probe.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
