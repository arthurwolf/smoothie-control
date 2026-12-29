# Override controls — screen design history

**Source:** [override-overview.yaml](override-overview.yaml) · ID `plotter-override-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f1090917d52f98dd6114e2c7fbe3ea8020c7a1b5d398b4f17a97a497b4220110` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See one override's current value and open its adjustment.

- Route alias: `examples/shared-screens/machine-v1/overrides/without-extruder/override-overview.yaml` · [override-overview.md](../../shared-screens/machine-v1/overrides/without-extruder/override-overview.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Files] Files > [Review] Review job > [Media setup] Media setup > [Drawing speed] Override controls

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2521/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3957/−2508).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3959).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch plotter/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/override-overview.yaml · retro · 172 31.37 29.16 +7.0% 40

### Historical comparison or proposal — screen-layout-trials.html #saved16
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved16). Historic evidence; reconcile actual current revision before acting.

Feed override: Separate the reported percentage from the selectable percentages. Center precision adjustment in its large target.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../docs/research/screen-reviews/plotter/override-overview.md). Historic evidence; reconcile actual current revision before acting.

# Feed override Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ed419032e04277a3be0ef1cb59dafcb80fda9ae02a96054671ebcd4951b3cfb6`). The title, Precision adjustment, missing reported percentage and first preset are readable. Additional presets continue below the initial scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-overview.md#browser-initial-1280720-desktop). SHA-256 `c9d2dcb3c0659dd5f7b913778067d9695b204f61a7f400bedf33a0d3d14fe5ca`. Interaction and alternate states require separate evidence. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-overview.md#browser-initial-256144-compact). SHA-256 `7acfd2eb353e9618cba19cfb4f9a6de3dbefb26134bb6b57e2869458665d5646`. Scrolled positions and action behavior require separate evidence.

Related proposals on resolved shared body: [override-overview.md](../../shared-screens/machine-v1/overrides/without-extruder/override-overview.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
