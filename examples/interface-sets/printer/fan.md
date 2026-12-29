# Cooling fan — screen design history

**Source:** [fan.yaml](fan.yaml) · ID `printer-fan` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `791033ad0938c3df7c4cb0f4e1a81affbc532460f70a8aaaeb82ef748a3ae336` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the cooling fan output on the real machine, with delivery feedback.

- Route alias: `examples/shared-screens/machine-v1/outputs/fan.yaml` · [fan.md](../../shared-screens/machine-v1/outputs/fan.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Job] Job > [Tune] Tune job > [Fan] Cooling fan
- Printer dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Cooling fan] Cooling fan
- Printer dashboard > [Job] Job > [Tune] Tune job > [Fans] Fans > [Fan] Cooling fan

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1449/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+129/−33).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5505/−749).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−6295).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1/−1).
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

3.49-inch bar, landscape printer/fan.yaml 6 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/fan.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/fan.yaml 8 6.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/fan.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch printer/fan.yaml 7 52.9 x 5.4

### Historical comparison or proposal — shift-notes.html #iris-screen-0c8aaafb76d7f1290c736780
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-0c8aaafb76d7f1290c736780). Historic evidence; reconcile actual current revision before acting.

Fan presets look disabled without an explanation: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 · material-dark Observed: 480 portrait shows Numeric setpoint, reported cooling 0%, a row of very muted Off/25/50/75/100 controls, and extensive empty space. The image alone does not prove hit targets are disabled or why. Recommendation: Add a source-backed local eligibility reason if action unsupported; keep the reported value adjacent to numeric and preset controls. Reproduce supported, missing capability and job-state variants and inspect actual enabled state. Component: alert · draft render requested. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-0c8aaafb76d7f1290c736780
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-0c8aaafb76d7f1290c736780). Historic evidence; reconcile actual current revision before acting.

Muted fan presets reproduced: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Observed: Numeric setpoint and actual reading are visible, five presets remain muted, with no reason given. Recommendation: Render a local eligibility reason using existing context condition. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-6067e8666dfb7ef3be8f1efb
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-6067e8666dfb7ef3be8f1efb). Historic evidence; reconcile actual current revision before acting.

Tiny fan presets remain visually disabled with blank context: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Observed: All five percentages fit and 0% reported, but muted controls and empty body offer no explanation for unavailable actions. Recommendation: Add concise eligibility message for the same existing predicate, then inspect whether tiny size retains setpoint and current value. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-0c8aaafb76d7f1290c736780
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r6-screen-0c8aaafb76d7f1290c736780). Historic evidence; reconcile actual current revision before acting.

Cooling fan baseline reproduced: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Observed: Exact R5 PNG: reported cooling 0%, muted presets, numeric setpoint visible. Recommendation: Repair candidate alert ID and verify that it explains the absent fan context without implying a failure. Component candidate: alert. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../docs/research/screen-reviews/printer/fan.md). Historic evidence; reconcile actual current revision before acting.

# Fan Source is `examples/interface-sets/printer/fan.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `b883f97941204f60e2a3811f7f93ac1aeab096076d4ecc74ab2a0c55086e46fe`). The Numeric setpoint link and mapping caution fit. The mapping value reaches the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `e174b456f43e9690b79d26314978e362e6fd16bd4e3cf62c01c3462bba229231`. The editor link, mapping warning and fan mapping fit. Historical desktop Printer browser replay JPEG SHA-256 `74ede5e4f3181ee888c158716a3102bc6e8203b51d59ca7c96d59516fae69070`. The editor link, mapping guidance and all five output choices fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `77264ed9ae36d44da5b00b6d3f167fd4b838d8af2ab97fbf0a3f5e230bd7c778`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Related proposals on resolved shared body: [fan.md](../../shared-screens/machine-v1/outputs/fan.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
