# Job — screen design history

**Source:** [job.yaml](job.yaml) · ID `universal-job` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `01ffd71fd26bea60537bc007febc3f95b3fd916bf60d973ee635c35036f98d82` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The current job's state and progress with pause, resume and cancel.

- Root kind: `container`.
- Component/node kinds in current source: `container` (160), `button` (140), `text` (138), `navigate` (105), `machine_request` (28), `refresh_status` (14), `back` (7), `icon` (7), `job_pause` (7), `job_resume` (7), `progress` (7), `clock` (2), `toolbar` (2), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Job`, `Playback request`, `Waiting for controller`, `No job running`, `Choose file`, `Job state unknown`, `Job state not reported`, `Refresh`, `Refresh observations`, `Job recovery`, `File selected`, `Review before start`, `Program complete`, `Machine observations`, `Choose next file`, `Completed file unavailable`.
- Addressable binding references (sample): `machine.job.state == "pause_requested" ? "Pause requested · awaiting confirmation" : "Resume requested · awaiting confirmation"`, `(machine.job.path ?? "") != "" ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 420, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`; `{"shape": "rect", "min_width": 320, "min_height": 241, "max_height": 399, "priority": 1}`.

Authored navigation examples:
- Machine dashboard > [Job] Job
- Machine dashboard > [Files] Files > [Current job] Job
- Machine dashboard > [Files] Files > [Review] Review job > [Current job] Job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/jobs/recovery.yaml`, `job-review.yaml`, `shared/machine-v1/common/status.yaml`, `tune.yaml`, `shared/machine-v1/common/cancel-confirm.yaml`, `run-lathe.yaml`, `run-plotter.yaml`, `run-laser.yaml`, `run-cnc.yaml`, `run-printer.yaml`, `shared/machine-v1/information/live-job-time.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [home.md](home.md), [job-review.md](job-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2490/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+39/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+45/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5286/−950).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+124/−412).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+100/−58).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+78/−11).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4156/−6598).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes; P=/home/arthur/dev/smoothieware/smoothie-control; git -C $P log --oneline -3; find $P/examples/interface-sets $P/examples/shared-screens $P/packages $P/web/src $P/native $P/contracts -newer b7.log -type f \( -name '*.py' -o -name '*.ts' -o -name '*.vue' -o -name '*.css' -o -name '*.yaml' -o -name '*.cpp' -o -name '*.hpp' -o -name '*.json' \) -not -path '*/node_modules/*' | head -40; echo; cd b7/examples/interface-sets; python3 ../../../tree.py cnc/job.yaml root 7 | cut -c1-230; ls; ls -la universal/job.yaml printer/job.yaml; ls ../shared-screens/machine-v1 | head -80

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 479. All examples show Waiting for job status, Refresh and Job recovery, not a confirmed idle or running job. At 800×480 and 360 this small group is crowded against the top; 256×144 has very short buttons and the bar has unused room below. The unseen active branch includes real linear progress, playback requests, timing, monitors and cancellation navigation. Historical job bar/pie/donut/timeline charts lack source series or phases, and tabs/carousel would obscure control state. A progress ring is unnecessary where the existing bar and exact percentage fit. Proposal 1: panel · accept | n29 / n30 / n31 / n32 | Center the measured waiting-status group in the available body when it fits. On 800×480 use a clear state line above two balanced controls; retain the compact inline arrangement on 640×172 where it fits. Use small padding, readable themed button boundaries and a top-starting overflow alternative. | Makes Refresh and Job recovery easier to find without interpreting waiting as idle or expanding a whole screen of controls. Proposal 2: empty_state · accept | n9 / n11 | Only for a confirmed no-job state center a small No job running empty_state with Choose file action pushing controller-files with file_mode:pick. Keep unknown, selected, completed and stale completion branches separate. | Offers the next meaningful task without substituting file selection for status recovery. Proposal 3: alert · revise | playback_request_feedback / n48 / n49 / locked-job-pause | Keep concise separate Feed hold and file state text, and independently display action-specific pending, awaiting confirmation, not sent and uncertain feedback until matched observation. Use nonclosable alerts for genuine exceptional states where they fit and wrapping foreground text on micro. Explain paused missing path and resume capability separately. Retain stale-completion Refresh and actual request predicates. | Playback feedback currently prioritizes delivery over Hold and otherwise emits a blank space. The small alert can consume valuable playback space, and locked-job-pause only tests pause capability, not resume authority. Proposal 4: toolbar · accept | n56 / operator_pause / n58 / n60 / n59 | Retain the text toolbar with an accessible group name. Put the applicable Pause or Resume first, retain Tune and distinct Cancel job… navigation; use a measured horizontal overflow alternative where needed. Do not move Stop… into the strip. | Keeps the urgent operation accessible while preserving the dedicated cancel confirmation. Proposal 5: stack · accept | n69 / n70 / n70-progress | Use a horizontal space-between stack for Progress and the exact known percentage, with the existing linear bar immediately beneath. Use one validity/range predicate for both text and bar; keep explicit No reading or Stale instead of a zero-sized fabricated result. | Improves spatial comparison and avoids inconsistent numeric and graphic states. Proposal 6: time_remaining · revise | job_countdown / n73 / n76 | Only show time_remaining in the current running branch where both readings are validated nonnegative seconds, using clock format if zero-padding is required. Avoid duplicate estimates and elapsed lines. For independently valid or stale durations use separately guarded formatted text or existing text-mode clock, with explicit unit checks and padded subordinate fields. Do not substitute panel elapsed time. | time_remaining falls back to machine.job.elapsed_s.value even when elapsed is omitted or a bound expression returns null. Its words formatter outputs 5m 8s, not 5m 08s, and discards seconds above an hour. It cannot safely implement the proposed independent guards unchanged. Proposal 7: scroll_area · accept | n53 / n62–n66 / n77 / n78 | Keep long paths and conditional profile monitors in one vertical viewport with a visible affordance and full-text reading access. Keep urgent playback state, controls and exits outside where practical. | Supports every applicable monitor without paginating or cutting off filenames. Checks/uncertainties: Render waiting, unknown with machine Run, confirmed idle, selected, starting, running, Hold subtypes, pause/resume requested, paused, suspended, cancelling, failed, complete and stale completion. Verify Recovery return_to:job and picker file_mode:pick. | Verify raw percent range and units, zero/fraction/100, duration boundaries and long mono paths; reported name alone cannot permit Resume. Test exactly one permitted pause/resume or refresh and no cancel request before its confirmation. | Check toolbar children versus trailing actions, horizontal focus reveal if needed, full control reach and Back across touch, wheel and physical inputs and system recovery. | The active toolbar layout, branch parent conditions, playback response timing and real duration telemetry are not visible.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/job.yaml 11 33.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/job.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/job.yaml 13 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/job.yaml 13 9.6 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/job.yaml 13 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-28
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-28). Historic evidence; reconcile actual current revision before acting.

Job: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — panel-random-check.html #s29
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s29). Historic evidence; reconcile actual current revision before acting.

Job: Identical · 0 pixels changed (0.00%) The opening view matches through Drawing monitor. This comparison does not cover the rest of the scrollable list.

### Historical comparison or proposal — astra-screen-design.html #job-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#job-0-4). Historic evidence; reconcile actual current revision before acting.

Give the paused job a compact control deck: Now fully in view — Tune running job The immediate decision is whether to resume, tune or cancel the identified job, with Back and Stop always available. Every 256 × 144 render cuts through Cancel job. Tighten the filename and state card and its surrounding gaps to recover space for the complete action group without shrinking buttons. Apply similar spacing to the short landscape variants, including the unpictured intermediate height range. On the 640 × 172 bar, put filename and state side by side to make room for Tune while retaining the existing action rail. On narrow portrait displays, use some of the unused vertical space for larger playback controls and exits. On Universal Large, place the progress percentage alongside its label and emphasize the live playback state. Preserve the round layouts and other standard roots because their visible controls are already well grouped. The large panel shows Idle alongside paused, which warrants a binding and observation-refresh check. Verify disabled Resume against controller capabilities, long filenames, hidden feedback, unpictured sizes and alternate playback states. Request companion destination frames to check rail movement and review Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum. These presentation edits have not been rendered.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal · Job: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — job.md
Source: [job.md](../../../docs/research/screen-reviews/universal/job.md). Historic evidence; reconcile actual current revision before acting.

# Job Source is `examples/interface-sets/universal/job.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `79752820dabc87d1a42d5bb2a48f12086e4667343f7bb7c378ead55adbcab3be`). The empty-job card and Choose file link fit. The unknown job state explanation continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `61bfa12b0840064f03c172b9dfe280af2a7066c280bef531b996f2b5751624ff`. Empty selection and Choose file fit. The unknown state begins below. Historical desktop Universal browser replay JPEG SHA-256 `151ab3e68b5415f03099e158a1c7f9d7831a3aec00e9e0591a1d9505f9b10c93`. Empty job, unknown status and recovery actions fit. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification. The [current playback delivery review](../inventory/job-workflows.md#pause-and-resume-delivery) records the shared result handling, applicable route checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
