# Absolute move — screen design history

**Source:** [absolute-move.yaml](absolute-move.yaml) · ID `lathe-absolute-move` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c1f0cac9f0da0a13178e0e3bb1e18e89d60ddff2e04b7c5a2c0fa18ee643b4e1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move the tool head to a chosen XY position by tapping a map of the machine bed. The tap must be armed first, so check the arm state, the position readout and what happens when the position is unknown.

- Route alias: `examples/shared-screens/machine-v1/common/absolute-move.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Move] Manual movement > [XY map] Absolute move
- Lathe operating modes > [Move] Manual movement > [Jog X] Jog axis > [XY map] Absolute move

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3859/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3847).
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

2.41-inch lathe/absolute-move.yaml 5 12.0 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/absolute-move.yaml 5 6.6 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/absolute-move.yaml 5 5.4 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/absolute-move.yaml 5 26.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/absolute-move.yaml roobot · 800 px 47.96 51.89 +3.933

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/absolute-move.yaml · roobot · 800 × 480 49.62 46.68 +5.9%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/absolute-move.yaml · roobot · 800 43.00 42.15 +2.0% 35

### Historical comparison or proposal — shift-notes.html #iris-screen-42c70fec37f3b52b06812478
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-42c70fec37f3b52b06812478). Historic evidence; reconcile actual current revision before acting.

Lathe absolute move opens an XY-specific shared map: absolute-move.yaml → shared/machine-v1/common/absolute-move.yaml · synthetic-connected-idle-v1 · blueprint-dark Observed: 640×480 lathe route resolves to shared/machine-v1/common/absolute-move.yaml and shows “XY travel limits missing,” empty XY grid, disabled Enter XY. Actual fixture is intentionally all-machine hybrid without travel limits; screenshot shows the unsupported map state, not a failed XZ machining operation. Recommendation: Reproduce on an exact synthetic X/Z-only lathe configuration and navigate from Move. If XY remains offered with no Y, gate the navigation or provide an axis-appropriate view. Do not change motion behavior or invent limits; keep controls unavailable until confirmed. Component: empty_state · draft only for missing-limits explanation; retest with X/Z fixture. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-24a8c23c26807bee9d9b6fa7
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-24a8c23c26807bee9d9b6fa7). Historic evidence; reconcile actual current revision before acting.

Square lathe still opens XY-only map: absolute-move.yaml → shared/machine-v1/common/absolute-move.yaml · synthetic-connected-idle-v1 Observed: Visible XY travel limits missing, XY grid blank, Enter XY muted and footer fits. Second geometry reproduces the same shared-route issue under hybrid fixture. Recommendation: Retest X/Z-only authored controller fixture and actual navigation; only propose appropriate axis route or gate if confirmed. Component: empty_state. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-e3b9bccd2b00334f3a976069
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r6-screen-e3b9bccd2b00334f3a976069). Historic evidence; reconcile actual current revision before acting.

Portrait lathe still routes to an XY map: absolute-move.yaml → shared/machine-v1/common/absolute-move.yaml · synthetic-connected-idle-v1 Observed: Large blank grid headed XY travel limits missing, Enter XY muted. Same underlying route observed in R4/R5, reproduced at portrait geometry. Recommendation: Actual X/Z-only synthetic fixture and navigation needed; route must reflect configured axes, not assume a fault based on this hybrid fixture. Component candidate: empty_state. Proposal, not validated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
