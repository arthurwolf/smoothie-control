# Connection — screen design history

**Source:** [connection.yaml](connection.yaml) · ID `lathe-connection` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `55124de775031f01d62f789c85ba42caea35133879a0031766641c6d71c4c2fd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Route alias: `examples/shared-screens/machine-v1/common/connection-alt.yaml` · [connection-alt.md](../../shared-screens/machine-v1/common/connection-alt.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Settings] Settings and information > [Connection] Connection
- Lathe operating modes > [Job] Job > [Job recovery] Job recovery > [Connection] Connection
- Lathe operating modes > [Settings] Settings and information > [Health] Machine health > [Connection] Connection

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


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/connection.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../docs/research/screen-reviews/lathe/connection.md). Historic evidence; reconcile actual current revision before acting.

# Lathe connection ## Browser initial 256×144 The connected readout and Refresh status are visible. There is more content below the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `aae7c1e6b2863eef6900ebddcd712b8a7e880294687b9d037f36ec4605d0e37e`. ## Browser initial 360×360 round Connected status, guidance and Refresh status fit above the indicator. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `e08d6cf34c108a6e2eee1eafe0b1da67b81bcd343dedd544773b951c16965878`. Historical desktop Lathe browser replay JPEG SHA-256 `2716f25f731d09620ffa0e2527370c1ef3bd02a8829d1cc45519c83ed59ea001`. The connected state, refresh and configuration links fit. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Related proposals on resolved shared body: [connection-alt.md](../../shared-screens/machine-v1/common/connection-alt.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
