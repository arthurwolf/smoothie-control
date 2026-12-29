# Probe and reference — screen design history

**Source:** [probe.yaml](probe.yaml) · ID `prusa-probe` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c339e8ed7cfa46fcf7781c47a972253e6b499d7b3ed31b86a15fd53370fa7ca7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Probe signal and Z reference readings.

- Route alias: `examples/shared-screens/machine-v1/common/probe.yaml` · [probe.md](../../shared-screens/machine-v1/common/probe.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Control] Control > [Move axis] Manual movement > [Probe] Probe and reference
- Home > [Control] Control > [Calibration and tests] Bed and calibration > [Probe observation] Probe and reference
- Home > [More controls] More controls > [Installed peripherals] Installed peripherals > [Probe] Probe and reference

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1224/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2368/−506).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3088).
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

3.49-inch bar, landscape prusa/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/probe.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../docs/research/screen-reviews/prusa/probe.md). Historic evidence; reconcile actual current revision before acting.

# Probe and tool length Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7a64f765341a2647790ec081ae810f304ea97a108b9a22b6203008e1a221e895`). The heading ellipsizes. Unknown probe input, synthetic Z position and Refresh probe state fit. Lower content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/probe.md#historical-desktop-preferences-probe-and-output-batch). No action was invoked. JPEG SHA-256 `d076660b96ba4668f9d05bb551fb35c21677fb76a7d29bedb3fbffca043451b3`. ## Historical compact observation and editor review 256×144 engine viewport, retained browser preview, synthetic fixture. Byte-identical to the [inspected initial frame](../universal-small/probe.md#historical-compact-observation-and-editor-review). No control was activated. JPEG SHA-256 `9d7e0cb3e0b555c5423b12a32d159e25043b0d07624269140a504af5f76500f8`.

Related proposals on resolved shared body: [probe.md](../../shared-screens/machine-v1/common/probe.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
