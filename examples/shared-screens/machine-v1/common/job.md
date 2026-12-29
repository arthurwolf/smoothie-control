# Job — screen design history

**Source:** [job.yaml](job.yaml) · ID `machine-v1-common-job` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `23800ad4029c624f336bd886c2f2a821133c766ae8d04023622f665cb45cc682` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The current job's state and progress with pause, resume and cancel.

- Root kind: `container`.
- Component/node kinds in current source: `container` (160), `text` (138), `button` (112), `navigate` (77), `machine_request` (28), `refresh_status` (14), `back` (7), `icon` (7), `job_pause` (7), `job_resume` (7), `progress` (7), `clock` (2), `toolbar` (2), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Job`, `Playback request`, `Waiting for controller`, `No job running`, `Choose file`, `Job state unknown`, `Job state not reported`, `Refresh`, `Refresh observations`, `Job recovery`, `File selected`, `Review before start`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 420, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`; `{"shape": "rect", "min_width": 320, "min_height": 241, "max_height": 399, "priority": 1}`.

Authored navigation examples:
- Prusa: Home > [Job] Job
- Prusa: Home > [Choose file] Files > [Current job] Job
- Prusa: Home > [Choose file] Files > [Review] Review job > [Current job] Job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/jobs/recovery.yaml`, `shared/machine-v1/common/job-review.yaml`, `shared/machine-v1/common/status.yaml`, `shared/machine-v1/common/tune-alt.yaml`, `shared/machine-v1/common/cancel-confirm.yaml`, `shared/machine-v1/printing/playback.yaml`, `shared/machine-v1/information/live-job-time.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job-review.md](job-review.md).

Shared body for 3 explicit aliases: [marlin/job.yaml](../../../interface-sets/marlin/job.md), [prusa/job.yaml](../../../interface-sets/prusa/job.md), [smoothie-glcd/job.yaml](../../../interface-sets/smoothie-glcd/job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+6122/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+100/−58).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+50/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3852/−6103).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/job.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 192. Only the waiting branch is shown. At 800×480 Refresh shares a row with Waiting for job status while Job recovery occupies a full strip; both sit high above unused space. At 360 and 256×144 the controls are stacked and shallow. The 640×172 rail is clear but the waiting block occupies only the upper portion. Running, paused, selected and completed branches need separate assessment; the idle screenshot cannot establish their fit. Proposal 1: panel · revise | n29 / n30 / n31 / n32 | Use one centered, measured waiting stack in a filling body on fitting roots, with nonshrinking status and evenly sized action targets. Use a top-aligned continuous viewport for long status variants. Preserve n31's pending lock, n32's return_to:job and fixed exits. | panel cannot automatically switch between centered fitting content and top-aligned overflow; its default is clip. Proposal 2: empty_state · accept | n9 / n11 | Center No job running and a Choose file action only for confirmed idle, using the existing file_mode:pick push. Do not substitute it for waiting, stale completion, selected or suspended jobs. | Provides a clear first action without conflating unknown playback and idle. Proposal 3: key_value · accept | n65 / n66 | Use an inline Progress pair above the existing linear bar. Show percent only for known non-null 0–100 observations; show Stale, No reading or invalid status explicitly. Do not infer file completion from 100%. | Avoids the ambiguous Complete label while aligning percentage with the visual bar. Proposal 4: time_remaining · revise | job_countdown / n72 | Use one clock-format countdown only when both observations pass known, non-null, nonnegative second checks in the running branch. For partial or paused data use separate validated text pairs, retaining a valid remaining-only estimate. Keep clock mode:text only within its 12-character limit; do not run an elapsed ticker. | time_remaining falls back to machine.job.elapsed_s.value and remaining_s.value on null bindings, so omitting invalid elapsed does not suppress its line. Words format also lacks zero-padded subordinate units. Proposal 5: label · revise | playback_request_feedback / n7 | Use existing wrapping text for the named request outcome and separately visible Hold/file-state wording. Eliminate the single-space placeholder. Retain telemetry-only n7 when local delivery is absent, and clear feedback only on matching observed resolution or a verified job-context reset. | label offers no wrapping control and the current delivery expression suppresses Hold detail while a request is outstanding. Proposal 6: alert · accept | n48 / n49 / playback_request_feedback | Use short nonclosable warnings for unconfirmed completion or failed/uncertain requests. Keep manual Refresh and Job recovery available without treating a stale report as success. | Reduces blind retries and prevents apparent completion from suppressing recovery. Proposal 7: scroll_area · accept | n53 / n62 / n73 / n74 | Use one continuous vertical body for full file details and secondary routes on constrained roots. Keep the primary playback toolbar and shell accessible. Do not remove current capability, file-path or pending guards. | Supports reading long names and reaching timing without paging. Proposal 8: toolbar · additional | n56 / operator_pause / n58 / n60 / n59 | Retain the conditional playback buttons with their exact guards. Keep Pause/Resume outside the toolbar's scrolling children on narrow roots; put Tune and the distinct Cancel job… navigation in the secondary strip with a region label. | Prevents scrolling or long captions from hiding the intervention control. Checks/uncertainties: Simulate unknown+Run, idle, selected, transitions, Hold, pause, resume, failed, stale and confirmed completion. | Verify path-required Resume, independent pause/resume permissions, one typed request per eligible activation and Cancel confirmation navigation only. | Check 308 seconds, hour boundaries, invalid progress, long names and focus restoration across all three hosts and four sizes. | Parent branch predicates, target-specific delivery reconciliation and active-layout bounds are incomplete.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job.yaml: 3.49-inch bar, landscape marlin/job.yaml 7 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job.yaml: 3.49-inch bar, landscape prusa/job.yaml 7 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job.yaml: 3.49-inch bar, landscape smoothie-glcd/job.yaml 7 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job.yaml: 2.41-inch marlin/job.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job.yaml: 2.41-inch prusa/job.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job.yaml: 2.41-inch smoothie-glcd/job.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job.yaml: 1.85-inch round marlin/job.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job.yaml: 1.85-inch round prusa/job.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job.yaml: 1.85-inch round smoothie-glcd/job.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job.yaml: 3.49-inch bar, portrait marlin/job.yaml 9 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job.yaml: 3.49-inch bar, portrait prusa/job.yaml 9 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job.yaml: 3.49-inch bar, portrait smoothie-glcd/job.yaml 9 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job.yaml: 5-inch marlin/job.yaml 9 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job.yaml: 5-inch prusa/job.yaml 9 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job.yaml: 5-inch smoothie-glcd/job.yaml 9 52.9 x 5.4

