# Tool selection — screen design history

**Source:** [tools.yaml](tools.yaml) · ID `universal-tools` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b2fbd57e51579ef361e375646db66e16b8efa62f7a2edd46a21b04bb53a181c6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose the active tool (T0 to T3) and see which one is reported.

- Route alias: `examples/shared-screens/machine-v1/motion/tools.yaml` · [tools.md](../../shared-screens/machine-v1/motion/tools.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Tasks] Turning preparation > [Tool selection] Tool selection
- Machine dashboard > [Files] Files > [Review] Review job > [Tool selection] Tool selection
- Machine dashboard > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates > [Tool selection] Tool selection

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1110/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−15).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1164).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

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

3.49-inch bar, landscape universal/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/tools.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-38
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-38). Historic evidence; reconcile actual current revision before acting.

Tool selection: The tool chooser reports the current tool and keeps request feedback when returning from tool detail. It allows selection to be reviewed before a machine request. Session transcript line 31789. Before route examples/interface-sets/universal/tools.yaml · source SHA-256 96fc41db005bb2aafac942abf62ba805a652c62c39cc25bd9712b79652ffc8d4 After route examples/interface-sets/universal/tools.yaml · source SHA-256 f2b40d7a91814859226dbcc3bbc8d62a979c607aa2cbfb0d5d66f586a99c4f36 Selected rendered-source diff

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../docs/research/screen-reviews/universal/tools.md). Historic evidence; reconcile actual current revision before acting.

# Tools Source is `examples/interface-sets/universal/tools.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `320a7ea3979c5df570868092976fc4a201675cc8260ca770ea26a2138a2da82d`). The first three tool detail links fit. The fourth requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `82457da11a55f5e260a0e5713438dad006d5d4948c894643f48466be1a2c91ee`. Four tool links fit; the next card begins just above the footer. Historical desktop Universal browser replay JPEG SHA-256 `896c9537d1561f3a2f14dd29d832d9f705c21d89e0b9783036c5a980fb8be66d`. Four detail links, current tool caveat and four selection buttons fit. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

Related proposals on resolved shared body: [tools.md](../../shared-screens/machine-v1/motion/tools.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
