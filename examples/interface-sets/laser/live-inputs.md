# Live inputs — screen design history

**Source:** [live-inputs.yaml](live-inputs.yaml) · ID `laser-live-inputs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `52e88595654541fc0e85603759bc160e5442b08f1774305629414cd58134ce30` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Live readings of probe, door, coolant and light inputs.

- Route alias: `examples/shared-screens/machine-v1/information/live-inputs.yaml` · [live-inputs.md](../../shared-screens/machine-v1/information/live-inputs.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Inputs] Live inputs

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1104/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1110).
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

None None → None; viewport None×None None, fixture None, baseline source . observed: Probe, Door and Coolant all truncate No reading as No re…, while Light is complete. recommendation: Prefer short explicit unknown states or two-column layout; avoid truncating the condition users need to interpret.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-c9aa8e53783d67797a6992eb
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-c9aa8e53783d67797a6992eb). Historic evidence; reconcile actual current revision before acting.

laser/live-inputs.yaml: shared/machine-v1/information/live-inputs.yaml · synthetic-connected-idle-v1 Observed: Probe, Door and Coolant all truncate No reading as No re…, while Light is complete. Recommendation: Prefer short explicit unknown states or two-column layout; avoid truncating the condition users need to interpret.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../docs/research/screen-reviews/laser/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

# Live inputs Source is `examples/interface-sets/laser/live-inputs.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `7fba3e2b8b782c12c9ce40ed0a628a6b717e00d7cb906cc46a16fd7be0cfd7d6`). The input summary and missing Probe and Door values fit. Coolant and Light begin at the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `ff5e2413d70011033e7ce029de13cee5315583f7c20cdf7228fd7e23c0ccccb1` for laser. The initial viewport is byte-identical to the frame documented in the [marlin live-inputs review](../marlin/live-inputs.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `6aad936b9c1f3fe92539101be3df8bb2212bac3473cb3f8eab5aa38a33672564`. The opening input guidance fits. The probe and door cards begin at the scroll edge. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Related proposals on resolved shared body: [live-inputs.md](../../shared-screens/machine-v1/information/live-inputs.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
