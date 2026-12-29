# Probe and reference — screen design history

**Source:** [probe.yaml](probe.yaml) · ID `marlin-probe` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `66758c6116a2bbeb8023f1f729e240d893f4a6fb90e78929a43ac0d5651aff90` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Probe signal and Z reference readings.

- Route alias: `examples/shared-screens/machine-v1/common/probe.yaml` · [probe.md](../../shared-screens/machine-v1/common/probe.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Motion] Manual movement > [Probe] Probe and reference
- Info screen > [Settings] Settings and information > [Health] Machine health > [All observations] Readings and controls > [Probe and reference] Probe and reference
- Info screen > [Menu] Main > [Configuration] Configuration > [More controls] More controls > [Installed peripherals] Installed peripherals > [Probe] Probe and reference

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1224/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2368/−506).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−3089).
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

3.49-inch bar, landscape marlin/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/probe.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../docs/research/screen-reviews/marlin/probe.md). Historic evidence; reconcile actual current revision before acting.

# Probe and tool length Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7af4d29d8b4afc7200b4331c6a6a13091d639211a15718dbea76a05124b7f0b3`). The heading ellipsizes. Unknown probe input, synthetic Z position and Refresh probe state fit. Lower content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. The unset probe input, simulated Z value of 30, Refresh probe state and subdued Run probing cycle action are visible. The advisory explaining the missing calibrated cycle fits. No action was invoked. JPEG SHA-256 `d076660b96ba4668f9d05bb551fb35c21677fb76a7d29bedb3fbffca043451b3`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `f29db718d5c490fb49795a239a01ae28305e3ff5b7d3ec3c5f13b790d862c8f9` for marlin. The missing probe reading and Z position of 30 fit. The following control begins at the lower scroll edge, with both footer buttons visible. No control was activated.

Related proposals on resolved shared body: [probe.md](../../shared-screens/machine-v1/common/probe.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
