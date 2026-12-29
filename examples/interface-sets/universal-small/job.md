# Job — screen design history

**Source:** [job.yaml](job.yaml) · ID `universal-small-job` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `afdc7f9e2327a30eadfcbbd014e5c537ce48ef4d1f9e78cd82e811548224de32` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The current job's state and progress with pause, resume and cancel.

- Root kind: `container`.
- Component/node kinds in current source: `container` (138), `button` (120), `text` (119), `navigate` (90), `machine_request` (24), `refresh_status` (12), `back` (6), `icon` (6), `job_pause` (6), `job_resume` (6), `progress` (6), `clock` (1), `toolbar` (1).
- Current visible labels from authored roots (sample, not a render): `Job`, `Playback request`, `Waiting for controller`, `No job running`, `Choose file`, `Job state unknown`, `Job state not reported`, `Refresh`, `Refresh observations`, `Job recovery`, `File selected`, `Review before start`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 5 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 420, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Machine dashboard > [Job] Job
- Machine dashboard > [Files] Files > [Current job] Job
- Machine dashboard > [Files] Files > [Review] Review job > [Current job] Job

Outgoing authored navigation targets (sample): `jobs.yaml`, `job-recovery.yaml`, `job-review.yaml`, `status.yaml`, `tune.yaml`, `cancel-confirm.yaml`, `run-lathe.yaml`, `run-plotter.yaml`, `run-laser.yaml`, `run-cnc.yaml`, `run-printer.yaml`, `live-job-time.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [job-center.md](job-center.md), [job-recovery.md](job-recovery.md), [job-review.md](job-review.md), [jobs.md](jobs.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2490/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+39/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+45/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5279/−943).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+109/−397).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+95/−53).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+67/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4156/−6598).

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

Catalogue case 406. All four renders show Waiting for job status, not confirmed idle. The 800×480 body is almost entirely empty below the shallow Refresh/Job recovery group; the same top-heavy grouping leaves unused center space on 360 and 640×172. The 256×144 actions are particularly shallow. Actual playback, progress and completion branches are unseen. The active source already has a toolbar, linear progress and, in one variant, a text-mode clock. Neither a carousel of job states nor a milestone chart is justified by a single snapshot. Keep direct interruption access distinct from navigation. Proposal 1: stack · accept | n29 / Refresh / Job recovery | Use a centered small-gap waiting group when it fits, with normal foreground status and comparably sized Refresh and Job recovery targets. At 800 use two balanced actions below the status; retain stacked round and micro choices, a short-bar row and fixed exits. In active layouts put Progress and the reported percentage on one aligned row beside the existing linear bar. | Uses empty space purposefully and distinguishes percentage from actual completion without adding another progress widget. Proposal 2: empty_state · accept | No job running / Choose file | Use a centered small empty state only when the controller confirms the idle/no-job branch, with Choose file pushing jobs.yaml and file_mode pick. Keep selected, stale completion and unavailable states separate. | Provides one obvious next action when no job exists without falsely classifying the pictured waiting state as idle. Proposal 3: label · revise | playback_request_feedback / locked-job-pause / n70 | Use wrapping primitive text for combined long delivery facts and a short foreground label only for bounded state. Show Hold independently from file state and pending, not-sent, acknowledged-awaiting-observation or uncertain actions. Hide the empty line by predicate. Derive pause and resume blockers separately, including missing resume path. Validate text and bar with the same known, non-null, percent-unit, 0–100 condition. | label does not expose wrap or max_lines; the existing feedback uses a literal space fallback, and the pause-only lock message cannot explain missing resume permission. Proposal 4: alert · revise | Completion unconfirmed / playback_request_feedback | Use small nonclosable alerts for actual uncertain or failed deliveries and stale completion, scoped to the existing branch and identified request. Keep normal pending/accepted text and existing query/recovery controls. Preserve trust in fresh matching observations, not a locally inferred success. | An alert cannot persist across screen destruction by itself. Pending and accepted requests are not failures; automatic clearing on acknowledgment would be misleading. Proposal 5: time_remaining · revise | Est. left / n76 | Retain independently guarded elapsed and remaining text on compact layouts, using validated second units, nonnegative values and padded durations. Use time_remaining in clock format only as a combined replacement when both observations are valid and the separate elapsed line is removed in that branch. Otherwise retain independent text, including Stale and No reading. | time_remaining automatically reads machine.job.elapsed_s.value even when elapsed is omitted; its words formatter does not zero-pad seconds. This can duplicate or expose stale elapsed data. Proposal 6: scroll_area · accept | Turning monitor / Detailed timing | Use one continuously scrolling secondary-content area for the full readable path and applicable monitor, timing and recovery links. Keep primary playback and Stop reachable without scrolling through those links; retain n56 access via physical focus. | Supports complex hybrid configurations without paging or losing primary commands. Checks/uncertainties: Compare waiting, Run without identified file, confirmed idle, selected, active, paused, requested transitions, failed, suspended and fresh versus stale complete. | Capture refresh_status, job_pause and job_resume separately. Check pending inhibition, resume path and capabilities; no implicit retry, automatic resume or optimistic completion at 100%. | Verify recovery return_to job, Tune, monitor gates, Detailed timing, cancellation review and Stop pushes. Test offscreen physical focus, touch and wheel scrolling, resizing and return. | Parent branch conditions and populated geometry are absent. No request persistence or independent job-freshness signal can be inferred from the renders.

### Historical comparison or proposal — component-adoption-gallery.html #compact-playback
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#compact-playback). Historic evidence; reconcile actual current revision before acting.

Reach Tune beside Pause on a compact panel: Earlier version. The screen source has changed since this capture. Both controls grow from 28 to 48 pixels high. Keeping the shorter time row leaves Turning monitor visible and keeps Cancel on its own row. Playback test 222 checks simulated Pause and Resume requests. Timing test 244 checks disabled Pause, separate Cancel, target height and the response to missing, stale and paused observations.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/job.yaml 11 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/job.yaml 13 23.3 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/job.yaml 13 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/job.yaml 13 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/job.yaml 13 52.5 x 3.8

### Historical comparison or proposal — panel-changes.html #ranked-27
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-27). Historic evidence; reconcile actual current revision before acting.

Job: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-d223f83fa06699955ee1da1e
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r6-screen-d223f83fa06699955ee1da1e). Historic evidence; reconcile actual current revision before acting.

Long-bar job layout keeps status distinct from controls: job.yaml → job.yaml · synthetic-connected-idle-v1 Observed: Waiting for job status, Refresh and Job recovery are readable in the horizontal region; compact footer moved to a vertical rail. Much blank space remains. No progress or active filename reported. Recommendation: Keep responsive rail; consider inline explanation for unavailable job status and reveal filename/progress only once actual readings exist. Component candidate: None. Proposal, not validated.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal small · Job: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../docs/research/screen-reviews/universal-small/job.md). Historic evidence; reconcile actual current revision before acting.

# universal-small job ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. No selected job, the selection guidance and Choose file are legible. Job state unknown starts at the continuous scroll edge. Its detail continues below the fold. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `486c5c354895071618b76ae346e68db8cd344d9b10ac40592039bb3e7b0557f3`. ## Browser initial 1280×720 desktop The empty job and unknown status appear as two distinct cards. Their next steps and both footer controls fit. The historical compact typography remains visible at desktop size. Interaction was outside this visual pass. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `5edb35a7aebf910b142e152116fd8a88ff4c702b020279b6dd9f455a24e9d6ac`. ### Historical Universal Small round initial viewport Browser replay JPEG SHA-256 `fdda1d9e5404af438f4dc55b92af1c378de310cf1853674f4a2a45a7b2cb5d05` for universal-small. The empty guidance, Choose file, unknown-state advisory, Refresh observations and Recovery guidance fit. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
