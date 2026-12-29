# Live inputs — screen design history

**Source:** [live-inputs.yaml](live-inputs.yaml) · ID `plotter-live-inputs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `84cdf9bcd88665293379d914cc35ee34559c55c81611ae4629300b7416cb6c9e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Live readings of probe, door, coolant and light inputs.

- Route alias: `examples/shared-screens/machine-v1/information/live-inputs.yaml` · [live-inputs.md](../../shared-screens/machine-v1/information/live-inputs.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Inputs] Live inputs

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


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/live-inputs.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../docs/research/screen-reviews/plotter/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

# Live inputs Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `4957dc2ae985cf49f923cdf90a46b2bde462fddf2634be5624426dc45171e060`). The observation-only guidance and Probe and Door labels are readable. Their values begin below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `b32e014d047485d8959202871e47a7ccb422107a65f8d3def8a696e4f56dfb37`). Live inputs, guidance and the Probe and Door placeholders fit. Coolant and Light values continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-inputs.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `ff5e2413d70011033e7ce029de13cee5315583f7c20cdf7228fd7e23c0ccccb1`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Related proposals on resolved shared body: [live-inputs.md](../../shared-screens/machine-v1/information/live-inputs.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
