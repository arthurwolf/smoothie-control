# Tool — screen design history

**Source:** [tool-detail.yaml](tool-detail.yaml) · ID `printer-tool-detail` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4c09e00cadac327d2a299e5c6c15280ed952df9d617cb968dd3ebe3ccaaa9e20` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Request a tool change to the chosen tool (parameter) and see which tool is reported.

- Route alias: `examples/shared-screens/machine-v1/motion/tool-detail.yaml` · [tool-detail.md](../../shared-screens/machine-v1/motion/tool-detail.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates > [Tool selection] Tool selection > [T0 details] Tool

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+1017/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2825/−292).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3539).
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

3.49-inch bar, landscape printer/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/tool-detail.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../docs/research/screen-reviews/printer/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

# Tool detail Source is `examples/interface-sets/printer/tool-detail.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `0047054c630eaa3b51e35cf20a866aadd000c0a8d4071f97acab929dad34ad22`). Both tool-change warnings, the disabled tool 3 request and the missing reported tool all fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `8a26240cf51558b1860edee825f7a70d6ec2d3a7b24d71f15779fa975ecb5ab2`. Both warnings and the subdued tool request fit. The reported tool card starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `a45891c79df7e7888579caaff381a89f9c055798bc6d85423fb54bb21d621dad`. Both tool warnings, the subdued request and navigation links fit. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

Related proposals on resolved shared body: [tool-detail.md](../../shared-screens/machine-v1/motion/tool-detail.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
