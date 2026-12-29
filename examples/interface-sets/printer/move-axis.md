# Move axis — screen design history

**Source:** [move-axis.yaml](move-axis.yaml) · ID `printer-move-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b9ad319d79d67803c860134dfbd3480efe7f23e2805812cfb950f8214b9ae9f6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis with fine or travel steps (both chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/motion/move-axis.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2565/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+6405/−2489).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−6470).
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

3.49-inch bar, landscape printer/move-axis.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/move-axis.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/move-axis.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/move-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch printer/move-axis.yaml 4 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/move-axis.yaml light · 172 px 53.62 53.63 +0.007

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/move-axis.yaml · light · 172 × 640 54.06 49.16 +9.1%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/move-axis.yaml · light · 172 47.17 43.72 +7.3% 43

### Existing Markdown review (recorded at earlier revision) — move-axis.md
Source: [move-axis.md](../../../docs/research/screen-reviews/printer/move-axis.md). Historic evidence; reconcile actual current revision before acting.

# Move axis Source is `examples/interface-sets/printer/move-axis.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `c37af7fb5d86af4df9594a287664105c08d5e100f0673a6daa66f1406e136392`). The A fine guidance, both bounded request buttons and the reported position fit. The focus hint remains clear of the first button caption. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `740194c31e78666f71fa8dd6e7c8ca4923abfc72d4cc4fd7a4ee44a445ed645b`. Both concise fine labels and the configured-unit readout fit. Historical desktop Printer browser replay JPEG SHA-256 `16e741109f5fbc614768510962bf29d515c5c7d13e7bbc4b1b8e9eaadf31054c`. The short movement labels, configured-unit position and navigation links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
