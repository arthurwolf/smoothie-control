# Mapped output controls — screen design history

**Source:** [output-editors.yaml](output-editors.yaml) · ID `universal-output-editors` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ef6c2766aa52fd75ab39b46bed844ca43104c31e4a7afda84e3a39ed1e6e8053` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of precise output controls (hotend, bed, fan, spindle).

- Route alias: `examples/shared-screens/machine-v1/outputs/output-editors.yaml` · [output-editors.md](../../shared-screens/machine-v1/outputs/output-editors.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Precision output controls] Mapped output controls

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

3.49-inch bar, landscape universal/output-editors.yaml 4 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/output-editors.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/output-editors.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/output-editors.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../docs/research/screen-reviews/universal/output-editors.md). Historic evidence; reconcile actual current revision before acting.

# Output editors Source is `examples/interface-sets/universal/output-editors.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `951f7a82b3a7f1c9ad67b5364fe516b273a6c772421eca7a35f55e815385d879`). The historical title is truncated. The Outputs explanation and Hotend setpoint link fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `1bd4bdc6367881cabb90b9b7fae3fb8e118589e3d0d9c5639a3f9a1bb349a656`. The mapping explanation fits. Hotend setpoint is visible above the footer. Historical desktop Universal browser replay JPEG SHA-256 `f0f06e0e4c2484088ee0021ff60fd2e0885241837d06c9372e535c53afe268ab`. Output card and all five editor links fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `4d6ae277ad6f3d75dbd1a47e4cafb6772ed0d68ecbf9b24986ef4ad830d7e7cd`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `5d93b039ee4edd79a03d9e74a017433c931637950e821390e9642909467bbd7f`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

Related proposals on resolved shared body: [output-editors.md](../../shared-screens/machine-v1/outputs/output-editors.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
