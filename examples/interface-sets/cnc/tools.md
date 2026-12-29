# Tool selection — screen design history

**Source:** [tools.yaml](tools.yaml) · ID `cnc-tools` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4c375bcab1777e23dd6f297ee1679b8b66e9973f98c231aa1ecd77216f67ed10` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose the active tool (T0 to T3) and see which one is reported.

- Route alias: `examples/shared-screens/machine-v1/motion/tools.yaml` · [tools.md](../../shared-screens/machine-v1/motion/tools.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Files] Files > [Review] Review job > [Tool selection] Tool selection
- CNC operating modes > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates > [Tool selection] Tool selection
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine > [Tool selection] Tool selection

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1110/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−15).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1164).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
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


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Tool selection unavailable and current tool unavailable are honest, but the large empty screen gives no route to learn why. recommendation: Show capability/connection context and a link to the relevant diagnostic screen; do not enable selection without capability.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/tools.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-26
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-26). Historic evidence; reconcile actual current revision before acting.

Tool selection: Small round Tool selection keeps the reported tool, request feedback, Back and Stop visible while the choices scroll. Session transcript line 122303. On small round panels, Tool selection keeps the controller-reported tool and request feedback visible while the tool list scrolls. Back and Stop stay visible when the encoder moves focus to a tool. Before route examples/interface-sets/cnc/tools.yaml · source SHA-256 0fb2cb3d4af47b3f6679d582a1d0c0cbdafeffcd0d081b275eee81d87d774c07 After route examples/interface-sets/cnc/tools.yaml · source SHA-256 f3d9646d12cd0580f9fad7da4dce17a05f379071e72696d235101b97c764919b Selected rendered-source diff

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../docs/research/screen-reviews/cnc/tools.md). Historic evidence; reconcile actual current revision before acting.

# CNC Tool selection Historical default-theme browser replay of `tools.yaml` with the synthetic profile. The [capture matrix](browser-capture-matrix-2.md) records the 256×144, 360×360 round and 1280×720 evidence. Compact shows four tool detail links and the current tool card starts at the old marker. Round truncates the title and the marker touches Tool 3 details. Landscape shows selection controls beneath the warning. Verify enabled and disabled states without activating machine requests. Additional themes, native rendering and physical input remain open. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

Related proposals on resolved shared body: [tools.md](../../shared-screens/machine-v1/motion/tools.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
