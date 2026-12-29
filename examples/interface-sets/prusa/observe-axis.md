# Axis observations — screen design history

**Source:** [observe-axis.yaml](observe-axis.yaml) · ID `prusa-observe-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `96e465fa218e5efaf410695f85b357256dbe65086523352633329756852fc91b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only details of one axis (given as a parameter).

- Route alias: `examples/shared-screens/machine-v1/information/observe-axis.yaml` · [observe-axis.md](../../shared-screens/machine-v1/information/observe-axis.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions > [X] Axis observations
- Home > [Control] Control > [Move axis] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis > [Axis observations] Axis observations

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2098/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4851/−1313).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−5624).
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

3.49-inch bar, landscape prusa/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch prusa/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — screen-layout-trials.html #saved8
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved8). Historic evidence; reconcile actual current revision before acting.

Axis observations: Idle was visually weaker than all other readings. Give it a full line of body text before the position group.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../docs/research/screen-reviews/prusa/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

# A observations Historical round browser first frame at 360×360 with the synthetic profile (JPEG `50885d094c0b536c084b465e36ea6f2889ece09aa8cb4f0c09361b62f4c444fd`). The title is abbreviated to A… in the historical frame. The synthetic displayed and missing machine readings are distinct. The Work block starts below the initial viewport. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/observe-axis.md#browser-initial-1280720-desktop). SHA-256 `2cda2261902dbc42a15bfe73e1cd87127e19b78624787bbc45774bf71a73281b`. Alternate states and interaction require separate evidence. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/observe-axis.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `3b0ca52ecb13534f56ae46d51132649efc41936d2a125c77441800b3173aeccf`. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

Related proposals on resolved shared body: [observe-axis.md](../../shared-screens/machine-v1/information/observe-axis.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
