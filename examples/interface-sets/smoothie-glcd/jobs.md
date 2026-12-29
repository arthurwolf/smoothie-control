# Files — screen design history

**Source:** [jobs.yaml](jobs.yaml) · ID `smoothie-glcd-jobs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5aaa009d9d0509e5e22a25750453b2a26c512d2a0158a93a35ff153ef13b3f34` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the job files on the controller's SD card so you can pick one to review and run.

- Route alias: `examples/shared-screens/machine-v1/jobs/controller-files.yaml` · [controller-files.md](../../shared-screens/machine-v1/jobs/controller-files.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [Choose file] Files
- Watch > [Menu] Main menu > [More controls] More controls > [Files] Files
- Watch > [Settings] Settings and information > [Health] Machine health > [Files] Files

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2461/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+492/−150).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+314/−1983).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+16/−1130).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−4).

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

3.49-inch bar, landscape smoothie-glcd/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/jobs.yaml 3 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../docs/research/screen-reviews/smoothie-glcd/jobs.md). Historic evidence; reconcile actual current revision before acting.

# Machine SD jobs Historical round browser first frame at 360×360 with the synthetic profile (JPEG `2f88bdc08e3a8bf477a95e4cc09d5a980269c8f52fbbc13423315c66b8a7392f`). The header ends at “Machine SD…”. The explanation distinguishes machine storage from panel storage and says selection does not start a job. Refresh is visibly disabled, and the listing status continues below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. The job path placeholder uses the [shared Machine SD path repair](../host/jobs-path-placeholder.md). ## Browser initial 256×144 compact This historical synthetic-fixture capture is byte-identical to the [inspected Universal Large compact frame](../universal-large/jobs.md#browser-initial-256144-compact). No action was invoked. JPEG SHA-256 `f6f2d47cc8a8ac4d7e32e0d4d921e7f3410f230b8672b5366710ef56060800d8`. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. The advisory and path field fit. Both selection buttons stand out despite the empty listing. See the [shared disabled styling comparison](../universal-small/jobs.md#matched-disabled-selection-repair). No control was activated. JPEG SHA-256 `2c6c2aaf6bd1e671479933c0f601788ed8fc570543b10a79a42386d91dc9e525`.

Related proposals on resolved shared body: [controller-files.md](../../shared-screens/machine-v1/jobs/controller-files.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
