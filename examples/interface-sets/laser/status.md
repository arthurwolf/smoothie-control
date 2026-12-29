# Status — screen design history

**Source:** [status.yaml](status.yaml) · ID `laser-status` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4a11e1e4bebc4d8a10fa99bd7a814f6f501519a9a2971d3c7b3b206de8947a96` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current machine state and axis positions, with a link to detailed observations.

- Route alias: `examples/shared-screens/machine-v1/common/status.yaml` · [status.md](../../shared-screens/machine-v1/common/status.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Job] Job > [Machine observations] Status
- Laser workflow > [Job] Job > [Laser monitor] Laser monitor > [Machine observations] Status
- Laser workflow > [Move] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis > [Machine status] Status

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1422/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5130/−889).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−5657).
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

3.49-inch bar, landscape laser/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/status.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../docs/research/screen-reviews/laser/status.md). Historic evidence; reconcile actual current revision before acting.

# Status Source is `examples/interface-sets/laser/status.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `72b2d3a1cf8abe5a4bb1a8dab5b286c482eadd48abaa7d306a25a67e34b7994f`). The historical title truncates. Idle and X/Y fit. Z/A values reach the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `cce9b22fbb57d2800364a440225d03af71e76d7994e2543e6483c19787c8e6a7` for laser. The initial viewport is byte-identical to the frame documented in the [marlin status review](../marlin/status.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `d0a623ded981b452b8c60d0e084343faab7d125a7dc68794e01c8750f618bbec`. Idle and both axis values fit. Additional readings begin below the scroll cue. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

Related proposals on resolved shared body: [status.md](../../shared-screens/machine-v1/common/status.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
