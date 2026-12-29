# Files — screen design history

**Source:** [jobs.yaml](jobs.yaml) · ID `printer-jobs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7b649a864892d51d750556a3e9c23b427f3ff53df4b78a45bd49ec676c747fa6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Browse job files on the controller SD card (and local programs on a Raspberry Pi) and choose one to review.

- Route alias: `examples/shared-screens/machine-v1/jobs/file-browser.yaml` · [file-browser.md](../../shared-screens/machine-v1/jobs/file-browser.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Files] Files
- Printer dashboard > [Prepare] Print preparation > [Files] Files
- Printer dashboard > [Job] Job > [Choose file] Files

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2461/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+492/−150).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+522/−2128).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+16/−1193).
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


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Round files view shows unavailable command state tiny in huge empty center, muted reload but enabled-looking Sort. recommendation: Explain capability and disable/relabel irrelevant sort if confirmed unusable; move explanation near actions.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s4
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s4). Historic evidence; reconcile actual current revision before acting.

Machine files: The folder matches the file chooser. It separates selection from playback while keeping the selected program above the controls.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-52c2a08ba164025bdcde99d8
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-52c2a08ba164025bdcde99d8). Historic evidence; reconcile actual current revision before acting.

printer/jobs.yaml: shared/machine-v1/jobs/file-browser.yaml · synthetic-connected-idle-v1 Observed: Round files view shows unavailable command state tiny in huge empty center, muted reload but enabled-looking Sort. Recommendation: Explain capability and disable/relabel irrelevant sort if confirmed unusable; move explanation near actions.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../docs/research/screen-reviews/printer/jobs.md). Historic evidence; reconcile actual current revision before acting.

# Jobs Source is `examples/interface-sets/printer/jobs.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6e07a10e7da638c12e7b76be60012fd131bc89be56730d0cf63b59045b75e245`). The explanation distinguishing the machine and panel cards fits. Refresh is disabled and the incomplete-listing message continues below the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `8640bf988df0926d11341d9912e03cfea6a344de762a1278db9ff2e515eea6f6`. The storage advice and missing-list warning fit. The selection action begins at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `d944a0c814285acbbffced829b846e58a2a4a515454d2f162efc9f06aafc7c2b`. The storage warning, listing status, path input and actions fit.

Related proposals on resolved shared body: [file-browser.md](../../shared-screens/machine-v1/jobs/file-browser.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
