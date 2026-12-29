# Axis positions — screen design history

**Source:** [axis-info.yaml](axis-info.yaml) · ID `prusa-axis-info` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `242f890a654fe10492662dd4613c548977a7a30b03e631188a3f62267987e2e2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only overview of axis positions and homing state, with the current job and its progress.

- Route alias: `examples/shared-screens/machine-v1/motion/axis-info.yaml` · [axis-info.md](../../shared-screens/machine-v1/motion/axis-info.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions
- Home > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Axis positions] Axis positions
- Home > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Axis positions] Axis positions

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1332/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+51/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+16/−1394).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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

3.49-inch bar, landscape prusa/axis-info.yaml 4 22.5 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/axis-info.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/axis-info.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../docs/research/screen-reviews/prusa/axis-info.md). Historic evidence; reconcile actual current revision before acting.

# Prusa axis info ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/axis-info.md). SHA-256 `8b1c7f276fd413d1f9003c27722a620dccefada0db1d03348f54f31ba8c696f1`. Alternate states and interactions need separate evidence. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `32f1e9eb77733da11f82e323f4bab8e480d3425dbf7ddeea2a126d90f1092e01`). The historical header truncates to “Axis…”. X, Y and Z fit. The next axis is below the body clip and must be scrolled into view. Back and Stop are separately visible. No control was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `49710ccbad400c767802a436d93a08e53ab7907141c808bd50f6259b92fa0368` for prusa. X, Y, Z and A links, three unset machine coordinates and two unknown homing flags fit. Further observations continue below the scroll cue. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

Related proposals on resolved shared body: [axis-info.md](../../shared-screens/machine-v1/motion/axis-info.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
