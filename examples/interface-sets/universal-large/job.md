# Job — screen design history

**Source:** [job.yaml](job.yaml) · ID `universal-large-job` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d155a9236e8ec1683789414fea69f0eed4241d9b494cef1f492cfb2f608c5a0b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The current job's state and progress with pause, resume and cancel.

- Root kind: `container`.
- Component/node kinds in current source: `container` (50), `text` (44), `button` (40), `navigate` (33), `machine_request` (8), `menu_link` (4), `refresh_status` (4), `progress` (3), `time_remaining` (3), `back` (2), `clock` (2), `divider` (2), `icon` (2), `job_pause` (2), `job_resume` (2), `toolbar` (2).
- Current visible labels from authored roots (sample, not a render): `Job`, `Playback request`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Coordinates`, `Motion`, `Settings`, `Waiting for controller`, `No job running`, `Choose file`, `Job state unknown`, `Job state not reported`, `Refresh`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job
- Universal workspace > [Coordinates] Axis positions > [Job] Job
- Universal workspace > [Motion] Manual movement > [Job] Job

Outgoing authored navigation targets (sample): `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `jobs.yaml`, `job-recovery.yaml`, `job-review.yaml`, `status.yaml`, `tune.yaml`, `cancel-confirm.yaml`, `run-lathe.yaml`, `run-plotter.yaml`, `run-laser.yaml`, `run-cnc.yaml`, `run-printer.yaml`, `live-job-time.yaml`, `stop.yaml`.

Direct incoming source references (84, not a reachability claim): [alarms.md](alarms.md), [axis-info.md](axis-info.md), [babystep.md](babystep.md), [connection-review.md](connection-review.md), [connection.md](connection.md), [console.md](console.md), [coordinate-center.md](coordinate-center.md), [coordinate-g59-1.md](coordinate-g59-1.md), [coordinate-g59-2.md](coordinate-g59-2.md), [coordinate-g59-3.md](coordinate-g59-3.md), [coordinate-system.md](coordinate-system.md), [coordinate-systems.md](coordinate-systems.md), [diagnostics.md](diagnostics.md), [discovery.md](discovery.md), [drawing-preflight.md](drawing-preflight.md), [extensions.md](extensions.md), [fan.md](fan.md), [fans.md](fans.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+3567/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+52/−16).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+60/−20).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+8203/−3550).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+121/−5736).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+155/−75).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+12/−11).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+944/−1109).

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

