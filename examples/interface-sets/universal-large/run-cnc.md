# Machining monitor — screen design history

**Source:** [run-cnc.yaml](run-cnc.yaml) · ID `universal-large-run-cnc` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7b32afbbabac8bae32363e16d38dfb78c1fd50f35c76223c307599c84fd2085f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Running-job screen for machining, with job control and overrides.

- Root kind: `container`.
- Component/node kinds in current source: `text` (82), `container` (70), `button` (30), `navigate` (22), `machine_request` (10), `progress` (5), `job_pause` (4), `menu_link` (4), `refresh_status` (4), `time_remaining` (3), `back` (2), `clock` (2), `divider` (2), `icon` (2), `job_resume` (2), `toolbar` (2).
- Current visible labels from authored roots (sample, not a render): `Machining monitor`, `Playback request`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Waiting for controller`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.state == "paused" ? "Job paused" : "Job running"`, `text(machine.job.path ?? "No selected program")`, `((machine.spindle.speed.value) ?? null) == null ? "No reading" : (concat(text(machine.spindle.speed.value ?? "—"), " rpm"))`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Machining monitor] Machining monitor

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `status.yaml`, `jobs.yaml`, `job-recovery.yaml`, `job-review.yaml`, `override-adjust.yaml`, `cancel-confirm.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+4013/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+72/−20).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−28).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5335/−4061).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1825/−4430).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+344/−68).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+235/−132).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+620/−293).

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

Catalogue case 350. At 800×480 and 360 the simulated Machining monitor is waiting for job status, with Refresh and Job recovery visible. Idle in the rail is not proof of confirmed playback inactivity. At 640×172 the recovery row falls below a fully visible Refresh; at 256×144 the rail replaces the correction. There is no rendered running job, so the availability or geometry of Pause, Resume, feed adjustment and spindle/axis readouts cannot be inferred from the empty pane. Source contains two Pause implementations with different visibility rules. Proposal 1: alert · accept | playback_request_feedback / n36 / n37 / n47 | Use nonclosable small warning/error alerts for uncertain, not-sent and stale completion branches. Preserve a separate wrapping in-flow sending/requested line and explicit Hold plus file state. Remove blank feedback rows. Keep n38 Refresh with its pending guard and unchanged intent; do not treat acknowledgment or 100% as completion. | Prevents clipped or transient uncertainty from being mistaken for successful machining control. Proposal 2: key_value · accept | n84–n103 | Use compact bound pairs with mono values for verified spindle speed and configured XYZ first, then optional ABC. Check spindle validity and actual unit before showing rpm; preserve signed axis values/units, use Stale or No reading locally. Keep Progress with its valid 0–100 percentage on one line and align elapsed/estimate validation with rail_countdown. | Makes differences between zero RPM, missing measurement and absent axis explicit, without asserting a travel range. Proposal 3: toolbar · revise | n70 | Resolve the observed and ordinary playback branches independently. Keep the eligible Pause or Resume as the first complete action, with a measured minimum hit size and toolbar a11y.label. Keep Adjust feed and Cancel… distinct; place them in a separate row when they would obscure the primary control. Preserve job.pause/job.resume, actual playback state, nonempty resume path, pending restrictions and host checks. Remove a duplicate only if both controls really coexist. | toolbar's children group scrolls along its orientation, whereas actions is a nonshrinking trailing group. Putting every option into a crowded strip can hide Pause; the two Pause nodes may belong to mutually exclusive parent branches. Proposal 4: scroll_area · accept | Job recovery | Keep corrective content first in a single labeled viewport, centering the short waiting group only when it fits. On the bar show Recovery beside Refresh where measured. Pin active state and primary control outside scrolling secondary readings where possible. | Makes recovery visible ahead of passive workspace data while retaining full offscreen access. Checks/uncertainties: Use simulated timestamp absent, idle, Run without file confirmation, selected, starting, running, Hold variants, pause_requested, paused, resume_requested, suspended, cancelling, failed and fresh/stale complete branches. | Inspect one job_pause or job_resume per eligible activation, none under denial or pending. Keep n38 refresh_status guarded, Adjust feed→override-adjust.yaml with feed, Cancel→cancel-confirm.yaml and Recovery→job-recovery.yaml without an invented argument. | Check spindle unit and validity, configured XYZ/ABC, full filenames, percent 0–100, independent valid seconds and stale ages. No circular scale or axis travel range should be inferred. | Test physical and touch traversal, offscreen focus and resize, stable Job rail, Back and recovery without replay at the supported large-workspace boundary. | Active control layout, reporting freshness, playback correlation and spindle unit support are unseen. No machining history supports timeline or multi-series charts.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/run-cnc.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/run-cnc.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/run-cnc.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/run-cnc.yaml 11 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/run-cnc.yaml 11 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-44
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-44). Historic evidence; reconcile actual current revision before acting.

Machining monitor: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #run-cnc-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#run-cnc-3-0). Historic evidence; reconcile actual current revision before acting.

Make the paused job readable at a glance: Now fully in view — Settings, Settings, 40 degree · Fixed workspace rail Keep the filename, Pause and Resume, current state and percentage together. Tighten the active job spacing on short displays so Adjust feed clears the footer and more of Cancel is visible. On the round layouts, moderately shorten the three action rows to bring Cancel above the fixed Back and Stop controls. On narrow portrait displays, use the spare vertical space for larger controls and full-width spindle and axis readings, preserving room for signs, decimals and units. On wider displays, let the readings wrap according to available width so the primary axes can share a row instead of occupying successive half-width rows. Universal Large also gains a more compact status sidebar to expose navigation. Its pictured sidebar says Idle while the job says paused, which needs a binding or observation-refresh review. Check companion navigation frames and the requested Universal Large threshold above 800 × 600 against the current 600 × 400 generator minimum. Unpictured sizes, the declared short rectangular variants without presets, longer readings, conditional states and observed-job controls remain visually unverified. The narrow portrait title lacks a symbol, and moving axes ahead of actions requires structural changes outside this patch.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Machining monitor: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — run-cnc.md
Source: [run-cnc.md](../../../docs/research/screen-reviews/universal-large/run-cnc.md). Historic evidence; reconcile actual current revision before acting.

# Run cnc Source is `examples/interface-sets/universal-large/run-cnc.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `9b3e5e32fe79b848e360eb5d2e48b3e0adab4d7578ab55054c512de5c0681cec`). The Machining title and empty-job card fit. The unknown-state explanation continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `adab5739eb22e6d8e1a1e7afe73818cf193965633928f0b1db6c677399df4dbb` for universal-large. The missing selection and unknown job state cards fit with Choose file, Refresh observations and Recovery guidance. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `328178839093f433aa91c2373909e667aba09b09e33f7d70d1fb8e2698b2788b` for universal-large. The empty selection card and Choose file fit. The unknown job state card begins at the lower scroll edge. Back and Stop remain visible. No control was activated. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
