# Set G54 origin — screen design history

**Source:** [zero-confirm.yaml](zero-confirm.yaml) · ID `printer-zero-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `59928b2c10299b6d3bfb4aca2d3cc65a3bda89b4c2dcf565f1f58ce4fa7d3e60` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing G54 axes at the current position.

- Route alias: `examples/shared-screens/machine-v1/common/zero-confirm.yaml` · [zero-confirm.md](../../shared-screens/machine-v1/common/zero-confirm.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Set G54 origin…] Set G54 origin

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+639/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+57/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2286/−147).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−2809).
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

3.49-inch bar, landscape printer/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/zero-confirm.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/zero-confirm.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../docs/research/screen-reviews/printer/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

# Zero confirm Source is `examples/interface-sets/printer/zero-confirm.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `09d48a8c7baf7963b5107803bd7e146d063e95e8b06032b83b5ddae833a32dff`). The coordinate-change warning and two G54 targets fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `ab6fc43ead1403797a67686de299230939a4e5a9562b200bbab61fc7b91d996a`. The coordinate-change warning and all three actions fit. Historical desktop Printer browser replay JPEG SHA-256 `ae6ce11d8a1fc3f8933debe287b1a047e6692565d06996bfeb04470ba042c69c`. The coordinate-change warning and all three actions fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

Related proposals on resolved shared body: [zero-confirm.md](../../shared-screens/machine-v1/common/zero-confirm.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