Catalogue case 317. The simulated 800×480 Job screen is waiting for job status despite the Idle rail. Its Refresh and Job recovery controls form a coherent compact group; the empty pane is not evidence of missing job content. At 360 the same group is readable; at 640×172 Recovery falls below the edge, and 256×144 shows the rail instead. Source distinguishes confirmed idle, selected, running, stale completion and unknown playback. Active controls cannot be assessed visually from these frames. Feed hold is a machine condition, not proof that file playback paused. Proposal 1: clock · accept | n89 / n73 | Keep mode text and label Elapsed. Require known, nonnegative second values; format both roots consistently with zero-padded subordinate fields and a compact representation within the 12-character limit. Show Stale or No reading separately when invalid, never count from panel boot. | Avoids silently advancing playback time during pause or loss of reports. Proposal 2: time_remaining · accept | job_countdown / rail_countdown / n92 | Show one main estimated-time view where valid, retaining the stricter running and dual-seconds checks. Make the alternate Est. left presentation mutually exclusive in the same pane; validate it independently when only remaining time exists. Keep a compact rail countdown only where it serves the shared shell. | Reduces duplication while preserving useful partial data and distinguishing unavailable estimates. Proposal 3: toolbar · accept | n72 | Place the active toolbar immediately beneath status/progress with clear Pause or Resume, Tune and Cancel job… labels. Choose a height that contains actual hits; use horizontal continuous utility overflow only if necessary. Keep original state, capability, path and pending gates. Separate resume denial from pause denial. | Protects the first playback action while retaining navigation versus request distinctions. Proposal 4: alert · revise | playback_request_feedback / n23 / n46 / n65 | Use independent conditional wrapping feedback for machine Hold/file state, pending or accepted-awaiting-observation requests, and nonclosable warnings for not_sent, uncertain or stale completion. Preserve n23 as the fallback for transition states without a local delivery record. Reconcile only against matching current observations and keep refresh outcomes independent. Do not manufacture a retry entitlement from an empty delivery label. | The current feedback expression can produce a literal blank row or suppress a delivery result once playback matches. No request identity, reconciliation token or timeout source is established by the excerpt. Proposal 5: empty_state · accept | n25 / n27 | Only in the confirmed no-job branch use No job running with Choose file action pushing jobs.yaml file_mode=pick. Preserve the separate waiting, unconfirmed completion, selected-file review and recovery branches. | Offers a useful next step without interpreting missing status as idle. Proposal 6: key_value · accept | n85 / n86 / n15 / n16 | Use an inline Progress pair with right-aligned known 0–100 percentage and guarded linear bar. Distinguish stale, invalid and absent data; expose the full program identity via wrapping rather than relying on n69's ellipsis. | Improves scanability without adding another progress visualization. Proposal 7: scroll_area · accept | n78–n94 | Keep secondary monitors, recovery and detailed timing in one continuous viewport. In compact roots place task status and Refresh ahead of workspace facts, preserve external exits and return_to=job. | Makes corrections reachable without sacrificing playback access. Checks/uncertainties: Exercise absent timestamp, Run with unknown file, confirmed idle, selected, starting, running, pause_requested, paused with and without path, resume_requested, suspended, cancelling, failed and fresh/stale complete. | Inspect at most one job_pause or job_resume per eligible activation, retain pending restrictions, capability and host permission. Tune and Cancel job… only push their destinations; Recovery retains return_to=job. | Check valid percent 0–100 including fractional values, stale and invalid reports, independent seconds readings, clock text length and a single main time_remaining. Its default elapsed source can add an extra line even without a binding. | Test touch/wheel and physical traversal to every profile-specific monitor, timing and recovery, including long mono paths, Back, resize and system recovery without replay. Compare persistent rail geometry across eligible workspace roots. | No active-job render, parent branch selector, cancellation confirmation or playback-response correlation is shown. Historical timeline, chart and circular progress alternatives lack demonstrated additional data or benefit over the existing guarded bar.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/job.yaml 13 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/job.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/job.yaml 13 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/job.yaml 17 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/job.yaml 17 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-26
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-26). Historic evidence; reconcile actual current revision before acting.

Job: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Job: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../docs/research/screen-reviews/universal-large/job.md). Historic evidence; reconcile actual current revision before acting.

# universal-large job ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. No selected job, the selection guidance and Choose file are legible. Job state unknown starts at the continuous scroll edge. Its detail continues below the fold. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `3126ea04be08a082d8ee8de688dfe8c02f741d6e5750623fa6d5b171bac1f2cc`. ## Browser initial 1280×720 desktop The desktop sidebar stays visible. The empty selection and unknown job status each give a visible next step, with the fixed Back and Stop footer clear. Interaction was outside this visual pass. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `e30d0dfaf867e3c57d040487fff8de05635b0cc4ea1d3937c8270a81db1f887b`. ### Historical Universal Large round initial viewport Browser replay JPEG SHA-256 `c8dce0f1ff0aa59405a6a0061538e71f1414ec71fd5a10c5dd1e931238d3ca1b` for universal-large. The empty job card and Choose file fit. Job state unknown is visible with its explanatory text continuing below the scroll edge. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S13 actual operator navigation
Read-only synthetic cnc, 720p; staged YAML SHA-256 d155a9236e8ec1683789414fea69f0eed4241d9b494cef1f492cfb2f608c5a0b. R14-S13-F2: Job is highlighted in the sidebar; main area displays No job running and Choose file.; R14-S13-F3: Scroll did not reveal a time action.; R14-S13-F4: Idle Job remains unchanged.; R14-S13-F5: No additional visible action.; R14-S13-F6: Still idle.; R14-S13-F7: No job time control appeared.; R14-S13-F8: Stopped at idle Job.. See docs/research/shift-notes.html#ref-R14-S13, exact trace and actual capture. No production change or physical qualification.
