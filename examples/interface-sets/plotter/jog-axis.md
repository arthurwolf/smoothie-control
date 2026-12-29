# Jog axis — screen design history

**Source:** [jog-axis.yaml](jog-axis.yaml) · ID `plotter-jog-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5e45cd0f44ca9a7c6f73556368853f935f6eeb33196c636d00ca98623320cccd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis (given as a parameter) by fixed steps. Check the step choice, position readout and the reason shown when jogging is unavailable.

- Route alias: `examples/shared-screens/machine-v1/motion/jog-axis.yaml` · [jog-axis.md](../../shared-screens/machine-v1/motion/jog-axis.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Move] Manual movement > [Jog X] Jog axis
- Plot workflow > [Move] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis > [Jog rotary axis] Jog axis
- Plot workflow > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Jog X] Jog axis

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2788/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4405/−2777).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−4403).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1/−1).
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

3.49-inch bar, landscape plotter/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch plotter/jog-axis.yaml 8 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../docs/research/screen-reviews/plotter/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

# Jog axis Historical round browser first frame at 360×360 with the synthetic profile (JPEG `79aacc4b53dab819ec211036e74dbcee5d18bf61c8b0dff012612864f61a6b8c`). The captured parameter is A, with unit advisory and four presets. The historical cap partly covers 0.01. The [separate Jog A review](jog-a.md) records the current focused browser result where available. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/jog-a.md#browser-initial-1280720-desktop). SHA-256 `ef30fbc5f017c310fdb643287d52548d90fd3b1787e8eef4e832924c81babf9c`. Alternate states and interaction require separate evidence. ## Historical initial 256×144 compact image match The retained JPEG is byte-identical to the [reviewed initial frame](../smoothie-glcd/jog-a.md#rebuilt-browser-comparison). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `d8684657e1211eaf5bd238e7c92f4e13521cb398044d9e7ac163f34a0081bedb`. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

Related proposals on resolved shared body: [jog-axis.md](../../shared-screens/machine-v1/motion/jog-axis.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
