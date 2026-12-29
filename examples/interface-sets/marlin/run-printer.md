# Print monitor — screen design history

**Source:** [run-printer.yaml](run-printer.yaml) · ID `marlin-run-printer` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a6a9aeabe396339dcb8077edd8cebce6d72040969c56544fd9713df074cfe6f3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Monitor and control the running or just finished job, with pause, resume, cancel and overrides.

- Route alias: `examples/shared-screens/machine-v1/printing/playback.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Choose file] Files > [Review] Review job > [Print monitor] Print monitor
- Info screen > [Menu] Main > [Choose file] Files > [Current job] Job > [Print monitor] Print monitor

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2463/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+78/−21).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+27/−21).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−2526).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+19/−0).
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

3.49-inch bar, landscape marlin/run-printer.yaml 5 34.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/run-printer.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/run-printer.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/run-printer.yaml 7 10.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch marlin/run-printer.yaml 7 52.9 x 5.4

### Historical comparison or proposal — research-screen-comparisons.html #comparison-39
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-39). Historic evidence; reconcile actual current revision before acting.

Print: The running printer monitor places Pause and Resume delivery alongside reported job status, allowing the operator to distinguish request outcome from job state. Session transcript line 47374. Active Job and process monitors show the delivery result of the latest Pause or Resume request alongside the reported job state. Before route examples/interface-sets/marlin/run-printer.yaml · source SHA-256 5cd9e56211fdcebea0e403297bdbc34dd52f0d727ca7d67841440b9bb5a89bbe After route examples/interface-sets/marlin/run-printer.yaml · source SHA-256 75af6dbd6ff23dd6014db2036c26fa46f45fb6fa04fb6ce048994bd3632ff8da

### Historical comparison or proposal — panel-random-check.html #s10
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s10). Historic evidence; reconcile actual current revision before acting.

Print: Typography · 11,638 pixels changed (5.05%) The title, progress and temperatures are larger. The lower rows move down about two pixels and Cancel remains partly clipped.

### Existing Markdown review (recorded at earlier revision) — run-printer.md
Source: [run-printer.md](../../../docs/research/screen-reviews/marlin/run-printer.md). Historic evidence; reconcile actual current revision before acting.

# Print Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ba8e746285b5cb9358c03d2fcbb5fb0d2a5a879099fe2bfba25e0a658193102c`). No selected job and its Choose file action fit. The distinct Job state unknown card begins before the lower marker, and its follow-up actions need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `6a8d463ff28aed7764929a4e3165ac72d7489fc3156ba3721bd43eba8aa6fe32` for marlin. No selected job, Choose file, unknown job state, Refresh observations and Recovery guidance fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `bc857804971f923118951f7c5c4127513c1635d71902d948868efcca7021e80c` for marlin. Empty job selection and Choose file fit, followed by the unknown job state at the scroll edge. Back and Stop remain visible. No control was activated. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
