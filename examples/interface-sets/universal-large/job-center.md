# Job workflow — screen design history

**Source:** [job-center.yaml](job-center.yaml) · ID `universal-large-job-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9eaa5be6f5d1023ae40deded84c9ca55754e1c2bf867810f513945cc95116b75` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for the job lifecycle (files, review, running job, cancel, recovery).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (26), `container` (24), `button` (21), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Job workflow`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Choose file`, `Choose file and return`, `Review job`, `Current job`, `Review cancellation`, `Job recovery`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `jobs.yaml`, `job-review.yaml`, `cancel-confirm.yaml`, `job-recovery.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1215/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2152/−463).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+67/−1841).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+124/−74).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+126/−54).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 314. The 800×480 idle Job workflow has three large centered rows: Choose file, Current job and Job recovery. The 360 version fits all three but Recovery has noticeably smaller text, consistent with a pinned compact variant. At 640×172 only Choose file is fully visible; the 256×144 view shows generic metadata instead. Review job and Review cancellation are conditional navigation alternatives, not stages the operator has already completed. A wizard, stepper or progress_steps control would imply a sequence and unsupported completion evidence. Proposal 1: stack · accept | n22–n26 / n7 / n10 | Use a centered, stretch-aligned column with equal grow among visible buttons; on roomy short rectangles try two equal columns for four visible routes and a balanced final full-width action for three. Keep Review job conditional on selected plus nonempty path, Review cancellation on its exact current states. Remove inconsistent compact font pins only after page-wide fitting and preserving target minima. | Maintains the clear idle list and removes the unusually small Recovery caption without implying a rigid sequence. Proposal 2: key_value · accept | n9 / n12 | Show a compact inline Job pair bound to reported playback state when the full workspace rail is absent, separate from machine Idle. Use ordinary unknown wording. In the wide rail put Progress and its validated percentage on one line while retaining the guarded bar. | Explains why Review or cancellation appears without relying on a hidden state change. Proposal 3: scroll_area · revise | Choose file | Use one labeled vertical fill scroll_area for genuine overflow, with nonshrinking rows and fade false when the existing continuation cue is visible. Retain the fitting wide and round columns. In a retained short layout use paired rows only with complete labels and preserve external Back/Home/Stop. Keep all five original navigation actions and their predicates. | A full-time scrolling content wrapper can interfere with the three existing growing peers. The default fade is not conditional on overflow and can obscure Job recovery. Checks/uncertainties: Check selected with and without a path; show Review job only for selected plus nonempty path. Show Review cancellation only for running, paused, suspended and pause_requested. Confirm starting, resume_requested, cancelling, failed and unknown do not acquire invented actions. | Inspect jobs.yaml file_mode=pick, job-review.yaml, job.yaml, cancel-confirm.yaml and job-recovery.yaml pushes. No direct start, cancel, resume or recovery request. | Exercise touch, wheel, keyboard, rotary, joystick and two-button traversal as conditional entries appear/disappear. Restore logical focus and scroll on Back and resize; ensure cancellation review does not become initial focus accidentally. | Compare full labels, matching icon sizes, rail progress validity and the supported family boundary above 800×600. | The active and selected layouts are not pictured. The originating Settings rail highlight may intentionally represent the library entry path; it should not be changed from this frame alone.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/job-center.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/job-center.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/job-center.yaml 11 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/job-center.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #job-center-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#job-center-2-1). Historic evidence; reconcile actual current revision before acting.

Five visible steps beside a compact job readout: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Make file selection, review, execution, cancellation and recovery visible together on the square display and the 800 × 480 split panel. Reduce list gaps just enough to expose recovery above the fixed Back and Stop controls. Let tall portrait lists fill their unused space and center the icon-label groups on broad tiles. On large layouts, put State and Progress beside their values while retaining a full-width filename and independently scrolling navigation. Keep the clean round and shortest landscape layouts intact. The unpictured compact rectangular variant gets a smaller row minimum to accommodate its 160-pixel lower bound. Verify inline readouts with long states and populated jobs, round-edge key hints, and navigation rail movement with companion frames. Unpictured roots and other resolutions remain visually unverified. Review Universal Large eligibility separately against the requested threshold above 800 × 600 and the current 600 × 400 generator minimum. Missing title symbols on portrait and round variants require structural changes outside this patch.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../docs/research/screen-reviews/universal-large/job-center.md). Historic evidence; reconcile actual current revision before acting.

# Job lifecycle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `461ef948f82ccbefe25ff59e2745097e72c20a83cdbb666c83e939a46b0b54b5`). The full header and three destinations fit. The next row just enters the scroller at the lower marker. See the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2b22dc6d04804f68d3615e235f562f1d2cd5e825850fe188d5689d5366324f9c` for universal-large. Idle and connected status and four section shortcuts appear in the sidebar. All six job links and the two fixed footer actions fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `b87cddbbe146d38e57539007189e1ae117203c23aee8339e0dc99ad304cb2b1b` for universal-large. The first four job links fit. Cancel is clipped at the lower scroll edge above the visible fixed Back and Stop actions. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
