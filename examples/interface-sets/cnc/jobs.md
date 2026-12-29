# Files — screen design history

**Source:** [jobs.yaml](jobs.yaml) · ID `cnc-jobs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `422f31dc4041af77507eabf160eb83ed0351fcb648d489b93908d910d6f3b4f2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Browse job files on the controller SD card (and local programs on a Raspberry Pi) and choose one to review.

- Route alias: `examples/shared-screens/machine-v1/jobs/file-browser.yaml` · [file-browser.md](../../shared-screens/machine-v1/jobs/file-browser.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Files] Files
- CNC operating modes > [Setup] Milling preparation > [Files] Files
- CNC operating modes > [Job] Job > [Choose file] Files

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


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-22
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-22). Historic evidence; reconcile actual current revision before acting.

Machine SD: The file browser names the highlighted controller entry and places Review selected job near the selection. Session transcript line 2251. The controller file browser shows which entry is highlighted and puts Review selected job near the reported selection. Before route examples/interface-sets/cnc/jobs.yaml · source SHA-256 72790048d72e545f47df71126e40eefd512872ad2603cf828846b93a2840fb58 After route examples/interface-sets/cnc/jobs.yaml · source SHA-256 e6db42aee7f3acd44649bfa1bd4babbcfe0bbf036cea2395b9a8f878af17c380

### Historical comparison or proposal — research-screen-comparisons.html #comparison-4
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-4). Historic evidence; reconcile actual current revision before acting.

Machine SD: Machine SD brings controller files above more supporting material, includes partial listings, and shows the selected path beside Review. Session transcript line 45254. Machine SD brings controller files into the initial view on constrained round and rectangular screens and keeps the selected path beside Review. Before route examples/interface-sets/cnc/jobs.yaml · source SHA-256 72790048d72e545f47df71126e40eefd512872ad2603cf828846b93a2840fb58 After route examples/interface-sets/cnc/jobs.yaml · source SHA-256 e6db42aee7f3acd44649bfa1bd4babbcfe0bbf036cea2395b9a8f878af17c380

### Historical comparison or proposal — screen-layout-trials.html #trial6
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#trial6). Historic evidence; reconcile actual current revision before acting.

Job browser: My assessment Missed improvement. I agree about keeping filenames left aligned. Dense also does that and reveals the full path field on the shorter screen. Kilo Image 2 centers the Selected machine job label, breaking left alignment with the path input below; image 3 compresses the label-value spacing too tightly; image 4 shows no visible improvement over image 1.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../docs/research/screen-reviews/cnc/jobs.md). Historic evidence; reconcile actual current revision before acting.

# CNC Jobs Reviewed the default-theme initial browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact frames are resized to target dimensions from the harness JPEG. Round and landscape were reviewed in scaled previews. Reproduction and exact scene hashes are in the [browser capture matrix](browser-capture-matrix.md). The empty-list status and disabled Refresh are visible at all sizes. Compact overlaps the Select highlighted file action with the scroll marker. Round truncates Machine SD jobs and clips the lower status. Landscape shows the path and review controls. See [shared findings](../shared-causes.md) for round headings and scroll indicator placement. Alternate themes, focus, scrolled and native states remain open where applicable. The job path placeholder uses the [shared Machine SD path repair](../host/jobs-path-placeholder.md). The [current matching-engine replay](../research-led-pilot.md#job-routes-and-file-collection) records nine current frames and exercised selection, acknowledgement and return across round, compact and short-landscape layouts. The historical findings above describe the earlier source.

Related proposals on resolved shared body: [file-browser.md](../../shared-screens/machine-v1/jobs/file-browser.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
