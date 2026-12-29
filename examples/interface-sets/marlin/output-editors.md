# Mapped output controls — screen design history

**Source:** [output-editors.yaml](output-editors.yaml) · ID `marlin-output-editors` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4e88c85ca3d57900cdce3c5c9aacae80147ab55492f037b8c6346babb0426b82` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of precise output controls (hotend, bed, fan, spindle).

- Route alias: `examples/shared-screens/machine-v1/outputs/output-editors.yaml` · [output-editors.md](../../shared-screens/machine-v1/outputs/output-editors.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Configuration] Configuration > [More controls] More controls > [Installed peripherals] Installed peripherals > [Precision output controls] Mapped output controls

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+828/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+45/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−858).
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

3.49-inch bar, landscape marlin/output-editors.yaml 3 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/output-editors.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/output-editors.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../docs/research/screen-reviews/marlin/output-editors.md). Historic evidence; reconcile actual current revision before acting.

# Mapped output controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ff3fc8a136425356560fcf0f75c4daf5b4d4a7328bbc5537b687910c10fd8ff8`). The heading truncates, with Outputs and wire units explained in the card. Hotend setpoint fits and Build plate setpoint begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop diagnostics overview 1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/output-editors.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `377d1e50bdd464405d80fc1d4d766bc33840961791550f21a2ca2916940cd7dc`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c21ebbbb4b0aec5dbd47e5f581f7ad93b4e75c87a107abd4fd36d32fbc6b6ac8` for marlin. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `e9ed3572101766f0d98672fda45593b74afae8ca6845322c437b29c8cbb14b40`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `4010fb79b906d0d16863c3806e3eecfd7a524df2e9a03a0b9ac962b440230fbd`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

Related proposals on resolved shared body: [output-editors.md](../../shared-screens/machine-v1/outputs/output-editors.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
