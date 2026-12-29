# Drawing monitor — screen design history

**Source:** [run-plotter.yaml](run-plotter.yaml) · ID `universal-large-run-plotter` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b0b864e73cbd0c9d91fbd3aa3d0d8c78ca199a822197b10b15a28df48fbe1100` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Running-job screen for plotting, with job control and overrides.

- Root kind: `container`.
- Component/node kinds in current source: `text` (78), `container` (68), `button` (30), `navigate` (22), `machine_request` (10), `progress` (5), `job_pause` (4), `menu_link` (4), `refresh_status` (4), `time_remaining` (3), `back` (2), `clock` (2), `divider` (2), `icon` (2), `job_resume` (2), `toolbar` (2).
- Current visible labels from authored roots (sample, not a render): `Drawing monitor`, `Playback request`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Waiting for controller`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.state == "paused" ? "Job paused" : "Job running"`, `text(machine.job.path ?? "No selected program")`, `concat(text(machine.tool.value ?? "—"), "")`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Drawing monitor] Drawing monitor

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `status.yaml`, `jobs.yaml`, `job-recovery.yaml`, `job-review.yaml`, `override-adjust.yaml`, `cancel-confirm.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+3845/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+72/−20).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−28).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+9147/−3786).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1129/−7775).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+334/−48).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+91/−53).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+629/−302).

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

Catalogue case 353. The 800×480 Drawing monitor has a readable Job rail and a compact waiting/Refresh/recovery group. Idle and None selected in the rail do not establish current job status. The 360 circle exposes both corrective actions; 640×172 shows Refresh and the beginning of the next row, a plausible scroll boundary. The 256×144 preview exposes only workspace facts. These are simulated fallback views, not evidence of an active drawing or of Universal Large eligibility. Preserve the distinction between feed hold, file playback and actual tool state. Proposal 1: key_value · accept | n84 / n85 | Use Tool with the reported tool value, retaining zero, and explicit No reading or Stale when supported. Do not call it a particular pen or imply pen-up/down without a mapping. Use the existing file path/reported-name distinction nearby. | Removes ambiguity between no tool report and a numbered tool without inventing assignments. Proposal 2: stack · revise | n87–n100 | Use row stacks with align stretch, gap small and equal zero-basis growing child columns for configured X/Y, then eligible ABC. Bind exact signed text and reported units with explicit stale and unavailable branches. Keep Tool separate when a third cell would compromise XY. Use one progress label/value line with the bar's range guard and one running countdown only when both second-valued samples qualify; retain independently valid timing when paused or partially reported. | A stack is suitable, but the shown axis expressions do not establish a frame or distinguish stale readings, and the two countdown instances can independently include elapsed time. Proposal 3: alert · accept | playback_request_feedback / n36 / n47 | Use nonclosable local warnings for not-sent, uncertain or stale status. Keep the ordinary requested state wrapping and show Hold with true file state independently. Preserve manual Refresh, the separate review and recovery routes and the current Pause/Resume guards. | Prevents a request acknowledgment or feed hold being interpreted as successful pause or pen lift. Proposal 4: scroll_area · revise | Job recovery / Adjust feed | Audit family selection first. In retained fallback roots place the active branch and corrective actions before optional rail facts. Use one labeled vertical scroll_area for overflow, fade false where it masks text, with the exits outside. Inspect actual parent conditions and retain one applicable Pause or Resume control with its complete original guard, not a new playback action. | The family is intended for large rectangles. A toolbar's children scroll independently, and duplicating the observed and ordinary Pause controls could produce two request surfaces. Proposal 5: key_value · additional | n15/n16 and n55/n56 | Use an inline Progress pair with a directly bound percentage including % once, or Stale/No reading. Preserve the independently guarded progress primitive. Retain character-wrapped monospace paths instead of forcing them through the pair's 80-character value limit. | Makes progress consistent between rail and task without conflating an invalid percentage with zero. Checks/uncertainties: Simulate waiting, selected, running, paused, Hold with active and paused files, requested transitions, failed, fresh complete and stale complete. Verify Refresh sends only refresh_status and Pause/Resume retain capability, state, path and pending checks. | Check feed-only override navigation, picker file_mode pick, review, cancel-confirm, recovery and Stop pushes; no automatic start or replay after connection recovery. | Compare native and Wasm focus reveal, touch drag, wheel, encoder, joystick and two-button return on all pictured geometries and actual large boundaries including 800×600 and 1024×600. | Active playback, configured axes, tool validity, parent branch visibility, observation freshness and actual family cutovers are not demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/run-plotter.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/run-plotter.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/run-plotter.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/run-plotter.yaml 11 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/run-plotter.yaml 11 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-17
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-17). Historic evidence; reconcile actual current revision before acting.

Drawing monitor: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #run-plotter-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#run-plotter-3-0). Historic evidence; reconcile actual current revision before acting.

Pair playback controls with a centered job dashboard: Now fully in view — Settings, Settings, 20 mm, 40 degree · Fixed workspace rail The drawing operator needs to distinguish paused playback from completion, read progress and reach Stop immediately. Center the paired state and progress readings beneath Pause and Resume, with stronger values on the small and tall variants. Use spare portrait height for larger controls and exits. Tighten the shortest layouts to expose more of Adjust feed while retaining the fixed exits and landscape action rail. On the large layout, use flexible coordinate tiles so Tool, X, Y and A can share a row when space permits, reducing the clipped second row. Preserve disabled controls, scrolling and conditional recovery actions. The large sidebar reports Idle while the job reports paused, which needs an observation and binding review. Verify long signed coordinates, conditional states, the unpictured short landscape variant and remaining display sizes after rendering. Check Universal Large eligibility against the requested threshold above 800 × 600, separately from the generator minimum of 600 × 400.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Drawing monitor: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — run-plotter.md
Source: [run-plotter.md](../../../docs/research/screen-reviews/universal-large/run-plotter.md). Historic evidence; reconcile actual current revision before acting.

# Run plotter Source is `examples/interface-sets/universal-large/run-plotter.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `0432af1bd48ecfeaef4c38856748cb9bd230f8232f0aeb55d2dcce4a768e6afa`). Drawing and the empty-job card fit. The explanation of unknown state continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `1c0554ef1e4837cebd2ed66883aae43953e6a48bd81a75f069576eb8dc6cdeb3` for universal-large. The missing selection and unknown job state cards fit with Choose file, Refresh observations and Recovery guidance. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `6ff357476a9ddc6c5f27020598b4662551c85d6b721aedf489065b6e1eacd7c0` for universal-large. The empty selection card and Choose file fit. The unknown job state card begins at the lower scroll edge. Back and Stop remain visible. No control was activated. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