### Historical comparison or proposal — research-screen-comparisons.html #comparison-6
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-6). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job.yaml: Job: Pause and Resume sit side by side so the currently available action appears above the scroll edge. Session transcript line 45980. Active Job places Pause and Resume side by side so the available action fits above the scroll edge on small displays. Before route examples/interface-sets/marlin/job.yaml · source SHA-256 5f7da8e558251718e36ee26cd3f17aec0c314dfe2dd279e9adad334ccd56ed25 After route examples/interface-sets/marlin/job.yaml · source SHA-256 c8317db27139aef533eb32621cff834d8393af0262b151c512077bd1ed832341 Selected rendered-source diff

### Historical comparison or proposal — panel-changes.html #ranked-29
Source: [panel-changes.html](../../../../docs/panel-changes.html#ranked-29). Historic evidence; reconcile actual current revision before acting.

Job: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Shared · common · Job: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../../docs/research/screen-reviews/marlin/job.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job.yaml: # marlin job ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. No selected job, the selection guidance and Choose file are legible. Job state unknown starts at the continuous scroll edge. Its detail continues below the fold. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `e4bc324089066eabc8f5b1d1713242b953aebcfc1aeee0fb68a2b5f890a4560d`. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/job.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `12f295466c1b8b816e23d6bd222cd3a1ea2224cab2991e8a6c30970c6af993df`. ## Historical round fixture overview 360×360 engine viewport, scaled preview, synthetic fixture. No selected job and Choose file are clear. The unknown-state card begins above the lower scroll cue and continues below. No control was activated. JPEG SHA-256 `409899dd3ea5fb858573cd7abe0fd2294e9111ee8a362bd096f3ee9238270831`. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../../docs/research/screen-reviews/prusa/job.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job.yaml: # prusa job ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. No selected job, the selection guidance and Choose file are legible. Job state unknown starts at the continuous scroll edge. Its detail continues below the fold. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `2b92c0d442d4e13d80f527bd61a663e81f2ef2343f923ddc5029a135cd6184dd`. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/job.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `12f295466c1b8b816e23d6bd222cd3a1ea2224cab2991e8a6c30970c6af993df`. ### Historical Prusa round initial view 360×360 browser viewport. Empty job guidance and Choose file fit. The unknown-state advisory continues below the scroll boundary. Exact JPEG SHA-256 `af07d487618d5963f906c6fac735e77a8654f702e8ee533cfd6c877ffc03a623` for prusa. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../../docs/research/screen-reviews/smoothie-glcd/job.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job.yaml: # smoothie-glcd job ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. No selected job, the selection guidance and Choose file are legible. Job state unknown starts at the continuous scroll edge. Its detail continues below the fold. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `4a0fe828b0a53509447c53236aceea4df30152b2c0691187733c3a5945e184d1`. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. No selected job and unknown job state appear as distinct cards. Choose file, Refresh observations and Recovery guidance are visible. No control was activated. JPEG SHA-256 `12f295466c1b8b816e23d6bd222cd3a1ea2224cab2991e8a6c30970c6af993df`. ### Historical Smoothieware GLCD round initial view 360×360 browser viewport. The empty-job guidance and Choose file fit. The unknown-state advisory continues below. Exact JPEG SHA-256 `2a8e8043e6f7f0bd26f688e8ef084db4d3714ec17e563b13115e7252dae16aa8` for smoothie-glcd. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · A03/A04 passive job report and Pause gate
11/11 native family Job screens show progress 37%, elapsed 12:34, estimate 21:15, and missing filename separately; Pause fully visible on focus and disabled when capability removed, never activated. All return Home retains progress, eight actual Current job routes and three direct legacy Job fixtures. [Evidence](../../../../docs/research/shift-notes-iris-20261224/A03-A04-JOB-PLAYBACK-PASSIVE-20261229.json). Real refresh, controller delivery and compositor pixels pending.
