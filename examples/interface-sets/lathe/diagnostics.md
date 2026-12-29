# Machine diagnostics — screen design history

**Source:** [diagnostics.yaml](diagnostics.yaml) · ID `lathe-diagnostics` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `08e6b40f3f2c906b917f86507e03481d687acb4d7c0843004313cbf3766cff77` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Machine health readings in one place, with links to alarms, inputs, power, network and detection.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/overview.yaml` · [overview.md](../../shared-screens/machine-v1/diagnostics/overview.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics
- Lathe operating modes > [Settings] Settings and information > [Health] Machine health > [Diagnostics] Machine diagnostics
- Lathe operating modes > [Settings] Settings and information > [Manual console] Manual console > [Diagnostics] Machine diagnostics

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1218/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1218).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+19/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−2).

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

3.49-inch bar, landscape lathe/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/diagnostics.yaml 10 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../docs/research/screen-reviews/lathe/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

# Lathe diagnostics ## Browser initial 256×144 Inputs, Power and Network fit. The SD status card reaches the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `3b5c9360011a147a37492519d37570a2665973313e09df379e42b9aa33c23517`. Historical round Lathe browser replay JPEG SHA-256 `d629ed3cd6cc5d80c0342ac23c03a4bb949a7dff0c58145d7ecb653a0a06edf5`. Three diagnostic links fit. The next card starts near the scroll cue. Historical desktop Lathe browser replay JPEG SHA-256 `c568eb513c9932bfc67f5c603c4aa3c3019ac312e12453478279e99cc403ee4e`. Diagnostic destinations and readings fit above the footer. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Related proposals on resolved shared body: [overview.md](../../shared-screens/machine-v1/diagnostics/overview.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
