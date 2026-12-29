# Tool — screen design history

**Source:** [tool-detail.yaml](tool-detail.yaml) · ID `plotter-tool-detail` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ea643e2e0ac41a2875a9b53f780da423d83c4ea1c5aef6fe0fca4d461723ac19` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Request a tool change to the chosen tool (parameter) and see which tool is reported.

- Route alias: `examples/shared-screens/machine-v1/motion/tool-detail.yaml` · [tool-detail.md](../../shared-screens/machine-v1/motion/tool-detail.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Prepare] Drawing preparation > [Pen] Pen and media > [Tool numbers] Tool selection > [T0 details] Tool

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+1017/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2825/−292).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3539).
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

3.49-inch bar, landscape plotter/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #saved20
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved20). Historic evidence; reconcile actual current revision before acting.

Tool selection: The motion consequence was easy to miss. Stronger text keeps it visible beside the reported tool and request.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../docs/research/screen-reviews/plotter/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

# Tool detail Historical round browser first frame at 360×360 with the synthetic profile (JPEG `12a1947d2ae50976859b88188528ecceeaace0e9f63715147e8afce125149373`). Parameter 3, both warnings, and the disabled action fit. Lower navigation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/tool-3.md#browser-initial-1280720-desktop). SHA-256 `ad18d892ad0160b94aa60d08cd06954e5e54a371e8bd8476d320fe88f795817e`. Interaction and alternate states require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `b7edc4d0a62f0ebd9493e7ad873f4a2edfdbb3782fdd1c03588636a846fa4ef6` for plotter. Tool 3 is named in both header and request. The full warnings fit above the request, with further observations below the scroll edge. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

Related proposals on resolved shared body: [tool-detail.md](../../shared-screens/machine-v1/motion/tool-detail.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
