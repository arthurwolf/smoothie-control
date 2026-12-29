# Job — screen design history

**Source:** [job.yaml](job.yaml) · ID `lathe-job` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `10ae7f14ea96b24da3f73d234b89a631b1fbf941f81ac991d44d9101caa9e918` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The current job's state and progress with pause, resume and cancel.

- Root kind: `container`.
- Component/node kinds in current source: `container` (160), `text` (138), `button` (112), `navigate` (77), `machine_request` (28), `refresh_status` (14), `back` (7), `icon` (7), `job_pause` (7), `job_resume` (7), `progress` (7), `clock` (2), `toolbar` (2), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Job`, `Playback request`, `Waiting for controller`, `No job running`, `Choose file`, `Job state unknown`, `Job state not reported`, `Refresh`, `Refresh observations`, `Job recovery`, `File selected`, `Review before start`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 420, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`; `{"shape": "rect", "min_width": 320, "min_height": 241, "max_height": 399, "priority": 1}`.

Authored navigation examples:
- Lathe operating modes > [Job] Job
- Lathe operating modes > [Files] Files > [Current job] Job
- Lathe operating modes > [Files] Files > [Review] Review job > [Current job] Job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/jobs/recovery.yaml`, `job-review.yaml`, `status.yaml`, `shared/machine-v1/common/tune.yaml`, `shared/machine-v1/common/cancel-confirm.yaml`, `run-lathe.yaml`, `shared/machine-v1/information/live-job-time.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [home.md](home.md), [job-review.md](job-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2235/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+39/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+45/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4980/−902).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+104/−352).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+100/−58).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+50/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3851/−6102).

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

Catalogue case 157. All four views show Waiting for job status rather than a confirmed idle job. At 800×480 the compact card is stranded at the top with an oversized lower blank region. At 360 and 256×144 Refresh and Job recovery are small stacked controls, and the bar has room for a better balanced pair. The active monitor is unseen. Its text percentage has weaker validation than the bar, the playback feedback can render a blank space, and elapsed/remaining rows can duplicate job_countdown. Historical job charts and timelines lack real sample histories or phase spans; tabs would hide urgent controls. Proposal 1: stack · accept | n29–n32 | Center the measured waiting-status group within remaining body height when it fits. On 800×480 use the state above two equally growing labeled actions; on round and micro enlarge existing stacked hit boxes within the safe area. Preserve return_to job and the pending Refresh guard; switch to top alignment on overflow. | Improves discoverability without turning a temporary unknown state into an empty job or hiding recovery. Proposal 2: alert · accept | playback_request_feedback / n7 / locked-job-pause | Use concise nonclosable alert text for feed hold and failed/uncertain requests, keeping machine Hold distinct from file paused. Provide separate pending/accepted-awaiting-confirmation text and operation-specific capability reasons for Pause versus Resume. Remove space occupied by a blank feedback string. | Avoids an obscured failure or false implication that the file paused when feed hold occurred. Proposal 3: key_value · revise | n65 / n66 / n66-progress | Use a foreground inline Progress pair with the exact reported percentage beside the existing bar. Require known, nonnull percent-unit data within 0–100 for both; otherwise hide the bar and show Stale, No reading or unit mismatch. Do not infer completion from 100%. | The proposed common percentage predicate omits the reported unit, so a known but differently scaled quantity could still look like a percent. Proposal 4: time_remaining · revise | job_countdown / n69 / n72 | Use a single clock-format time_remaining only where both elapsed and remaining independently pass known, nonnegative, second-unit checks, hiding duplicate rows. For one-sided validity use separately bound text or the text-mode elapsed clock with explicit missing/stale status and zero-padded human formatting. Do not use elapsed mode or generate a local countdown. | time_remaining falls back to machine.job.elapsed_s.value when elapsed is absent or null. Multiple instances cannot suppress an invalid nonnull elapsed reading. Its words formatter also fails to zero-pad subordinate fields. Proposal 5: scroll_area · accept | n53–n74 active body | Use one continuously scrolling active-detail area for the full file identity and supplemental links, outside the fixed navigation and immediately accessible playback controls where feasible. Allow full path reading instead of relying only on a two-line ellipsis. | Keeps detailed information reachable without compromising rapid playback access. Checks/uncertainties: Differentiate no timestamp, Run with unknown file, idle, selected, active, paused, suspended, cancelling, failed, complete and stale completion. Retain recovery return_to=job and pick-mode file navigation. | Test Hold:substate with active and paused files, Pause/Resume requested, pending, accepted with delayed telemetry, uncertainty and refusal. Resume requires a path and its own capability; Cancel and Stop only push their existing destinations. | Check 0/100/fractional/invalid progress, partial times, 59/60/308/3599/3600 seconds and long paths. Verify touch and physical traversal to timing, recovery and monitor links and restoration on return. | Only the waiting branch is shown. Parent conditions, playback reconciliation, unit reporting and actual scroll ownership in active layouts are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/job.yaml 7 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/job.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/job.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/job.yaml 9 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/job.yaml 9 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-23
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-23). Historic evidence; reconcile actual current revision before acting.

