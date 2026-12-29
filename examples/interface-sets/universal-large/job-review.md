# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `universal-large-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `433793ff58b4c64ccffaabcdfdec7ac71a4e3b57c3bafc04238071c841e2bc29` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Check the selected file and machine readiness before starting the job.

- Root kind: `container`.
- Component/node kinds in current source: `text` (52), `button` (34), `navigate` (32), `container` (30), `back` (6), `machine_request` (4), `menu_link` (4), `divider` (2), `icon` (2), `job_start` (2), `refresh_status` (2), `status_led` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Review job`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Choose file`, `No file selected`, `Reported job state`, `File selected · verify setup.`, `Print readiness`, `Surface · Material · Heat`.
- Addressable binding references (sample): `(screen.start_path ?? "") != "" ? text(screen.start_path) : "Review job"`, `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `concat("Reported tool · ", (machine.tool.validity ?? "") == "known" ? text(machine.tool.value ?? "No reading") : "No reading")`, `(machine.door ?? "") == "open"`, `concat("Reported door · ", text(machine.door ?? "No reading"))`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Review before start] Review job
- Universal workspace > [Files] Files > [Review] Review job
- Universal workspace > [Job] Job > [Turning monitor] Turning monitor > [Review before start] Review job

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `jobs.yaml`, `temperature.yaml`, `run-printer.yaml`, `tools.yaml`, `coordinate-systems.yaml`, `laser-material.yaml`, `laser-setup.yaml`, `media.yaml`, `pen.yaml`, `turning.yaml`, `stop.yaml`.

Direct incoming source references (8, not a reachability claim): [job-center.md](job-center.md), [job.md](job.md), [jobs.md](jobs.md), [run-cnc.md](run-cnc.md), [run-laser.md](run-laser.md), [run-lathe.md](run-lathe.md), [run-plotter.md](run-plotter.md), [run-printer.md](run-printer.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+3631/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+64/−20).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+12/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4355/−1269).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+105/−4920).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2/−2).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+55/−26).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+482/−203).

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

Catalogue case 316. At 800×480 Review job repeats No file selected in the report and again beneath it, then displays preparation-category prose above a disabled Start strip. On 360 the same repetition crowds out corrections. At 640×172 the Choose file control is barely visible, and at 256×144 Start and exits leave almost no body. The meaningful state is a captured selection tied to epoch, session, path, playback state and session.job_path, not whichever filename was most recently reported. The title currently changes to an ellipsized path in populated states. Proposal 1: empty_state · accept | review-choose-first-file / n23 / n27 | When both paths are absent and no outstanding start outcome overrides the message, show one small No file selected state with Choose file action. Preserve new_list push with file_mode=pick and file_list Back. Retain reported job status and access to corrective setup, avoiding repeated missing-file copy. | Frees space for the next action and avoids implying that a file can start. Proposal 2: alert · accept | n27 | Use a nonclosable alert for the actual blocker or unconfirmed start. Keep request delivery separate from reported playback so running/starting does not silently erase a denial or unresolved request. Retain distinguishable not-sent, pending, acknowledged and uncertain states with existing Refresh/Current job routes. | Clarifies what to check before retrying and reduces duplicate starts. Proposal 3: section · revise | n29 / n35 / n43 / n51 / n58 | Use literal noncollapsible headings for only the applicable profiles, with small gaps. Remove n31/n39/n47/n54/n62 preparation lists. Keep the validated tool, work-offset and door reports and all conditional corrective links. Show last viewed only on a matching preparation/session/epoch using a conditional separate text or measured subtitle; never imply completed checks. | The proposed sections would retain checklist-like copy unless removed explicitly. section.title is literal; its subtitle can bind, but the template creates a subtitle row even when the expression returns empty text. Proposal 4: status_led · accept | n45_door_light | Use the supported on binding for reported open, warning tone, known-state visibility and an accessible Door open label; retain adjacent explicit text and unavailable handling. | Fixes a potentially misleading warning cue without adding a safety claim. Proposal 5: slide_to_confirm · revise | review-start | Keep review-start's explicit guarded activation and existing host confirmation pipeline as the baseline. Any additional deliberate confirmation must capture the identical reviewed path and context, check all current guards including screen.start_changed and pending/uncertain/acknowledged exclusions, and invalidate on selection, session, epoch and navigation changes. Trial a slider only with verified disarm lifecycle and equivalent physical confirmation/cancel access; never dispatch on slide alone. | The slide component has no automatic context-change disarm event and retains arming while disabled. Hiding it, leaving the screen or a timeout alone cannot establish the required review. Two-button operation is unproven. Proposal 6: scroll_area · accept | n4 / n23 | Keep Review job as stable title. Present the full captured and, if different, reported path in a character-wrapped task viewport without two-line truncation. Preserve named sections, refresh and alternate file access. Compact variants should not reserve a full start strip while no file is present; keep shell exits available. | Restores readable file identity and first action rather than a disabled Start-only view. Checks/uncertainties: Test new_list versus file_list, normalized /sd/ equality, reported-only selection, path changes away and back, stale context, long differing filenames and detours through every applicable process section. | Check Idle and selected prerequisites, nonempty capture, job.start, host denial, pending, acknowledged and uncertain. Inspect at most one job_start with screen.start_path following explicit consent; no retry after reconnect. | Check all nine frame reports, unknown tool, door open/closed/missing, hybrid profiles and no clearance inferred from status. | Exercise touch, keyboard, rotary, joystick and two-button access to Choose file, Current job, Refresh and review actions; verify full path reading and focus restoration. | No populated review or host confirmation view is provided. The actual section parent predicates, validity lifecycle and two-button slide support remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/job-review.yaml 16 27.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/job-review.yaml 16 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/job-review.yaml 16 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/job-review.yaml 20 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/job-review.yaml 20 35.0 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-10
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-10). Historic evidence; reconcile actual current revision before acting.

Review job: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — screen-layout-trials.html #saved14
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved14). Historic evidence; reconcile actual current revision before acting.

Review job: The prerequisite for starting was difficult to read. Give the blocking message body text while preserving the job summary.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Review job: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../docs/research/screen-reviews/universal-large/job-review.md). Historic evidence; reconcile actual current revision before acting.

# Review job Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ae14b5dd3beb2554c2f3b497d210fdcf2007b6c13a6a713529284cd07537f616`). The empty selection and unknown state are readable. The readiness checklist continues below the scroll edge, where the historical marker touches the text. Compare the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `8f0ee18a2bec3daeac3c7e2ba367afb968fca5f2be6d56803bf82099e5618eb3` for universal-large. The empty file status and Print and Machining readiness checks are visible beside the sidebar. Laser readiness starts at the lower scroll edge above the fixed footer. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `2fe38bb5d4c63f8107d26f187fdd1e08d30d79f8b543c8cc7d44fa62a8656fdf` for universal-large. The empty file card fits, but the reported state is rendered as “unknow” in the historical compact frame. The readiness explanation continues below the scroll edge. Back and Stop are visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
