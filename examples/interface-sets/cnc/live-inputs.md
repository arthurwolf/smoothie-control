# Live inputs — screen design history

**Source:** [live-inputs.yaml](live-inputs.yaml) · ID `cnc-live-inputs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7b7b4325a4dd9a439f59f80566ceb035337f9a3ecaed8783e4723318bb1c1a8a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Live readings of probe, door, coolant and light inputs.

- Route alias: `examples/shared-screens/machine-v1/information/live-inputs.yaml` · [live-inputs.md](../../shared-screens/machine-v1/information/live-inputs.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Inputs] Live inputs

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1104/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1110).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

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

3.49-inch bar, landscape cnc/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/live-inputs.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../docs/research/screen-reviews/cnc/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

# CNC Live Inputs Reviewed the initial browser frames with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the capture harness JPEG to target dimensions. Round and landscape were reviewed in scaled previews. Reproduction and frame hashes are in the [browser capture matrix](browser-capture-matrix.md). The compact scroll marker overlays the Probe and Door area. The round marker crosses the partially visible Coolant and Light row. Landscape shows all observed cards and Refresh. The fixture has no Probe or Door observation, and the dashes correctly preserve that uncertainty. See [shared findings](../shared-causes.md) for heading and scroll indicator issues. Alternate themes, focus, scrolled and native states remain open where applicable. The [native scroll indicator comparison](../host/shared-scroll-indicator.md#unrelated-cnc-routes-in-the-native-renderer) confirms separate marker space at 256×144, including scrolled and end states. The matching wide frames show a separate vertically clipped body-card heading at 600×450. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Related proposals on resolved shared body: [live-inputs.md](../../shared-screens/machine-v1/information/live-inputs.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