Job: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Lathe · Job: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../docs/research/screen-reviews/lathe/job.md). Historic evidence; reconcile actual current revision before acting.

# Job Source is `examples/interface-sets/lathe/job.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `c8dce0f1ff0aa59405a6a0061538e71f1414ec71fd5a10c5dd1e931238d3ca1b`). The empty-job card and Choose file fit. The unknown-job explanation continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `61bcd38fc35843627fc7aeeef0a062555c69aab381b759b89644d70d1551a166`. The no-job state and Choose file fit. The unknown job state begins at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `7557ee8681dd52d5fb7fc1736ca123357b9701102c000424d8af6d6165a847f5`. The empty selection and unknown-state guidance fit with both navigation links and refresh. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S5 actual operator navigation
Read-only synthetic lathe, 1080p; staged YAML SHA-256 10ae7f14ea96b24da3f73d234b89a631b1fbf941f81ac991d44d9101caa9e918. R14-S5-F2: Job shows No job running and Choose file.; R14-S5-F3: Wheel did not expose Recovery.; R14-S5-F4: No visual state changed.; R14-S5-F5: The same idle state remains.; R14-S5-F6: Recovery remains absent.; R14-S5-F7: No hidden control was clicked.; R14-S5-F8: Blocked at idle Job screen.. See docs/research/shift-notes.html#ref-R14-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S6 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 10ae7f14ea96b24da3f73d234b89a631b1fbf941f81ac991d44d9101caa9e918. R20-S6-F2: Feed hold, resume unavailable.; R20-S6-F5: Back to Feed hold.. See docs/research/shift-notes.html#ref-R20-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S10 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 10ae7f14ea96b24da3f73d234b89a631b1fbf941f81ac991d44d9101caa9e918. R20-S10-F2: Running job page.; R20-S10-F5: Back to job.. See docs/research/shift-notes.html#ref-R20-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S14 actual operator navigation
Synthetic read-only browser preview lathe, esp-square; staged YAML SHA-256 10ae7f14ea96b24da3f73d234b89a631b1fbf941f81ac991d44d9101caa9e918. R20-S14-F2: Job state and time.; R20-S14-F3: Scrolled first section.; R20-S14-F4: Scrolled until timing link visible.; R20-S14-F7: Back to job.. See docs/research/shift-notes.html#ref-R20-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 10ae7f14ea96b24da3f73d234b89a631b1fbf941f81ac991d44d9101caa9e918. R23-S2-F2: Job shows reported path and progress, with job control not permitted and disabled-looking Pause.; R23-S2-F8: Job shows reported path and progress, with job control not permitted and disabled-looking Pause. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 10ae7f14ea96b24da3f73d234b89a631b1fbf941f81ac991d44d9101caa9e918. R24-S2-F2: Job reports its observed status, with controls unavailable. Missing file name and unavailable resume.; R24-S2-F5: Job reports its observed status, with controls unavailable. Focus restored.. See docs/research/shift-notes.html#ref-R24-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · M186–M188 passive job report and timing
Current native Job at nine sizes for each family distinguishes reported revisions and stale/confirmed-path fixtures, formats times and marks estimates. Both tiny 256 × 144 panels clip values. Isolated proposal hides only redundant Running body label when header already reads Job running, revealing percent/time/missing/stale values while preserving control gates and Stop geometry; paused/pausing/Hold and 16 non-tiny records unchanged. No action executed. [Evidence and exact proposal](../../../docs/research/shift-notes-iris-20261224/M186-M188-JOB-REPORT-TIMING-20261229.json). Pixel/owner acceptance, report age, countdown missing-state visibility and unified time format open.
