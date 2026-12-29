# Files — screen design history

**Source:** [jobs.yaml](jobs.yaml) · ID `lathe-jobs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0989b4fc008f262380fcbd31109022a28f1da72c685d5ec9412be83a56bbb897` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the job files on the controller's SD card so you can pick one to review and run.

- Route alias: `examples/shared-screens/machine-v1/jobs/controller-files.yaml` · [controller-files.md](../../shared-screens/machine-v1/jobs/controller-files.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Files] Files
- Lathe operating modes > [Prepare] Turning preparation > [Files] Files
- Lathe operating modes > [Job] Job > [Choose file] Files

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


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: File commands unavailable appears tiny halfway down a tall empty pane, with muted Refresh but enabled-looking Sort. recommendation: Move unavailable context near the action row and explain the command capability condition. Sort behavior still needs interactive verification.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/jobs.yaml 3 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../docs/research/screen-reviews/lathe/jobs.md). Historic evidence; reconcile actual current revision before acting.

# Jobs Source is `examples/interface-sets/lathe/jobs.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `44e4ef0e7ce14771490a384e4b2d7ea75040b01b52a6e27a2ff8ff16873ca569`). The historical title truncates. The two-SD explanation and disabled refresh control fit. The incomplete listing message continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `f8076c7cd5de5351d69ccb77a1001e4cc6ba6c0dfdc26c9ef80e34b7beefee4c`. The storage distinction and missing-list warning fit. Refresh is subdued and the selection action is visible. Historical desktop Lathe browser replay JPEG SHA-256 `27c53b5e5c72d715c84039316aee7395e8a64aa20e1f555ff424dafe0c6414a4`. Storage notice, listing status, path field and both selection choices fit. ## Current compact and round browser capture disposition The retained 256×144 and 360×360 round Chromium images and the authored source match the current connected-idle catalogue. Keep the connected-idle initial view with file commands unavailable. The reason is readable before the disabled refresh and path controls at both sizes. Back and Stop stay visible. The round view leaves path selection below the scroll boundary.

Related proposals on resolved shared body: [controller-files.md](../../shared-screens/machine-v1/jobs/controller-files.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
