# Probe and reference — screen design history

**Source:** [probe.yaml](probe.yaml) · ID `plotter-probe` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `66114162a9cee2514d917f1a909b7afe5cd0a06f7ce7b2ca08437a5cbeaac4f0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Probe signal and Z reference readings.

- Route alias: `examples/shared-screens/machine-v1/common/probe.yaml` · [probe.md](../../shared-screens/machine-v1/common/probe.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Move] Manual movement > [Probe] Probe and reference
- Plot workflow > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Probe and reference] Probe and reference
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Probe] Probe and reference

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1224/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2367/−506).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−3088).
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


### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../docs/research/screen-reviews/plotter/probe.md). Historic evidence; reconcile actual current revision before acting.

# Probe and tool length Historical round browser first frame at 360×360 with the synthetic profile (JPEG `765c01a5c02971551208c3dbd3542eca53f71a12d07082737bc5873ec9b225f2`). The heading ellipsizes. Unknown probe input, synthetic Z position and Refresh probe state fit. Lower content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/probe.md#historical-desktop-preferences-probe-and-output-batch). No action was invoked. JPEG SHA-256 `d076660b96ba4668f9d05bb551fb35c21677fb76a7d29bedb3fbffca043451b3`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e91cdf66c2ddc3793aa60278706261f56f84384d3bef6924784e642677845caf` for plotter. The missing probe reading and Z position of 30 fit. The following control begins at the lower scroll edge, with both footer buttons visible. No control was activated.

Related proposals on resolved shared body: [probe.md](../../shared-screens/machine-v1/common/probe.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
