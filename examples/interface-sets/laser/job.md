# Job — screen design history

**Source:** [job.yaml](job.yaml) · ID `laser-job` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d21a575f82d8ae11c4a15bd18514b1754e595885d3fbf0b092a949844707d905` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The current job's state and progress with pause, resume and cancel.

- Root kind: `container`.
- Component/node kinds in current source: `container` (160), `text` (138), `button` (112), `navigate` (77), `machine_request` (28), `refresh_status` (14), `back` (7), `icon` (7), `job_pause` (7), `job_resume` (7), `progress` (7), `clock` (2), `toolbar` (2), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Job`, `Playback request`, `Waiting for controller`, `No job running`, `Choose file`, `Job state unknown`, `Job state not reported`, `Refresh`, `Refresh observations`, `Job recovery`, `File selected`, `Review before start`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 420, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`; `{"shape": "rect", "min_width": 320, "min_height": 241, "max_height": 399, "priority": 1}`.

Authored navigation examples:
- Laser workflow > [Job] Job
- Laser workflow > [Files] Files > [Current job] Job
- Laser workflow > [Files] Files > [Review] Review job > [Current job] Job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/file-browser.yaml`, `shared/machine-v1/jobs/recovery.yaml`, `job-review.yaml`, `shared/machine-v1/common/status.yaml`, `tune.yaml`, `shared/machine-v1/common/cancel-confirm.yaml`, `run-laser.yaml`, `shared/machine-v1/information/live-job-time.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [home.md](home.md), [job-review.md](job-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2235/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+39/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+45/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5097/−878).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+108/−361).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+100/−58).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+50/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3851/−6238).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 124. The four captures show Waiting for job status, not the idle branch. On 800×480 the small upper block leaves abundant space; 360 round and 256×144 stack narrow Refresh and Job recovery rows. The 640×172 layout correctly keeps Refresh beside the report and navigation on the right. The actual job task has several distinct branches and request outcomes. File identity, machine Feed hold, file playback state and requested action must not collapse into one label. The guarded recovery pushes specifically carry return_to=job. Proposal 1: stack · accept | n29–n32 | Center the bounded waiting group in remaining space when it fits, retaining status beside Refresh on wide/bar and a column on round/micro. Increase the short control heights using available space; keep Job recovery separately navigational and overflow anchored at the top. | Improves the actual waiting view without turning it into a fictitious idle screen. Proposal 2: empty_state · accept | n9 / n11 | Only in the confirmed idle no-job branch, center No job running with Choose file action preserving file_mode=pick. Keep unknown, failed, selected, recovered and stale-completion branches separate. | Gives idle operators one clear next action without losing recovery context. Proposal 3: alert · accept | playback_request_feedback / n7 / n48–n49 | Provide a nonclosable compact warning for not sent, unconfirmed, stale completion or machine-running/file-unconfirmed. Keep pending and acknowledged-awaiting-confirmation as separate readable text, with action name. Do not use an ellipsized single line for the only reason. Correct capability-specific Pause and Resume explanations. | Prevents mistaking receipt, feed hold or stale completion for confirmed playback state. Proposal 4: status_bar · revise | n4 / n53 / n54 | Use a compact labeled state strip only for short file state and Hold context on fitting rectangular roots. Preserve the existing dynamic heading on narrow roots. Keep the exact mono character-wrapped path in the detail viewport, explicitly distinguishing a reported or last-reported name from a resumable path. | status_bar allows only 60 characters for its text, uses small type and does not make the full identity readable. The current n53 two-line ellipsis can conceal the distinguishing path suffix. Proposal 5: key_value · revise | n65 / n66 / n66-progress | Use inline Progress and exact trailing percentage with the bar directly below only when validity is known, value non-null, unit percent and value in 0–100. Otherwise hide the bar and show Stale or No reading. Retain fractional precision and do not infer completion from 100%. | The proposed percentage guard omits the percent-unit check required to avoid displaying an unrelated quantity as progress. Proposal 6: time_remaining · accept | job_countdown / n69 / n72 | Use one Estimated time left view in the running branch when the existing second-based validity checks pass. Bind remaining and elapsed to their validated numeric values; suppress duplicated fallback rows there. Otherwise keep independently validated textual elapsed/estimated fields, using text-mode clock or human-readable zero-padded durations. | Makes timing comprehensible without inventing an estimate or counting locally. Proposal 7: toolbar · revise | n56 | Give n56 an accessible Playback label, no unnecessary visible title, and keep the applicable intervention in a fixed region. Use the scrolling tools slot only for secondary tools if needed, with separate Cancel job… confirmation navigation. Preserve the exact Pause/Resume visibility and enabled conditions. | toolbar's children share one horizontal scroller, so placing all controls there can scroll Pause or Resume away. The visible title also consumes width. Proposal 8: menu_link · revise | n62 / n73 / n74 | Use normal menu_link on roomy roots only where full labels fit. Preserve ordinary compact buttons elsewhere. Keep Laser monitor→run-laser.yaml, recovery return_to=job, detailed timing and the selected-file review push unchanged. | menu_link is a fixed 48px one-line navigation row with a marker and ellipsis, unsuitable as a blanket replacement on 144p or narrow chords. Proposal 9: scroll_area · accept | n53–n74 | Use one bounded continuous detail viewport with visible overflow affordance and fixed urgent status and exits; do not nest another vertical list. | Keeps long file information and secondary routes accessible without shrinking primary controls. Checks/uncertainties: Exercise no timestamp, Run with unknown file, idle, selected, starting, running, Hold, paused without path, requested, suspended, cancelling, failed and stale/fresh complete. | Check correct capability-specific explanation, pending duplication, denial, acknowledgment without observation and recovery without replay. Only enabled Pause/Resume sends its typed intent. | Check timing boundaries, partial second-unit readings, all four sizes, touch and physical focus through Detailed timing, return and resize. | Active geometry and exact host delivery semantics are unshown. No timestamped phase history supports a timeline or chart; tabs must not hide playback intervention.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/job.yaml 7 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/job.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/job.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/job.yaml 9 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/job.yaml 9 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-22
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-22). Historic evidence; reconcile actual current revision before acting.

Job: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Laser · Job: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../docs/research/screen-reviews/laser/job.md). Historic evidence; reconcile actual current revision before acting.

# Job Source is `examples/interface-sets/laser/job.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `0a649cca2bccca8876ad986dfdabc09d995bd04070c39d58d8718269565a909b`). The empty-job card and Choose file fit. The unknown-job explanation continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `12f295466c1b8b816e23d6bd222cd3a1ea2224cab2991e8a6c30970c6af993df` for laser. The initial viewport is byte-identical to the frame documented in the [marlin job review](../marlin/job.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `520ba823b4e7b56ace6d7c8cb43270e10d6b31cc00af7387e7f73b4f3ed6e753`. The missing-selection message and Choose file fit. The unknown job state begins at the scroll edge. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S8 actual operator navigation
Read-only synthetic laser, wide; staged YAML SHA-256 d21a575f82d8ae11c4a15bd18514b1754e595885d3fbf0b092a949844707d905. R14-S8-F2: Job is explicitly idle and Choose file is the only content action.; R14-S8-F3: Wheel did not expose a job-time action.; R14-S8-F4: No visible change.; R14-S8-F5: Idle state unchanged.; R14-S8-F6: No additional action.; R14-S8-F7: Still no job-time entry.; R14-S8-F8: Blocked at idle Job screen.. See docs/research/shift-notes.html#ref-R14-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S7 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 d21a575f82d8ae11c4a15bd18514b1754e595885d3fbf0b092a949844707d905. R20-S7-F2: Job name and progress reported.; R20-S7-F5: Back to running job.. See docs/research/shift-notes.html#ref-R20-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S12 actual operator navigation
Synthetic read-only browser preview laser, esp-square; staged YAML SHA-256 d21a575f82d8ae11c4a15bd18514b1754e595885d3fbf0b092a949844707d905. R20-S12-F2: Machine running, file not confirmed.; R20-S12-F3: Unknown file state verified.; R20-S12-F6: Back to job.. See docs/research/shift-notes.html#ref-R20-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S15 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 d21a575f82d8ae11c4a15bd18514b1754e595885d3fbf0b092a949844707d905. R20-S15-F2: Feed hold, Resume unavailable.; R20-S15-F5: Back to feed hold.. See docs/research/shift-notes.html#ref-R20-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S9 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 d21a575f82d8ae11c4a15bd18514b1754e595885d3fbf0b092a949844707d905. R24-S9-F2: Job progress 25%; job control unavailable.; R24-S9-F5: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S9, exact trace and actual capture. No production change or physical qualification.
