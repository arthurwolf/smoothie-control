# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `smoothie-glcd-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `72dc788ff114bbeab2c8f5682df828901f1dbd0d4215e42f3b54bfca726bb1ef` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Check the selected file and machine readiness before starting the job.

- Route alias: `examples/shared-screens/machine-v1/common/job-review.yaml` · [job-review.md](../../shared-screens/machine-v1/common/job-review.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [Choose file] Files > [Review] Review job
- Watch > [Menu] Main menu > [Choose file] Files > [Current job] Job > [Review before start] Review job
- Watch > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Review job] Review job

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1161/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+39/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+8/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3232/−446).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3964).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−2).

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

3.49-inch bar, landscape smoothie-glcd/job-review.yaml 5 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/job-review.yaml 7 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/job-review.yaml 7 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/job-review.yaml 4 6.9 x 3.7

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../docs/research/screen-reviews/smoothie-glcd/job-review.md). Historic evidence; reconcile actual current revision before acting.

# Review job Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4bd13a4b77c9a1da2ad41d1e66bf56cf9e8bfa30454beb077c1d8778f59c16d9`). The empty selection and unknown state are readable. The readiness checklist continues below the scroll edge, where the historical marker touches the text. Compare the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. No file selected and the readiness checklist fit. The historical Start selected job control still has an accent fill. See the [shared disabled-control findings](../shared-causes.md). No control was activated. JPEG SHA-256 `22628f4c1c276d36094651dc025762bf2e1f009291dba7e578f943716bb85e37`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `019f93d57316b61742bd7ef744c2b9c3b0e9ba1b4d75041a8ad2f377374f0ab6` for smoothie-glcd. The empty file card fits, but the reported state is rendered as “unknow” in the historical compact frame. The readiness explanation continues below the scroll edge. Back and Stop are visible. No control was activated.

Related proposals on resolved shared body: [job-review.md](../../shared-screens/machine-v1/common/job-review.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
