# Status — screen design history

**Source:** [status.yaml](status.yaml) · ID `prusa-status` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `47e7593f9718d735ccfbdaa23a125ba11c2ecea647693272ad7139462af1f5ee` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current machine state and axis positions, with a link to detailed observations.

- Route alias: `examples/shared-screens/machine-v1/common/status.yaml` · [status.md](../../shared-screens/machine-v1/common/status.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Job] Job > [Machine observations] Status
- Home > [More controls] More controls > [Status] Status
- Home > [Job] Job > [Print monitor] Print monitor > [Machine observations] Status

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1422/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5130/−889).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−5656).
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

3.49-inch bar, landscape prusa/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #saved18
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved18). Historic evidence; reconcile actual current revision before acting.

Machine status: The fourth axis stretched across the panel with its value stuck to one side. Center the readings and their labels consistently.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../docs/research/screen-reviews/prusa/status.md). Historic evidence; reconcile actual current revision before acting.

# prusa status ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and X/Y values with their units are legible. The down marker indicates more readings. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `3363a3408641d0dcbd518540ebe84617c8d7c4a1a54ba7c814896e9d77f3dc7b`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/status.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `cce9b22fbb57d2800364a440225d03af71e76d7994e2543e6483c19787c8e6a7`. ### Historical Prusa round initial viewport follow-up 360×360 browser viewport. The historical header truncates, the Idle and X/Y readings fit, and the lower readings meet the scroll boundary. Exact JPEG SHA-256 `43a23e2ae87c31cd901f8ee74911746b24d16bf3ed96b965451a27922d1be095` for prusa. No control was activated. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

Related proposals on resolved shared body: [status.md](../../shared-screens/machine-v1/common/status.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
