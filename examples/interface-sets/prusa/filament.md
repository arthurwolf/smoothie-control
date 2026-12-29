# Filament — screen design history

**Source:** [filament.yaml](filament.yaml) · ID `prusa-filament` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `21093b02770adc928c5a299973719cd7aed7ffaf4d8be219a0e6752f7722086b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Entry point for printer filament work, leading to preheating and extrusion override.

- Route alias: `examples/shared-screens/machine-v1/common/filament.yaml` · [filament.md](../../shared-screens/machine-v1/common/filament.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Filament] Filament
- Home > [Control] Control > [Move axis] Manual movement > [Filament setup] Filament
- Home > [More controls] More controls > [All preparation] Prepare machine > [Filament] Filament

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1101/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3214/−337).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3983).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−4).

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

2.41-inch prusa/filament.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/filament.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/filament.yaml 2 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #saved13
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved13). Historic evidence; reconcile actual current revision before acting.

Filament preparation: Measured and target values floated at the left. Center each pair and align the two links beneath them.

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../docs/research/screen-reviews/prusa/filament.md). Historic evidence; reconcile actual current revision before acting.

# Filament Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7344f3349df430761496065d6afba47639a9fbf625f28926c42b83a244784697`). Both navigation links fit. The historical title truncates and the long cold-extrusion policy note continues below the initial scroller edge. See the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/filament.md#browser-initial-256144-compact). SHA-256 `edbbbb6b9013326e4b54a1a8ae7d7b16ea8c40adbda0f05887b0851399e09e30`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/filament.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `7ed23fd7e7bfaecaee0de21e07180109cd151d3bdbb423a8a64c6f827fd86fa5`.

Related proposals on resolved shared body: [filament.md](../../shared-screens/machine-v1/common/filament.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
