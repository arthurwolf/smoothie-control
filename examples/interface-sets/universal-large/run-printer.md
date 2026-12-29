# Print monitor — screen design history

**Source:** [run-printer.yaml](run-printer.yaml) · ID `universal-large-run-printer` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b932950b2906147605b8edac98e1b84f2255a0de12685c7e467995674b819713` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Running-job screen for 3D printing, with job control and overrides.

- Root kind: `container`.
- Component/node kinds in current source: `text` (62), `container` (60), `button` (30), `navigate` (22), `machine_request` (10), `progress` (5), `job_pause` (4), `menu_link` (4), `refresh_status` (4), `time_remaining` (4), `back` (2), `clock` (2), `divider` (2), `icon` (2), `job_resume` (2), `key_value` (2), `toolbar` (2).
- Current visible labels from authored roots (sample, not a render): `Print monitor`, `Playback request`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Waiting for controller`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.state == "paused" ? "Job paused" : "Job running"`, `text(machine.job.path ?? "No selected program")`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Print monitor] Print monitor
- Universal workspace > [Job] Job > [Review before start] Review job > [Print monitor] Print monitor

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `status.yaml`, `jobs.yaml`, `job-recovery.yaml`, `job-review.yaml`, `override-adjust.yaml`, `cancel-confirm.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [job-review.md](job-review.md), [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+4021/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+104/−28).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−28).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+9295/−3965).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1143/−7907).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+174/−98).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+607/−265).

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

Catalogue case 354. The 800×480 Print monitor shows a useful waiting reason, Refresh and Job recovery beside the Job rail; 360×360 retains both actions. At 640×172 the recovery row begins below the scroll edge, whereas 256×144 shows State/File instead of the task. None demonstrates print telemetry, so the empty area is not evidence that temperature graphs or additional controls fit. The primary active-print decision is playback control with trustworthy progress, temperature and layer context. Proposal 1: temperature_view · revise | n82 / n83 / n85 / n86 | Use source custom, unit celsius, show_target false and explicit a11y labels for the independently mapped Hotend and Build plate. Show each numeric view only for known non-null Celsius values exactly representable at the chosen decimals. Keep the complementary original precision text and distinct mapping, stale, missing and unit branches. Keep both sensors in a measured equal-width group only when present. | temperature_view is appropriate only for representable values; its decimals maximum is two, standard sources fall back to T/B, and its missing display is not a substitute for the existing observation reasons. Proposal 2: key_value · accept | print_layer / n55 / n56 | Keep Layer inline or stacked by width; use explicit unavailable text for each missing side. Add an inline Progress pair with the same known non-null 0–100 guard as the bar. Do not calculate percentage from the layer count. Validate nonnegative second units and avoid repeated countdowns. | Separates layer position from file completion and prevents a fabricated percentage. Proposal 3: alert · accept | playback_request_feedback / n36 / n37 | Show nonclosable local failure/uncertainty alerts; keep pending and acknowledged-but-unconfirmed text wrapping in the layout. Preserve Hold plus file state and separate stale completion from Program complete. Keep existing Refresh and recovery actions. | Avoids interpreting acknowledgment as resumed printing or completed work. Proposal 4: scroll_area · revise | Job recovery / Adjust flow | Check Universal Large eligibility before changing fallbacks. Reserve Stop and exits, then a single applicable playback action and concise outcome. Use one vertical scroll_area for remaining print facts, recovery and extruder-only n93; preserve override-adjust.yaml with override flow. Keep correction actions first while waiting. | The micro preview is an eligibility problem as well as a priority problem. Keeping an entire toolbar fixed alongside long request feedback can leave no usable viewport. Proposal 5: progress_circular · additional | Valid running progress on a retained round layout | Only compare a medium or large passive ring with the existing linear presentation if it leaves Pause visible. Gate the complete component on a known non-null percentage in 0–100, give it an accessible print-progress label and retain exact text if the ring's integer formatting loses precision. | A compact round progress display could leave more space for layer and playback context; it is not a substitute for the unknown state. Checks/uncertainties: Exercise both Job and Review entry paths, all playback and refresh delivery states, Hold versus paused, missing resume path, denied authority and changed controller context. Check one typed request per authorized activation. | Compare zero and stale temperatures, bed-only, multiple mappings, layer/count independently missing, elapsed-only, long durations, 0% and 100%. No fabricated layer-derived progress or heater commands. | Check touch, keyboard, encoder, joystick and button traversal to offscreen content, resize and Back; compare 800×600, 1024×600 and larger workspaces. | No active-print capture, history series, target-readback requirement or verified refresh cadence is supplied. The historical thermal graph and job timeline proposals therefore lack data here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/run-printer.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/run-printer.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/run-printer.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/run-printer.yaml 11 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/run-printer.yaml 11 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #run-printer-4-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#run-printer-4-0). Historic evidence; reconcile actual current revision before acting.

Make the paused print readable at a glance: Now fully in view — Settings, Settings, Recovery guide · Fixed workspace rail The operator needs to identify the file, check whether printing can continue, see progress and temperatures, and retain immediate access to Back and Stop. On the shortest displays, compact the gaps and pair each temperature with its label horizontally so the readings have a better chance of clearing the footer. Keep State stacked to accommodate longer values. On round and standard displays, tighten the secondary readings while preserving the larger playback controls. On narrow portrait displays, use the spare height for larger touch targets and stronger state and progress values. On short landscape displays, put Progress beside its percentage and retain the existing action rail where present. On Universal Large, give the four secondary readings a shared row and the three observed playback readings a shared row, freeing space for recovery actions. The large panel also shows Idle in the navigation rail while the job says paused. Check observation freshness and state identity separately, and request companion destination frames to verify rail stability. Check Universal Large eligibility against the requested above-800 × 600 threshold separately from the generator's 600 × 400 minimum. The unpictured landscape roots, larger resolutions, long filenames, longer state values, populated layer readings, conditional playback and recovery states, and printer-only observed Pause remain visually unverified. Preserve disabled controls, scrolling, focus reveal, confirmations and all bindings.

### Existing Markdown review (recorded at earlier revision) — run-printer.md
Source: [run-printer.md](../../../docs/research/screen-reviews/universal-large/run-printer.md). Historic evidence; reconcile actual current revision before acting.

# Print Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4fd07f55af061a11b144c2f181802fd60b58648882c278550221f03697ea107d`). No selected job and its Choose file action fit. The distinct Job state unknown card begins before the lower marker, and its follow-up actions need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `d2c0b029bafa25c7498f37f045095247daacabab459391cf0e4cc21cb989f13b` for universal-large. The missing selection and unknown job state cards fit with Choose file, Refresh observations and Recovery guidance. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `878b5338089bb13acfc6d1d4734bbd92601f3f89c9b046876c5e1be6e3e2d6d1` for universal-large. Empty job selection and Choose file fit, followed by the unknown job state at the scroll edge. Back and Stop remain visible. No control was activated. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
