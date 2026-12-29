# Positioning — screen design history

**Source:** [motion-step-menu.yaml](motion-step-menu.yaml) · ID `cnc-motion-step-menu` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f2976fcd5af8cbfe3470a04dae6f4f694353110435162802fdbeb2f82ed9d8dd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose which axis to move in fine or travel steps (mode chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/motion/motion-step-menu.yaml` · [motion-step-menu.md](../../shared-screens/machine-v1/motion/motion-step-menu.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Fine · 0.01 mm] Positioning

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+996/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2823/−408).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3400).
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

3.49-inch bar, landscape cnc/motion-step-menu.yaml 5 34.1 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/motion-step-menu.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/motion-step-menu.yaml 7 16.0 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/motion-step-menu.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s7
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s7). Historic evidence; reconcile actual current revision before acting.

Fine motion: The heading already names the mode. Removing a second heading and icon makes the step size the first fact above the axis choices.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../docs/research/screen-reviews/cnc/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

# CNC Motion Step Menu Reviewed the initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md). Fine motion fits in the round header. The compact fold cuts into the Z/A row near the marker. Round and landscape show all four axes in the synthetic profile. See the [shared findings](../shared-causes.md). Alternate themes, focused, scrolled, disabled and native states remain open where applicable.

Related proposals on resolved shared body: [motion-step-menu.md](../../shared-screens/machine-v1/motion/motion-step-menu.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
