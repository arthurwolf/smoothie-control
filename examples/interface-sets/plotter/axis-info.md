# Axis positions — screen design history

**Source:** [axis-info.yaml](axis-info.yaml) · ID `plotter-axis-info` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `40afcab4f7081b462b6e22fc66fa2279799d7b5a36dd14c42eddc20af2623744` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only overview of axis positions and homing state, with the current job and its progress.

- Route alias: `examples/shared-screens/machine-v1/motion/axis-info.yaml` · [axis-info.md](../../shared-screens/machine-v1/motion/axis-info.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions
- Plot workflow > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Axis positions] Axis positions
- Plot workflow > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Axis positions] Axis positions

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1332/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+51/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+16/−1394).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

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

3.49-inch bar, landscape plotter/axis-info.yaml 4 22.5 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/axis-info.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/axis-info.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../docs/research/screen-reviews/plotter/axis-info.md). Historic evidence; reconcile actual current revision before acting.

# Axis info The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `8b170144661aa626dbb8d7759827a807f848e7c55d2deee7ac3dca83f0d55954` | [Reviewed frame](../smoothie-glcd/axis-info.md) | ### Historical compact initial viewport Browser replay JPEG SHA-256 `e9e3f36406c3470aa54da2525eee881d0ba742ca99c89b6d9edba060e723b648` for plotter. The four axis links fit above the scroll cue. Observation rows continue below the initial edge. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `17fbea343df4055d6cbeb4c16b6c323e425550b55b4170045fb344d09319fb3c` for plotter. X, Y, Z and A links, three unset machine coordinates and two unknown homing flags fit. Further observations continue below the scroll cue. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

Related proposals on resolved shared body: [axis-info.md](../../shared-screens/machine-v1/motion/axis-info.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
