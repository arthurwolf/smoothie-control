# Connection — screen design history

**Source:** [connection.yaml](connection.yaml) · ID `plotter-connection` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b44e22fe077c145a20a16ca1d6c0423f31ba6ff3849daff8e943203881c66dd6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Route alias: `examples/shared-screens/machine-v1/common/connection-alt.yaml` · [connection-alt.md](../../shared-screens/machine-v1/common/connection-alt.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Settings] Settings and information > [Connection] Connection
- Plot workflow > [Job] Job > [Job recovery] Job recovery > [Connection] Connection
- Plot workflow > [Settings] Settings and information > [Health] Machine health > [Connection] Connection

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2887/−247).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−3312).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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

None None → None; viewport None×None None, fixture None, baseline source . observed: Four explicit actions fit square geometry and configuration support not reported is readable above nav. recommendation: Preserve compact 2×2 hierarchy; verify inferred capability labeling in live fixtures.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-a7f85cba8384e066d8156a44
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-a7f85cba8384e066d8156a44). Historic evidence; reconcile actual current revision before acting.

plotter/connection.yaml: shared/machine-v1/common/connection-alt.yaml · synthetic-connected-idle-v1 Observed: Four explicit actions fit square geometry and configuration support not reported is readable above nav. Recommendation: Preserve compact 2×2 hierarchy; verify inferred capability labeling in live fixtures.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../docs/research/screen-reviews/plotter/connection.md). Historic evidence; reconcile actual current revision before acting.

# plotter connection ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The connected transport state, two-line connection guidance and Refresh status are legible. The down marker indicates more connection details. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `8000acfb7252787d9eed349ba330f34a49f062d95579df5eac76a3f171b95308`. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/connection.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `3ba1baf1ab42b8ba0038433058ad4ac1fe3a5eb91280ffbd25128f71204d7581`. ### Historical Plotter round initial view 360×360 browser viewport, scaled overview. Connected, the host-control advisory and Refresh status fit. Exact JPEG SHA-256 `c20447e562c97fa7cadace35cefac6a4b9778d89d27292f731d82102d245c0c7` for plotter. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Related proposals on resolved shared body: [connection-alt.md](../../shared-screens/machine-v1/common/connection-alt.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
