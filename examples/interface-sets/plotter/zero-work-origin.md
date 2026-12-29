# Zero work origin — screen design history

**Source:** [zero-work-origin.yaml](zero-work-origin.yaml) · ID `plotter-zero-work-origin` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fa84e9ff6fd901b3e04cc313586e9bd3586777ef9bed8f19012f2b1ddfca19ee` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes of a chosen work coordinate system (parameter) at the current position.

- Route alias: `examples/shared-screens/machine-v1/motion/zero-work-origin.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [Set G55 origin…] Zero work origin
- Plot workflow > [Prepare] Drawing preparation > [Drawing origin] Inspect work systems > [G54] Work coordinates > [Set G54 origin…] Zero work origin

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2424/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4062/−2388).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−4087).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−1).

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

3.49-inch bar, landscape plotter/zero-work-origin.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/zero-work-origin.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/zero-work-origin.yaml 6 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/zero-work-origin.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch plotter/zero-work-origin.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/zero-work-origin.yaml light · 800 px 48.14 49.99 +1.841

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/zero-work-origin.yaml · light · 800 × 480 53.15 48.32 +9.1%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/zero-work-origin.yaml · light · 800 44.34 42.37 +4.4% 41

### Existing Markdown review (recorded at earlier revision) — zero-work-origin.md
Source: [zero-work-origin.md](../../../docs/research/screen-reviews/plotter/zero-work-origin.md). Historic evidence; reconcile actual current revision before acting.

# Zero work origin Historical round browser first frame at 360×360 with the synthetic profile (JPEG `aac67e035d99e253e16d7087214ccb1d1d70e6b7f0a8125c654671602c726e0c`). The captured parameter resolves to G59. The title and all three disabled action labels reflect it consistently. The third action reaches the scroll boundary. Other parameter values are separate matrix cases. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/zero-g59.md#browser-initial-1280720-desktop). SHA-256 `c712bd6d75875bcdc8e26bee2a4ecf101fccd2fa93e42ceee3d9c41bb5d06c28`. Interaction and alternate states require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `79acace8aaa94e8a1a0c4c08f0ef02022ed2a232bf11dc7b25cbbdf32fe6f183` for plotter. The named-axis warning and three subdued zero actions fit. The next row starts at the scroll cue above the fixed Back and Stop footer. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
