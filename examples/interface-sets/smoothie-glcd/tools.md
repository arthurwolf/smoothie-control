# Tool selection — screen design history

**Source:** [tools.yaml](tools.yaml) · ID `smoothie-glcd-tools` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `423c54bb398942eb142b12121980f2d9918b23cc47e48b6be7f08a11735d1d7e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose the active tool (T0 to T3) and see which one is reported.

- Route alias: `examples/shared-screens/machine-v1/motion/tools.yaml` · [tools.md](../../shared-screens/machine-v1/motion/tools.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Tool selection] Tool selection
- Watch > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates > [Tool selection] Tool selection

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1110/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−15).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1164).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+19/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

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

3.49-inch bar, landscape smoothie-glcd/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/tools.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/tools.yaml blueprint-dark · 172 px 41.01 42.87 +1.857

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/tools.yaml · blueprint-dark · 172 × 640 41.23 40.25 +2.4%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/tools.yaml · blueprint-dark · 172 36.41 35.21 +3.3% 33

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../docs/research/screen-reviews/smoothie-glcd/tools.md). Historic evidence; reconcile actual current revision before acting.

# Tool selection Historical round browser first frame at 360×360 with the synthetic profile (JPEG `6349aad6e662f1f00a1279d213ea0c6bea67388c6f4d7e3287d10dd9dffb7424`). The complete heading and Tools 0–2 detail links fit. Tool 3 begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2190a32b7dfc00d7e15385ac88b7edb050ae1e9abc229651d81557ffe9ae56d5` for smoothie-glcd. The tool details, tool-change warning and selection actions fit. Further content follows the initial scroll edge. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `98b6dd0e7151e39b4d862c78536eb0a923c946b9062328aa5a929ffed9adb8dc` for smoothie-glcd. All four tool detail destinations fit above the scroll cue. Back and Stop remain visible. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

Related proposals on resolved shared body: [tools.md](../../shared-screens/machine-v1/motion/tools.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
