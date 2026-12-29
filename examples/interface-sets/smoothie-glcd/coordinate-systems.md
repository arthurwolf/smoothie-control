# Inspect work systems — screen design history

**Source:** [coordinate-systems.yaml](coordinate-systems.yaml) · ID `smoothie-glcd-coordinate-systems` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d66296ed8d3ddbe0ed3de793ffd6fa963081a7530bef1228f3dc44acaa8d726e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pick which of the work coordinate systems G54 to G59 to look at or use.

- Route alias: `examples/shared-screens/machine-v1/motion/coordinate-systems.yaml` · [coordinate-systems.md](../../shared-screens/machine-v1/motion/coordinate-systems.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [Probe] Probe and reference > [Inspect work systems] Inspect work systems
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [Inspect work systems] Inspect work systems
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Tool selection] Tool selection > [T0 details] Tool > [Work coordinate systems] Inspect work systems

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+873/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−909).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+19/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−3).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/coordinate-systems.yaml 11 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../docs/research/screen-reviews/smoothie-glcd/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

# Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b3667eed966916c0c0034aa2a8269c8161eff0438992f1904ef4b47a6feebb57`). The Work origins card and G54 destination are readable. The historical header abbreviates before coordinate systems and G55 enters at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop coordinate review 1280×720 engine viewport, scaled overview, synthetic fixture. All six coordinate-system destinations and the Work origins explanation fit above the fixed footer. No control was activated. JPEG SHA-256 `8d837f1f77118b920813813254510ddc4d6ccd2638f67b5e274bd81a44511c27`. ## Historical compact operations review 5 256×144 engine viewport, 384×216 retained image, synthetic fixture. Byte-identical to the [inspected initial frame](../prusa/coordinate-systems.md#historical-compact-operations-review-5). No control was activated. JPEG SHA-256 `a000a0da468d5e90ca547c2bc01fb965b210d4c21dc26be228bf89e514066d14`.

Related proposals on resolved shared body: [coordinate-systems.md](../../shared-screens/machine-v1/motion/coordinate-systems.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
