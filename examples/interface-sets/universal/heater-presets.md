# Heater presets — screen design history

**Source:** [heater-presets.yaml](heater-presets.yaml) · ID `universal-heater-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `898bdceab761a71e4a51c16e692d664630d602e5c5f9e0b50c4f589a78192e15` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap temperature presets for the hotend or heated bed (chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/outputs/with-extruder/heater-presets.yaml` · [heater-presets.md](../../shared-screens/machine-v1/outputs/with-extruder/heater-presets.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Hotend] Heater presets
- Machine dashboard > [Hotend] Heaters > [Hotend] Heater presets
- Machine dashboard > [Move] Manual movement > [Filament setup] Filament > [Hotend controls] Heater presets

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2364/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4093/−2332).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−4112).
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

3.49-inch bar, landscape universal/heater-presets.yaml 8 10.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/heater-presets.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/heater-presets.yaml 11 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/heater-presets.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/heater-presets.yaml 4 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../docs/research/screen-reviews/universal/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

# Heater presets Source is `examples/interface-sets/universal/heater-presets.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `2880e5b3c0c4d038943323cf3e3bc0530ce4b9b544c156ea090ebb54d67f2231`). The numeric setpoint link and output authorization warning fit. The mapping value reaches the scrolling boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `45d7ee63164397b9d854f692e12c2e1c2200f61e4a8af30b91470102fde2daba`. Editor link, mapping warning and hotend mapping fit. Historical desktop Universal browser replay JPEG SHA-256 `4f9057b2d35e85bd301bb583622c92e9038ad29e3de0d9720ee0ff1dd13ad991`. Mapping caveat and six preset actions fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `ba967a0ddb8bdae732e403d21d2ddfdeed8aafae99dc874efe5885403d96809e`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Related proposals on resolved shared body: [heater-presets.md](../../shared-screens/machine-v1/outputs/with-extruder/heater-presets.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
