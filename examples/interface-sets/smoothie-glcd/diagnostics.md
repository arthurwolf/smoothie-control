# Machine diagnostics — screen design history

**Source:** [diagnostics.yaml](diagnostics.yaml) · ID `smoothie-glcd-diagnostics` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c16416d41df5cd1b76754c30ab972b148b8ab825a4623ee2ba1172506688430e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Machine health readings in one place, with links to alarms, inputs, power, network and detection.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/overview.yaml` · [overview.md](../../shared-screens/machine-v1/diagnostics/overview.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Settings] Settings and information > [Diagnostics] Machine diagnostics
- Watch > [Settings] Settings and information > [Health] Machine health > [Diagnostics] Machine diagnostics
- Watch > [Settings] Settings and information > [Manual console] Manual console > [Diagnostics] Machine diagnostics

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


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Round diagnostic footer buttons visually overlap text/glyphs and bottom data card is clipped. recommendation: Use shorter responsive footer labels or simpler composition; keep Back/Home/Stop visually distinct and verify hit targets.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-7711be40ceddb09850835c3e
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-7711be40ceddb09850835c3e). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/diagnostics.yaml: shared/machine-v1/diagnostics/overview.yaml · synthetic-connected-idle-v1 Observed: Round diagnostic footer buttons visually overlap text/glyphs and bottom data card is clipped. Recommendation: Use shorter responsive footer labels or simpler composition; keep Back/Home/Stop visually distinct and verify hit targets.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../docs/research/screen-reviews/smoothie-glcd/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

# Smoothie Glcd diagnostics ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/diagnostics.md). SHA-256 `3b5c9360011a147a37492519d37570a2665973313e09df379e42b9aa33c23517`. Alternate states and interactions need separate evidence. ### Historical Smoothieware GLCD round initial view 360×360 browser viewport. The historical title truncates. Inputs, Power and Network fit, with SD status below the scroll edge. Exact JPEG SHA-256 `81537da927d6281f767babbee56758b46d2d9f541d6b1f6eda80e3d6a8695587` for smoothie-glcd. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `076545b2dc06d1326beb54d139a59e6e651bbd77a68f94d166162ba3ccc4dcdd` for smoothie-glcd. Inputs, Power and Network and the four unset observations fit. Alarms and Axis observations fit, with further destinations below the scroll cue. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Related proposals on resolved shared body: [overview.md](../../shared-screens/machine-v1/diagnostics/overview.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
