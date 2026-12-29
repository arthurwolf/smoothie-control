# Connection — screen design history

**Source:** [connection.yaml](connection.yaml) · ID `laser-connection` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f1910ed824f67d4010f8b8020233f36d9e886f47b1a21b2f48bb75559b373819` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the controller connection state and firmware identification, with links to set up or detect the controller. This is where to go when the panel says disconnected.

- Route alias: `examples/shared-screens/machine-v1/common/connection.yaml` · [connection.md](../../shared-screens/machine-v1/common/connection.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Settings] Settings and information > [Connection] Connection
- Laser workflow > [Job] Job > [Job recovery] Job recovery > [Connection] Connection
- Laser workflow > [Settings] Settings and information > [Health] Machine health > [Connection] Connection

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+165/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3374/−300).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3910).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1/−1).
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

3.49-inch bar, landscape laser/connection.yaml 4 22.5 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/connection.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/connection.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-02dcf4a6c2e67fac96a03b61
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r6-screen-02dcf4a6c2e67fac96a03b61). Historic evidence; reconcile actual current revision before acting.

Connection screen leaves capability evidence vague: connection.yaml → shared/machine-v1/common/connection.yaml · synthetic-connected-idle-v1 Observed: Connected · Idle and configuration support not reported are distinct, but the identity and transport evidence are absent from this view. Four large readable buttons and clear footer fit; spare vertical space is considerable. Recommendation: Show actual transport/controller identity and last successful status update if reported; retain explicit unknowns rather than implying readiness. Component candidate: statuscard. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../docs/research/screen-reviews/laser/connection.md). Historic evidence; reconcile actual current revision before acting.

# Laser connection ## Browser initial 256×144 The connected readout and Refresh status are visible. There is more content below the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `ef5203e0c6e58a213fa621d0c767c6cdaaa4ed77d139f60a55180069fe8b9925`. ## Browser initial 360×360 round Connected status, guidance and Refresh status fit above the indicator. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `91011678f01d67f2207206996dfa2873147f3286075b8a2023324534bb269252`. Historical 720p browser replay JPEG SHA-256 `3ba1baf1ab42b8ba0038433058ad4ac1fe3a5eb91280ffbd25128f71204d7581` for laser. The initial viewport is byte-identical to the frame documented in the [marlin connection review](../marlin/connection.md). Interaction is tracked separately. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Related proposals on resolved shared body: [connection.md](../../shared-screens/machine-v1/common/connection.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
