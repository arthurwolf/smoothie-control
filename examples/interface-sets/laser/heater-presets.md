# Heater presets — screen design history

**Source:** [heater-presets.yaml](heater-presets.yaml) · ID `laser-heater-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d5cb8e8e02c993bb3f3869f7f44a77062db22511ccd8d4bf7aad1fb137941b85` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap temperature presets for the hotend or heated bed (chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/outputs/without-extruder/heater-presets.yaml` · [heater-presets.md](../../shared-screens/machine-v1/outputs/without-extruder/heater-presets.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls > [Hotend] Heater presets
- Laser workflow > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls > [Heaters] Heaters > [Heater] Heater presets
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Heated bed] Heater presets

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2364/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4017/−2350).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+9/−4021).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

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

3.49-inch bar, landscape laser/heater-presets.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/heater-presets.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/heater-presets.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/heater-presets.yaml 2 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../docs/research/screen-reviews/laser/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

# Heater presets Source is `examples/interface-sets/laser/heater-presets.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `868a111fd42968ceb1d250a62001758fa7c20d08a0aad53d96904b2eb93620d2`). The numeric setpoint link and mapping warning fit. The mapping value reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `7202baffb9a75e0977777e5d85e70bfb4639fbaca239b3dad5ce3a862b41dc36` for laser. The initial viewport is byte-identical to the frame documented in the [plotter hotend review](../plotter/hotend.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `35a2cc967d41894b1410ac3e52d3a19af6ddfc541b622f0d969b0b9230fd98ad` for laser. The initial viewport is byte-identical to the frame documented in the [marlin heater-presets review](../marlin/heater-presets.md). Interaction is tracked separately. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `17f16b773ff0da1657649b428006073a233cc182467d6654248f2dee4ce3fda4`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Related proposals on resolved shared body: [heater-presets.md](../../shared-screens/machine-v1/outputs/without-extruder/heater-presets.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
