# Axis positions — screen design history

**Source:** [axis-info.yaml](axis-info.yaml) · ID `marlin-axis-info` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `df66e4f3d3d61885eedc7c057fa59dae24102712e94b1ed669887ce2f0e8d608` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only overview of axis positions and homing state, with the current job and its progress.

- Route alias: `examples/shared-screens/machine-v1/motion/axis-info.yaml` · [axis-info.md](../../shared-screens/machine-v1/motion/axis-info.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions
- Info screen > [Settings] Settings and information > [Health] Machine health > [All observations] Readings and controls > [Axis positions] Axis positions
- Info screen > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Axis positions] Axis positions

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

3.49-inch bar, landscape marlin/axis-info.yaml 4 22.5 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/axis-info.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/axis-info.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../docs/research/screen-reviews/marlin/axis-info.md). Historic evidence; reconcile actual current revision before acting.

# Axis information Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3e5d9b5f9969d15c28bd107c050e3564e449ee1adb2f5a78e361154e24ba6167`). The historical header truncates to “Axis…”. X, Y and Z fit. The next axis is below the body clip and must be scrolled into view. Back and Stop are separately visible. No control was invoked. Current runtime, other geometries and interaction remain open. ## Historical initial 256×144 compact image match The retained JPEG is byte-identical to the [reviewed initial frame](../universal-small/axis-info.md). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `98e3b0e7666a197c0b0bd8f6a0c69f0e3b8be3a9440a035914b5e480837d8be4`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `d1ceaaa64681e1d18746c7caae7d8831d0388a32b4584c2e3b9d344c9b557701` for marlin. X, Y, Z and A links, three unset machine coordinates and two unknown homing flags fit. Further observations continue below the scroll cue. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

Related proposals on resolved shared body: [axis-info.md](../../shared-screens/machine-v1/motion/axis-info.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
