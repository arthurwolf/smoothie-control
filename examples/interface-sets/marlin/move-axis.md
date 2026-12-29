# Move axis — screen design history

**Source:** [move-axis.yaml](move-axis.yaml) · ID `marlin-move-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `041c7872e14849aed27539c426e28aa4537e8f47ce976a4a7fe14ff319f1a4da` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis with fine or travel steps (both chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/motion/move-axis.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Motion] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis
- Info screen > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions > [X] Axis observations > [Fine movement] Move axis

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2565/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+6406/−2489).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−6470).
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


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/move-axis.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/move-axis.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/move-axis.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/move-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch marlin/move-axis.yaml 4 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/move-axis.yaml verre · 172 px 54.93 56.68 +1.744

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/move-axis.yaml retro · 172 px 55.28 55.63 +0.345

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/move-axis.yaml · retro · 172 × 640 51.96 49.52 +4.7%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/move-axis.yaml · verre · 172 × 640 52.60 49.63 +5.6%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/move-axis.yaml · verre · 172 46.52 44.17 +5.0% 44

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/move-axis.yaml · retro · 172 48.43 45.64 +5.8% 42

### Existing Markdown review (recorded at earlier revision) — move-axis.md
Source: [move-axis.md](../../../docs/research/screen-reviews/marlin/move-axis.md). Historic evidence; reconcile actual current revision before acting.

# Fine axis movement Historical round browser first frame at 360×360 with the synthetic profile (JPEG `28bbfb3b7ebf41518db3bad706c573e95b62bbf5aa69e39d2b23a0bd3cd2aae9`). The captured parameter is A at 0.01. The historical two action captions truncate the configured unit, while the position readout gives it in full. See the [shared axis caption repair](../cnc/axis-move-caption-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/move-a-fine.md#browser-initial-1280720-desktop). SHA-256 `0f86109ef593690ab6fc4767e680a4d91f808e52ea6de2c3707bf933514e5789`. Alternate states and interaction require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `ff894ea753dcbe6cc942bbc46bd082dc7d23972f113ffb52efa856b564cf3c69` for marlin. Both fine movement buttons lose the bottom of the wrapped “units” line in the historical frame. The [shared movement caption repair](../cnc/axis-move-caption-fit.md) covers this caption pattern. The position and footer fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
