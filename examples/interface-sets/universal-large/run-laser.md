# Laser monitor — screen design history

**Source:** [run-laser.yaml](run-laser.yaml) · ID `universal-large-run-laser` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `11df4cb8618a721ce57749fc2a8166b7746dc5afb0aa7f3ab64bbfa70615f7fd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Running-job screen for laser work, with job control and overrides.

- Root kind: `container`.
- Component/node kinds in current source: `text` (82), `container` (74), `button` (30), `navigate` (22), `machine_request` (10), `progress` (5), `job_pause` (4), `menu_link` (4), `refresh_status` (4), `time_remaining` (3), `back` (2), `clock` (2), `divider` (2), `gauge` (2), `icon` (2), `job_resume` (2), `status_led` (2), `toolbar` (2).
- Current visible labels from authored roots (sample, not a render): `Laser monitor`, `Playback request`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Waiting for controller`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.state == "paused" ? "Job paused" : "Job running"`, `text(machine.job.path ?? "No selected program")`, `(machine.door ?? "") == "open"`, `concat(text(machine.door ?? "—"), "")`, `machine.laser.power.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Laser monitor] Laser monitor

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `status.yaml`, `jobs.yaml`, `job-recovery.yaml`, `job-review.yaml`, `override-adjust.yaml`, `cancel-confirm.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+4013/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+72/−20).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−28).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+9448/−3957).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+902/−7754).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+334/−48).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+227/−106).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+612/−289).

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

Catalogue case 351. The 800×480 and 360 Laser monitor examples show Waiting for job status, Refresh and Job recovery rather than live laser readings. At 640×172 the recovery route is below the edge; 256×144 exposes only generic status. The active source distinguishes reported door, laser power in percent, file playback, machine Hold and override.speed. Those are independent facts. The 64 px small gauge is supplementary to the numeric laser-power text and cannot establish actual emission, an interlock or job readiness. Proposal 1: status_led · accept | n85_door_light / n85 | Bind on to the open comparison, not true. Continue to show the lamp only for recognized open/closed readings, keep warning tone and explicit Door open/closed text; replace the dash with Door not reported for unavailable data. Provide an accessible condition label. | Corrects a potential permanently dark indicator without making color the only cue. Proposal 2: meter · accept | laser_level / n88 | On short active roots only, substitute a small horizontal 0–100 meter for the gauge under exactly the existing known-percent bounds guard. Keep the numeric Laser power value and Stale/No reading fallbacks, with no threshold colors or scale editing. | Reclaims vertical space for door and Pause while remaining a level rather than job progress. Proposal 3: alert · revise | playback_request_feedback / n36 / n85 | Use one prominent nonclosable open-door warning in place of a redundant ordinary door line when space allows, retaining explicit text and lamp. Keep separate wrapping playback delivery and Hold/file state, and a nonclosable warning for uncertain/not-sent or stale completion. Preserve the original Pause/Resume capability, playback, path and pending guards and host authorization; do not invent an interlock or infer beam state. | A second permanent open-door alert alongside the warning lamp and text can duplicate the same condition and obscure Pause. No source establishes a specific door-triggered playback consequence or an additional laser profile gate on Resume. Proposal 4: scroll_area · accept | Job recovery / Adjust laser scale | Prioritize job-status reason and correction over passive rail content on short fallbacks. Keep active door status, playback feedback and applicable primary action in view; put optional observations and speed-argument adjustment in one labeled overflow area. Preserve fixed exits. | Makes recovery and scale navigation accessible without burying urgent state. Checks/uncertainties: Check the actual quoted on key after decoding, recognized open/closed reports, missing and unexpected values and any real freshness metadata. Confirm an unavailable door is not depicted as closed. | Test reported power 0, fractional, 100, negative, >100, null, wrong unit and stale; preserve the exact n88 text and original gauge when it fits. The short-root meter must be passive and omit its duplicate numeric readout. | Exercise running, paused, Hold, requested transitions, missing path, denial, uncertain and acknowledged outcomes. Inspect one eligible job_pause/job_resume, Cancel navigation, and Adjust laser scale→override-adjust.yaml with override=speed only when laser is true. | Test keyboard, wheel, touch, joystick, encoder and buttons through recovery, long paths, unit-valid timing, changed context, no automatic replay and eligible workspace roots. | No active laser fixture is provided. The semantic relation between speed override and optical power, the controller's protective functions and the parent guards on the alternate Pause controls are not established.

### Historical comparison or proposal — component-adoption-gallery.html #unnamed-elapsed
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#unnamed-elapsed). Historic evidence; reconcile actual current revision before acting.

Check elapsed laser time without an estimate: The larger clock shows the reported elapsed time. The adjacent estimate still says No reading. The clock uses the controller report. It cannot count ahead between updates.

### Historical comparison or proposal — component-adoption-gallery.html #laser-gauge
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#laser-gauge). Historic evidence; reconcile actual current revision before acting.

Distinguish power from job progress: The dial marks the reported power range next to the exact percentage. The horizontal bar above it tracks job completion. Test 222 checks zero, fractional and full power, stale data, invalid units and out-of-range readings without sending commands.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/run-laser.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/run-laser.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/run-laser.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/run-laser.yaml 11 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/run-laser.yaml 11 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — run-laser.md
Source: [run-laser.md](../../../docs/research/screen-reviews/universal-large/run-laser.md). Historic evidence; reconcile actual current revision before acting.

# Run laser Source is `examples/interface-sets/universal-large/run-laser.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `012010dadb62af3c3e9f4499bd25e2fff99ba2da219eae7801593a3f0949d8d7`). The Laser title and empty-job card fit. The unknown-state explanation continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `33ca451768463e2dce0a6f189d5254b27e1097d5e49cf1184fc8a549874e20e6` for universal-large. The missing selection and unknown job state cards fit with Choose file, Refresh observations and Recovery guidance. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `2808105df2ca65c55aeedb110c5a152af39e8e8f78f9b918c60e95c47282a689` for universal-large. The empty selection card and Choose file fit. The unknown job state card begins at the lower scroll edge. Back and Stop remain visible. No control was activated. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
