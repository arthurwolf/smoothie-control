# Jog axis — screen design history

**Source:** [jog-axis.yaml](jog-axis.yaml) · ID `laser-jog-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4206a623c1c63507f860886f4a6fe140add6c22ec6f192ea8ce1baa25215ce55` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis (given as a parameter) by fixed steps. Check the step choice, position readout and the reason shown when jogging is unavailable.

- Route alias: `examples/shared-screens/machine-v1/motion/jog-axis.yaml` · [jog-axis.md](../../shared-screens/machine-v1/motion/jog-axis.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Move] Manual movement > [Jog X] Jog axis
- Laser workflow > [Prepare] Laser preparation > [Focus] Focus setup > [Jog focus Z] Jog axis
- Laser workflow > [Move] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis > [Jog rotary axis] Jog axis

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2788/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4405/−2777).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−4403).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1/−1).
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

3.49-inch bar, landscape laser/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

laser/jog-axis.yaml · vector-defense · 800 165.89 160.35 +3.3% 35

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../docs/research/screen-reviews/laser/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

# Jog axis The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `2ae94cd95e940d530ac97150f7786107f06ee4bb6d880bf2593735064b778282` | [Reviewed frame](../marlin/jog-a.md) | Historical 144p browser replay JPEG SHA-256 `d8684657e1211eaf5bd238e7c92f4e13521cb398044d9e7ac163f34a0081bedb` for laser. The initial viewport is byte-identical to the frame documented in the [marlin jog-a review](../marlin/jog-a.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `ef30fbc5f017c310fdb643287d52548d90fd3b1787e8eef4e832924c81babf9c` for laser. The initial viewport is byte-identical to the frame documented in the [marlin jog-a review](../marlin/jog-a.md). Interaction is tracked separately. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

Related proposals on resolved shared body: [jog-axis.md](../../shared-screens/machine-v1/motion/jog-axis.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
