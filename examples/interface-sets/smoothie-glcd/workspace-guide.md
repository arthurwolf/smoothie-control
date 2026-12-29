# All tasks — screen design history

**Source:** [workspace-guide.yaml](workspace-guide.yaml) · ID `smoothie-glcd-workspace-guide` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `35695e269c0d05ec2cc0fb6cc37a70273803bb14fa960efd7145b892610b96b4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Index of the main task areas (preparation, jobs, health, motion, observations).

- Route alias: `examples/shared-screens/machine-v1/common/workspace-guide.yaml` · [workspace-guide.md](../../shared-screens/machine-v1/common/workspace-guide.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Settings] Settings and information > [All tasks] All tasks
- Watch > [Menu] Main menu > [More controls] More controls > [All tasks] All tasks

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1146/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1563/−550).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−2153).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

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

3.49-inch bar, landscape smoothie-glcd/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/workspace-guide.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/workspace-guide.yaml 7 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/workspace-guide.yaml 6 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../docs/research/screen-reviews/smoothie-glcd/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

# Workspace guide Historical round browser first frame at 360×360 with the synthetic profile (JPEG `455696c7387185cd3f7f5c8daad82424d1404ead4b6bbd81e4e1c6f73f7511eb`). Preparation library and Job lifecycle fit below the readable introduction. The historical title ends after Workspace and further destinations continue beyond the scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `fdbda04bda63f0fae1e71cc7edc6ec7896bb4734ff036c72cfca269dffd9ec1c` for smoothie-glcd. The operating sequence guidance and all seven destinations fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e5b91e5917fc1e0860263700dd77a89cebdd0f51c0f3b69f7c6b927e27606904` for smoothie-glcd. Opening guidance, Preparation library and Job lifecycle are visible above the scroll cue and footer. No control was activated.

Related proposals on resolved shared body: [workspace-guide.md](../../shared-screens/machine-v1/common/workspace-guide.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
