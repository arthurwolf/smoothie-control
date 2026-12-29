# Job workflow — screen design history

**Source:** [job-center.yaml](job-center.yaml) · ID `plotter-job-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c4bb04d05f4b9a7e20879981c9e8f92dc530de09bc1a7f9a5ecd306617d9d58c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for the job lifecycle (files, review, running job, cancel, recovery).

- Route alias: `examples/shared-screens/machine-v1/jobs/workflow.yaml` · [workflow.md](../../shared-screens/machine-v1/jobs/workflow.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+726/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−726).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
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

2.41-inch plotter/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-10
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-10). Historic evidence; reconcile actual current revision before acting.

Job workflow: The Job workflow menu labels Pause, Resume and Cancellation as guides. Compact versions prioritize the link to the next task. Session transcript line 46897. Job guidance puts the next screen link first on compact and round displays. The job workflow menu labels Pause, Resume and Cancellation links as guides. Before route examples/interface-sets/plotter/job-center.yaml · source SHA-256 05539569e1ea7a1499d2cd1ffe3a5789878f7347591bfea09d8faa58dfb0af1f After route examples/interface-sets/plotter/job-center.yaml · source SHA-256 d0792343b0752b43be09848300051c0b632eddb06ca524c39bfe85de5f5d2b99

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../docs/research/screen-reviews/plotter/job-center.md). Historic evidence; reconcile actual current revision before acting.

# Job lifecycle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b9f7a7642a530af4c59e51acab34dd12240c985c62d405a4ce62847ba3b2f13b`). The full header and three destinations fit. The next row just enters the scroller at the lower marker. See the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/job-center.md#historical-desktop-job-and-motion-overview). No control was activated. JPEG SHA-256 `59c2b769f2ecb48bd7a102b333c08602408594940b10676b7202b6b1d4cebb86`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `045e19ab00c3d0e5404a68d8534cf127abf0bd865a7e2a7644ef06ef1b765776` for plotter. The first four job links fit. Cancel is clipped at the lower scroll edge above the visible fixed Back and Stop actions. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

Related proposals on resolved shared body: [workflow.md](../../shared-screens/machine-v1/jobs/workflow.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
