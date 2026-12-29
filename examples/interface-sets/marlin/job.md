# Job — screen design history

**Source:** [job.yaml](job.yaml) · ID `marlin-job` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8f76ebf14964b2b7fa798c421fbb4edbff36ebab81a37e88edf422f90ae2d012` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The current job's state and progress with pause, resume and cancel.

- Route alias: `examples/shared-screens/machine-v1/common/job.yaml` · [job.md](../../shared-screens/machine-v1/common/job.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Choose file] Files > [Current job] Job
- Info screen > [Menu] Main > [Choose file] Files > [Review] Review job > [Current job] Job
- Info screen > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Current job] Job

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2235/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+39/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+45/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4982/−904).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−6357).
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

3.49-inch bar, landscape marlin/job.yaml 7 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/job.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/job.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/job.yaml 9 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch marlin/job.yaml 9 52.9 x 5.4

### Historical comparison or proposal — research-screen-comparisons.html #comparison-6
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-6). Historic evidence; reconcile actual current revision before acting.

Job: Pause and Resume sit side by side so the currently available action appears above the scroll edge. Session transcript line 45980. Active Job places Pause and Resume side by side so the available action fits above the scroll edge on small displays. Before route examples/interface-sets/marlin/job.yaml · source SHA-256 5f7da8e558251718e36ee26cd3f17aec0c314dfe2dd279e9adad334ccd56ed25 After route examples/interface-sets/marlin/job.yaml · source SHA-256 c8317db27139aef533eb32621cff834d8393af0262b151c512077bd1ed832341 Selected rendered-source diff

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../docs/research/screen-reviews/marlin/job.md). Historic evidence; reconcile actual current revision before acting.

# marlin job ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. No selected job, the selection guidance and Choose file are legible. Job state unknown starts at the continuous scroll edge. Its detail continues below the fold. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `e4bc324089066eabc8f5b1d1713242b953aebcfc1aeee0fb68a2b5f890a4560d`. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/job.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `12f295466c1b8b816e23d6bd222cd3a1ea2224cab2991e8a6c30970c6af993df`. ## Historical round fixture overview 360×360 engine viewport, scaled preview, synthetic fixture. No selected job and Choose file are clear. The unknown-state card begins above the lower scroll cue and continues below. No control was activated. JPEG SHA-256 `409899dd3ea5fb858573cd7abe0fd2294e9111ee8a362bd096f3ee9238270831`. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

Related proposals on resolved shared body: [job.md](../../shared-screens/machine-v1/common/job.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
