# Connection — screen design history

**Source:** [connection.yaml](connection.yaml) · ID `universal-connection` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `08d727964aff6e5faad5b425d2f3e7190f42033cf7a15f6ca0e335ff19283f34` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Route alias: `examples/shared-screens/machine-v1/common/connection-alt.yaml` · [connection-alt.md](../../shared-screens/machine-v1/common/connection-alt.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Prepare] Connection
- Machine dashboard > [Settings] Settings and information > [Connection] Connection
- Machine dashboard > [Job] Job > [Job recovery] Job recovery > [Connection] Connection

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2887/−247).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−3312).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1/−1).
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

3.49-inch bar, landscape universal/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #saved31
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved31). Historic evidence; reconcile actual current revision before acting.

Connection: Bring status and recovery actions together. Give the combined controller and machine state priority over the duplicate line.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../docs/research/screen-reviews/universal/connection.md). Historic evidence; reconcile actual current revision before acting.

# Universal connection ## Browser initial 256×144 Transport state and Refresh status fit. A narrow fraction of the next text row is visible at the scroll edge. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `aaebaab3576b2ce06a273aed27d88b22718cbf9c6c60cf7524c18e24dc9f1006`. ## Browser initial 1280×720 desktop The connected state, Refresh status, configuration link and final guidance fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `b5444e186e166d3a97c089628d21d6f9b798a1a04c9a032b6ce9ddee3574379e`. ## Browser initial 360×360 round The connected readout, host guidance and Refresh status fit. Further content needs scrolling. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `fffa13846486e8acac12c8ad4cd67a3c75b90277e8ca0f1e6ab65f78d94a63fc`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Related proposals on resolved shared body: [connection-alt.md](../../shared-screens/machine-v1/common/connection-alt.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
