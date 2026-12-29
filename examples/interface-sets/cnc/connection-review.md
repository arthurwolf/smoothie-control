# Connection review — screen design history

**Source:** [connection-review.yaml](connection-review.yaml) · ID `cnc-connection-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d1faa4f5b2f2c7924e117376f9415b8ec5ba4c1bfc30b1e0924e744194a7a083` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows whether the controller is connected and links to connection and alarm details.

- Route alias: `examples/shared-screens/machine-v1/connection/review.yaml` · [review.md](../../shared-screens/machine-v1/connection/review.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Settings] Settings and information > [Connection] Connection > [Overview] Connection review

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+642/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−642).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== cnc/connection-review.yaml []

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Connected · Idle, No response yet, and unavailable work system appear together; easy to confuse connected with data freshness. recommendation: Separate transport status from most recent valid response and keep unknown values explicit.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-95c5241ed3903a3ce81e3b96
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-95c5241ed3903a3ce81e3b96). Historic evidence; reconcile actual current revision before acting.

cnc/connection-review.yaml: shared/machine-v1/connection/review.yaml · synthetic-connected-idle-v1 Observed: Connected · Idle, No response yet, and unavailable work system appear together; easy to confuse connected with data freshness. Recommendation: Separate transport status from most recent valid response and keep unknown values explicit.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../docs/research/screen-reviews/cnc/connection-review.md). Historic evidence; reconcile actual current revision before acting.

# CNC Connection Review Reviewed the default-theme browser start frame at 256×144, 360×360 round and 1280×720 from the synthetic controller fixture. The compact contact sheet scales the 384×216 harness JPEG to target dimensions. Round and landscape were checked in scaled previews. See the [capture matrix](browser-capture-matrix.md) for the scene hash and reproduction. The overflow marker obscures part of the clipped Open relevant controls link. Round truncates the header but repeats it in the body. The review link is legible on round and landscape. Alternate theme, scrolled, focused and native states remain open where applicable. See the [shared cause ledger](../shared-causes.md) for the overflow marker. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Related proposals on resolved shared body: [review.md](../../shared-screens/machine-v1/connection/review.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
