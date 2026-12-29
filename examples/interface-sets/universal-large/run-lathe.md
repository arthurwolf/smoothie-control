# Turning monitor — screen design history

**Source:** [run-lathe.yaml](run-lathe.yaml) · ID `universal-large-run-lathe` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `081c713f0f85a347acfd5a9d5ab0fe1d7bae75aea3959c0d6cada021aca7cde6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Running-job screen for turning, with job control and overrides.

- Root kind: `container`.
- Component/node kinds in current source: `text` (82), `container` (70), `button` (30), `navigate` (22), `machine_request` (10), `progress` (5), `job_pause` (4), `menu_link` (4), `refresh_status` (4), `time_remaining` (3), `back` (2), `clock` (2), `divider` (2), `icon` (2), `job_resume` (2), `toolbar` (2).
- Current visible labels from authored roots (sample, not a render): `Turning monitor`, `Playback request`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Waiting for controller`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.state == "paused" ? "Job paused" : "Job running"`, `text(machine.job.path ?? "No selected program")`, `((machine.spindle.speed.value) ?? null) == null ? "No reading" : (concat(text(machine.spindle.speed.value ?? "—"), " rpm"))`, `concat(text(machine.tool.value ?? "—"), "")`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Turning monitor] Turning monitor

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `status.yaml`, `jobs.yaml`, `job-recovery.yaml`, `job-review.yaml`, `override-adjust.yaml`, `cancel-confirm.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+4013/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+72/−20).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−28).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+9430/−3957).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+900/−7740).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+334/−48).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+241/−128).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+628/−297).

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

Catalogue case 352. The Turning monitor views show only the simulated waiting branch. At 800×480 the compact status/Refresh row and Job recovery route leave a mostly empty task pane; at 360 both actions remain readable. At 640×172 Recovery is below the fold, and at 256×144 the workspace status replaces the monitor. Active turning needs X and Z together with independently credible spindle and tool reports, not a generic XYZ dashboard. Source currently adds rpm whenever speed.value is nonnull and renders a dash for a missing tool without checking its reported validity. Proposal 1: key_value · accept | n84–n103 | Bind Spindle and Tool as distinct read-only pairs. Require verified speed validity/unit and tool freshness where available; show No reading or Stale, preserving tool zero. Use mono signed X/Z and configured rotary values with their own units. Do not infer radius/diameter or coordinate frame from the axis letter. | Separates unknown tool identity from a real zero and prevents unsupported RPM labeling. Proposal 2: stack · accept | X / Z / Spindle / Tool | Use small-gap equal-width X and Z pairs on the first observation row; place spindle and tool on the next row or alongside on wide roots. Keep Progress paired with its percentage, with a single elapsed/estimate summary and optional rotary axes below. | Lets the operator compare the two turning axes and tool context without a multi-column table. Proposal 3: alert · accept | playback_request_feedback / n36 / n37 | Render failed/uncertain requests and stale completion as nonclosable local alerts. Preserve separate wrapping requested text and Hold plus file state, including n23 when no delivery record exists. Keep Refresh pending-disabled and retain Job recovery. | Avoids mistaking controller acknowledgment or a feed hold for confirmed file pause or stopped rotation. Proposal 4: scroll_area · accept | Job recovery / Adjust feed | Put correction and the active playback toolbar before secondary facts on compact fallbacks. Use one labeled vertical overflow region for remaining observations and links, leaving stable Back/Home/Stop visible and consistent. | Makes recovery and feed navigation reachable without adding a modal or reducing touch targets. Proposal 5: toolbar · additional | n70, operator_pause_observed, operator_pause, n72, n80, n81 | Retain the existing text toolbar with an explicit accessible playback label. Resolve both Pause branches before deduplication. Keep applicable Pause/Resume legible first, size the row to its actual children plus padding, and separate Adjust feed and Cancel… into a second measured group if necessary. Preserve state, capability, path and pending gates and exact navigation actions. | Protects access to interruption controls while preventing feed adjustment or cancellation review from being mistaken for an immediate playback action. Checks/uncertainties: Use independent synthetic spindle validity and unit cases, Tool 0 and multi-digit IDs, signed X/Z and optional A/B/C. Keep actual frame and radius/diameter interpretation unspecified unless reported. Never add Y or extrusion flow to an ordinary lathe. | Verify elapsed and estimate nonnegative seconds, percent 0–100, independent stale data, long names and no duplicate countdown. Compare Hold with running and paused playback; neither confirms spindle shutdown. | Test selected, pending pause/resume, acknowledged unchanged, denied, uncertain, suspended, failed and stale completion. Inspect one eligible job_pause or job_resume, n38 refresh_status, Adjust feed with override=feed, Cancel confirmation push and Job recovery without invented arguments. | Exercise offscreen focus and Back using touch, wheel, keyboard, encoder, joystick and buttons; inspect resized active layouts and system recovery without replay. | The active state, multi-axis report fit, host tool freshness, playback authorization and eligibility of the supplied small layouts are not demonstrated. No measured trend or tool history supports a chart or timeline.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/run-lathe.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/run-lathe.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/run-lathe.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/run-lathe.yaml 11 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/run-lathe.yaml 11 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #run-lathe-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#run-lathe-3-0). Historic evidence; reconcile actual current revision before acting.

A compact playback strip and a wrapping instrument bank: Now fully in view — Settings, Settings, 40 degree, Recovery guide · Fixed workspace rail Turning operators need to see the paused state, progress and feed control together while retaining immediate access to Stop. On short displays, inline state and progress readings reclaim vertical space without shrinking buttons. The narrow portrait gains taller controls and clearer axis values using its substantial spare height. On wider displays, fixed starting widths let instrument cards share a row as space permits, while retaining wrapping and growth on compact displays. The round layouts gain tighter instrument spacing without reducing the footer or removing scrolling. The large panel also gains a more compact navigation summary. The pictured large panel reports Idle beside paused, which needs an observation and binding review outside this presentation patch. Verify signed values, long filenames, hidden completion and recovery states, populated device readings, focus reveal, round clipping and rail movement with companion renders. The unpictured short landscape variant is included from its outline. Check Universal Large eligibility separately against the requested threshold above 800 × 600, distinct from the current 600 × 400 generator minimum. No changed layout has been rendered here.

### Existing Markdown review (recorded at earlier revision) — run-lathe.md
Source: [run-lathe.md](../../../docs/research/screen-reviews/universal-large/run-lathe.md). Historic evidence; reconcile actual current revision before acting.

# Run lathe Source is `examples/interface-sets/universal-large/run-lathe.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `3531a504d2d531753bf878282ffe4b1b9efb5306a94153a6d7aca9b142d00456`). The Turning title and empty-job card fit. The unknown-state explanation continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `38c7e849b64dab7a19e0244eeb0d4e90854a10a50c6183aae00ef832b76726eb` for universal-large. The missing selection and unknown job state cards fit with Choose file, Refresh observations and Recovery guidance. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `70a503def8e56c526a0b49ed90f8e14cfe519cd72d6620ffa751aafd61eebf82` for universal-large. The empty selection card and Choose file fit. The unknown job state card begins at the lower scroll edge. Back and Stop remain visible. No control was activated. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
