# Job — screen design history

**Source:** [job.yaml](job.yaml) · ID `smoothie-glcd-job` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `00ce611b77c86e5973227021e87183c7a096806467122e19f3870fb16deaec7e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The current job's state and progress with pause, resume and cancel.

- Route alias: `examples/shared-screens/machine-v1/common/job.yaml` · [job.md](../../shared-screens/machine-v1/common/job.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [Choose file] Files > [Current job] Job
- Watch > [Menu] Main menu > [Choose file] Files > [Review] Review job > [Current job] Job
- Watch > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Current job] Job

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

3.49-inch bar, landscape smoothie-glcd/job.yaml 7 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/job.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/job.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/job.yaml 9 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch smoothie-glcd/job.yaml 9 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../docs/research/screen-reviews/smoothie-glcd/job.md). Historic evidence; reconcile actual current revision before acting.

# smoothie-glcd job ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. No selected job, the selection guidance and Choose file are legible. Job state unknown starts at the continuous scroll edge. Its detail continues below the fold. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `4a0fe828b0a53509447c53236aceea4df30152b2c0691187733c3a5945e184d1`. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. No selected job and unknown job state appear as distinct cards. Choose file, Refresh observations and Recovery guidance are visible. No control was activated. JPEG SHA-256 `12f295466c1b8b816e23d6bd222cd3a1ea2224cab2991e8a6c30970c6af993df`. ### Historical Smoothieware GLCD round initial view 360×360 browser viewport. The empty-job guidance and Choose file fit. The unknown-state advisory continues below. Exact JPEG SHA-256 `2a8e8043e6f7f0bd26f688e8ef084db4d3714ec17e563b13115e7252dae16aa8` for smoothie-glcd. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

Related proposals on resolved shared body: [job.md](../../shared-screens/machine-v1/common/job.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
