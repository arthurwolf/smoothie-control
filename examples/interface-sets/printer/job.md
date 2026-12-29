# Job — screen design history

**Source:** [job.yaml](job.yaml) · ID `printer-job` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fdb86610af868729a62f41bde5c34bcfdb9825d39aa9a036e8d06db4bd00e1af` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The current job's state and progress with pause, resume and cancel.

- Root kind: `container`.
- Component/node kinds in current source: `container` (160), `text` (138), `button` (112), `navigate` (77), `machine_request` (28), `refresh_status` (14), `back` (7), `icon` (7), `job_pause` (7), `job_resume` (7), `progress` (7), `clock` (2), `toolbar` (2), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Job`, `Playback request`, `Waiting for controller`, `No job running`, `Choose file`, `Job state unknown`, `Job state not reported`, `Refresh`, `Refresh observations`, `Job recovery`, `File selected`, `Review before start`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 420, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`; `{"shape": "rect", "min_width": 320, "min_height": 241, "max_height": 399, "priority": 1}`.

Authored navigation examples:
- Printer dashboard > [Job] Job
- Printer dashboard > [Files] Files > [Current job] Job
- Printer dashboard > [Files] Files > [Review] Review job > [Current job] Job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/file-browser.yaml`, `shared/machine-v1/jobs/recovery.yaml`, `job-review.yaml`, `shared/machine-v1/common/status.yaml`, `shared/machine-v1/common/tune-alt.yaml`, `shared/machine-v1/common/cancel-confirm.yaml`, `run-printer.yaml`, `shared/machine-v1/information/live-job-time.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [home.md](home.md), [job-review.md](job-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2235/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+39/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+45/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5097/−878).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+113/−366).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+100/−58).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+50/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3851/−6238).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes; P=/home/arthur/dev/smoothieware/smoothie-control; git -C $P log --oneline -3; find $P/examples/interface-sets $P/examples/shared-screens $P/packages $P/web/src $P/native $P/contracts -newer b7.log -type f \( -name '*.py' -o -name '*.ts' -o -name '*.vue' -o -name '*.css' -o -name '*.yaml' -o -name '*.cpp' -o -name '*.hpp' -o -name '*.json' \) -not -path '*/node_modules/*' | head -40; echo; cd b7/examples/interface-sets; python3 ../../../tree.py cnc/job.yaml root 7 | cut -c1-230; ls; ls -la universal/job.yaml printer/job.yaml; ls ../shared-screens/machine-v1 | head -80
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; rg -n "query_kind: ?homing|\"query_kind\": ?\"|'query_kind'" examples/interface-sets/*.py examples/shared-screens/author.py | cut -c1-220 | head -20; rg -n -A14 "status_refresh_delivery" examples/interface-sets/printer/job.yaml | head -60 | cut -c1-200; rg -n "demo_job|demo_progress|demo_file" demos/3d-printer/paused.yaml | head -5 | cut -c1-250; rg -n "corner_" demos/3d-printer/mesh.yaml | head -4 | cut -c1-250

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 246. All four images show Waiting for job status, not a confirmed idle or running job. At 800×480 and 640×172 the state shares a row with Refresh while Job recovery spans the next row; the group is stranded at the top. The 360 circle and 256×144 use short stacked targets. The source has materially different selected, stale-completion, running and paused branches. The controller feed hold and file playback state must not be conflated. Proposal 1: stack · accept | n29–n32 | Center the waiting group when it fits. Use a prominent readable state above two equivalent growing Refresh and Job recovery targets on roomy layouts; stack on narrow panels. Keep recovery's return_to job argument and existing Refresh bindings. | Uses empty space for reachable targets without interpreting waiting as idle. Proposal 2: time_remaining · accept | job_countdown/n69/n72 | Use one countdown for validated running durations in seconds; bind explicit remaining and elapsed where supported. Retain independent reported text for partial data and paused states, with nonnegative/second checks, stale versus No reading and humanized duration. Avoid displaying a duplicate estimate. | Prevents an invalid or locally advancing estimate while retaining useful partial reports. Proposal 3: key_value · accept | n65/n66 | Use an inline Progress pair with exact reported percentage, matched to the bar's known, non-null 0–100 gate and verified percent unit. Show Stale or No reading otherwise and hide the bar. | Removes disagreement between printed progress and its visual indicator. Proposal 4: alert · revise | playback_request_feedback/n7/n48 | Use separate persistent conditionally visible alerts or compact wrapped text for outstanding action delivery and Hold/file state; never emit the space placeholder. Keep acknowledged as awaiting telemetry until the corresponding state appears. Report pause and resume capability separately, and missing resume path locally. Retain the original button gates and require reconciliation before any uncertain retry through verified request handling. | The current feedback can reserve a blank line or mask Hold behind delivery. Only pause capability is shown by the generic lock, and only pending is explicitly excluded by playback buttons. Proposal 5: scroll_area · accept | n53–n74 | Group overflowing supporting details and navigation in one vertical viewport, leaving urgent state, playback toolbar and fixed shell accessible. Allow full file reading rather than relying on two-line ellipsis. | Preserves immediate playback access and reaches Detailed timing on small panels. Proposal 6: toolbar · additional | n56/operator_pause/n58/n60/n59 | Retain the small text toolbar and the existing independently guarded Pause/Resume buttons. Keep playback first, with Tune and the distinct Cancel job… push; verify the scrolling children slot versus nonshrinking actions slot so essential interruption access is not hidden. | Preserves fast playback access without replacing transition states with a local toggle or a tab selection. Checks/uncertainties: Simulate zero timestamp, unknown during Run, known idle, selected, starting, running, requested transitions, paused, suspended, cancelling, failed, stale and confirmed completion. | Verify one refresh_status with pending disabled, recovery return_to:job, Choose file with pick, Review before start as navigation only, job_pause and path-qualified job_resume only on eligible activation. Cancel and Stop must open their existing destinations. | Compare validated percent text/bar at 0, fractions, 100 and malformed reports. Ensure a single running countdown only when both readings are known nonnegative seconds; preserve independently readable partial durations and paused values without extrapolation. | Check all sizes, translated labels, touch, wheel, arrows, two-button, joystick and encoder traversal, file reading, return, resizing and recovery. | No active layout, confirmed completion, request correlation, history series or physical focus evidence is supplied. Historical job charts/timeline need data beyond a snapshot.

### Historical comparison or proposal — component-adoption-gallery.html #square-time
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#square-time). Historic evidence; reconcile actual current revision before acting.

Keep Cancel in reach during a print: Earlier version. The screen source has changed since this capture. The compact time row keeps Pause, Tune and Cancel fully visible, even with the permission warning. Tests check the visible bounds of both times and all three controls across ten interfaces.

### Historical comparison or proposal — component-adoption-gallery.html #paused-report
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#paused-report). Historic evidence; reconcile actual current revision before acting.

Read elapsed time while paused: Earlier version. The screen source has changed since this capture. The centred clock shows the reported duration beside the estimate. Resume and Tune share a row, leaving Cancel visible. The clock displays controller text. It has no local timer. Tests cover a zero reading, stale data and incorrect units.

### Historical comparison or proposal — component-adoption-gallery.html #running-clock
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#running-clock). Historic evidence; reconcile actual current revision before acting.

Read the estimated time left: Earlier version. The screen source has changed since this capture. The clock distinguishes hours from minutes and keeps elapsed time below the estimate. The monitor link still fits. Playback test 222 checks simulated Pause and Resume requests. Timing test 244 checks disabled Pause, separate Cancel, target height and the response to missing, stale and paused observations.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/job.yaml 7 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/job.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/job.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/job.yaml 9 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch printer/job.yaml 9 52.9 x 5.4

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-25
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-25). Historic evidence; reconcile actual current revision before acting.

Job: The completed-job view separates the reported file from running controls and explicitly handles a controller that supplies no filename. Session transcript line 33211. Completed jobs show the reported file separately from running controls and state when the controller supplied no filename. Before route examples/interface-sets/printer/job.yaml · source SHA-256 906b15d3368d479f61d61bb116169852d8d4b8c4db62ad2df476136d81403104 After route examples/interface-sets/printer/job.yaml · source SHA-256 bae6af23a082e5374d469df95156b245de7f930c0cfc1f7d46f29e755fe18295 Selected rendered-source diff

### Historical comparison or proposal — panel-changes.html #ranked-25
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-25). Historic evidence; reconcile actual current revision before acting.

Job: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — astra-screen-design.html #job-1-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#job-1-4). Historic evidence; reconcile actual current revision before acting.

Give the paused job a compact control deck: Now fully in view — Tune running job The immediate decision is whether to resume, tune or cancel the identified job, with Back and Stop always available. Every 256 × 144 render cuts through Cancel job. Tighten the filename and state card and its surrounding gaps to recover space for the complete action group without shrinking buttons. Apply similar spacing to the short landscape variants, including the unpictured intermediate height range. On the 640 × 172 bar, put filename and state side by side to make room for Tune while retaining the existing action rail. On narrow portrait displays, use some of the unused vertical space for larger playback controls and exits. On Universal Large, place the progress percentage alongside its label and emphasize the live playback state. Preserve the round layouts and other standard roots because their visible controls are already well grouped. The large panel shows Idle alongside paused, which warrants a binding and observation-refresh check. Verify disabled Resume against controller capabilities, long filenames, hidden feedback, unpictured sizes and alternate playback states. Request companion destination frames to check rail movement and review Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum. These presentation edits have not been rendered.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Feed hold with an active file: The controller reports a feed hold while playback remains active. Pause is still the available file action.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Feed hold with a paused file: The feed hold is still present. The file is paused, so Resume occupies the same position as Pause in the previous example.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Show a name reported by the controller: The controller supplied a filename and an elapsed time. Reported identifies the source. It does not authorize cancellation.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Drop the old percentage when the file changes: These fixtures illustrate different service outputs. The old view keeps bracket.nc at 25%. The updated view uses new.nc at 3%. The timing tests cover the transition separately.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Printer · Job: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../docs/research/screen-reviews/printer/job.md). Historic evidence; reconcile actual current revision before acting.

# Job Source is `examples/interface-sets/printer/job.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `3528c6fd50b0a02fe36ddb6f6212afb4ab64fe72181102d5ca48cd969a79a201`). The empty-job card and Choose file link fit. The unknown job state explanation continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `61bfa12b0840064f03c172b9dfe280af2a7066c280bef531b996f2b5751624ff`. The empty selection and Choose file fit. The unknown state begins at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `151ab3e68b5415f03099e158a1c7f9d7831a3aec00e9e0591a1d9505f9b10c93`. Empty selection and unknown state guidance fit, with both navigation links and Refresh. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
