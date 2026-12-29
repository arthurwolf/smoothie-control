# Cooling fan — screen design history

**Source:** [fan.yaml](fan.yaml) · ID `prusa-fan` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4a8705cc6e247a26ad8d5f54216678e2c07534a56c35f305c975a018f120a4b4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the cooling fan output on the real machine, with delivery feedback.

- Route alias: `examples/shared-screens/machine-v1/outputs/fan.yaml` · [fan.md](../../shared-screens/machine-v1/outputs/fan.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Control] Control > [Fan] Cooling fan
- Home > [Tune] Tune job > [Fan] Cooling fan
- Home > [Tune] Tune job > [Fans] Fans > [Fan] Cooling fan

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1449/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+129/−33).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5505/−749).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−6294).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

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

3.49-inch bar, landscape prusa/fan.yaml 6 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/fan.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/fan.yaml 8 6.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/fan.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch prusa/fan.yaml 7 52.9 x 5.4

### Historical comparison or proposal — screen-layout-trials.html #trial2
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#trial2). Historic evidence; reconcile actual current revision before acting.

Cooling fan: My assessment No visual choice to make at the main size. The smaller panel still cuts off the output mapping. Changing the spacing inside that group deserves a separate trial. Local filter No passing alternative

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../docs/research/screen-reviews/prusa/fan.md). Historic evidence; reconcile actual current revision before acting.

# Cooling fan Historical round browser first frame at 360×360 with the synthetic profile (JPEG `10835ea07b45be7a7a72d7fd32a738c43819fc631e5cb7f9285836b63ec6786b`). The full title and numeric editor link fit, and the mapped-output warning is readable above the start of the output card. The percentage actions need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/fan.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `17f17ca0fda59c1ebbc896a6aee53e6b2f7eea03098e48cac185aad4fd3a7107`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `1b0a948054ee88dbaad580a3846461085dd4b93bcb61c28d4bffbe9e6904a29f` for prusa. The mapping requirement, Numeric setpoint and fan mapping fit. Further controls start below the scroll cue. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `460e75f7e542aab2591e045f097bc747e61984cc28d51983b56ba3b75817a2fa`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Related proposals on resolved shared body: [fan.md](../../shared-screens/machine-v1/outputs/fan.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
