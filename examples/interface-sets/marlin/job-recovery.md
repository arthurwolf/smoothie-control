# Job recovery — screen design history

**Source:** [job-recovery.yaml](job-recovery.yaml) · ID `marlin-job-recovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f7b7c02d6b43303800fda294aa47f042c0437bf2ac0b8f7d8372a1a272da3413` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows what is known about an interrupted or failed job and links to connection, alarms and the active job.

- Route alias: `examples/shared-screens/machine-v1/jobs/recovery.yaml` · [recovery.md](../../shared-screens/machine-v1/jobs/recovery.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Choose file] Files > [Current job] Job > [Job recovery] Job recovery
- Info screen > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Job recovery] Job recovery
- Info screen > [Menu] Main > [Choose file] Files > [Review] Review job > [Print monitor] Print monitor > [Job recovery] Job recovery

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+642/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−648).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+2/−2).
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

3.49-inch bar, landscape marlin/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/job-recovery.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../docs/research/screen-reviews/marlin/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

# marlin job recovery ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning and first inspection instruction fit. The initial down marker indicates additional content. Later cards still require a scroll check. No machine action was exercised. JPEG SHA-256 `d54308631c529f0a3b40b423cc7cbe875453f55ceca4caa238649db123e56b62`. ## Compact browser wheel replay A wheel scroll exposed the full 18 px Open relevant controls button after its initial clip showed 8.48 px. Back and Stop retained their positions. The browser screenshot shows the inspection instructions and final link. PNG SHA-256 `0eca99dea46f8d7fe4c1ab3479bbbe4fc784cbae0080584857296760d3dee7e0`. The headless browser closed when the replay moved on to another family, so this interaction evidence covers Marlin only. ## Round browser consequence copy 360×360 round viewport. The heading is truncated to “After an…”. The complete warning and inspection instructions remain legible. The down marker indicates more content, and a small key hint from the final link is visible before its caption. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `b3a4253f1a1f3692cbc2e09d6c393e506bbb3d2ebd2de0e55d09ee27e31626c4`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning, inspection instruction and Open relevant controls are visible simultaneously. No machine action was exercised. JPEG SHA-256 `a531eb0eb5d88ca76d54f6e9bcb3ba7165076e053d0a13b573a31b0144cdc71f`.

Related proposals on resolved shared body: [recovery.md](../../shared-screens/machine-v1/jobs/recovery.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
