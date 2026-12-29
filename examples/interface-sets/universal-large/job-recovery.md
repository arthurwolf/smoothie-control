# Job recovery — screen design history

**Source:** [job-recovery.yaml](job-recovery.yaml) · ID `universal-large-job-recovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f5a2f1b17edf4cca9e860f9199a2461a8bc7b9817ac197b31911900379649992` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows what is known about an interrupted or failed job and links to connection, alarms and the active job.

- Root kind: `container`.
- Component/node kinds in current source: `button` (18), `container` (18), `navigate` (12), `text` (9), `back` (6), `icon` (3), `machine_request` (3), `refresh_status` (3).
- Current visible labels from authored roots (sample, not a render): `Job recovery`, `Job state unavailable`, `Job path unavailable`, `Connection`, `Refresh`, `Refresh status`, `Alarms`, `Job`, `parameters.return_to == "job" ? "Return to job" : "Job"`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.job.path ?? "") == "" ? "Job path unavailable" : concat("Last reported: ", machine.job.path)`, `parameters.return_to == "job" ? "Return to job" : "Job"`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Job recovery] Job recovery
- Universal workspace > [Job] Job > [Turning monitor] Turning monitor > [Job recovery] Job recovery
- Universal workspace > [Job] Job > [Drawing monitor] Drawing monitor > [Job recovery] Job recovery

Outgoing authored navigation targets (sample): `connection.yaml`, `alarms.yaml`, `job.yaml`, `stop.yaml`.

Direct incoming source references (7, not a reachability claim): [job-center.md](job-center.md), [job.md](job.md), [run-cnc.md](run-cnc.md), [run-laser.md](run-laser.md), [run-lathe.md](run-lathe.md), [run-plotter.md](run-plotter.md), [run-printer.md](run-printer.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1103/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2101/−595).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+45/−1867).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+88/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+68/−21).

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

Catalogue case 315. The 800×480 idle Job recovery view clearly names the task and distinguishes No active job from Job path unavailable. Its 2×2 controls are roomy, although Job is left-aligned while the others are centered. The circle retains all four actions with tighter labels. At 640×172 and 256×144 no corrective action is initially visible. The current n6 gives refresh delivery precedence over every reported state, causing an otherwise useful playback observation to disappear during a failed refresh. This screen is diagnostic navigation plus a status query, not a restart workflow. Proposal 1: label · revise | n6 | Keep a prominent wrapping primitive status text, or a measured foreground label where the expanded text fits. Bind to machine.job.state independently of refresh delivery. Preserve existing mappings and explicitly handle failed, starting, pause_requested, resume_requested and cancelling using the same wording as the Job screen. Use unconfirmed wording when the status is missing or demonstrably stale. | A label has a 120-character text limit and lacks wrapping or text-alignment props of its own. The state names must match actual job enum values, not guessed synonyms or a generic failure status. Proposal 2: alert · accept | n6 / n10 | Move refresh delivery into a separate small nonclosable warning for not_sent or uncertain. Keep Checking on the disabled pending Refresh button and expose Refresh again after an outcome. Do not substitute an acknowledgement for new controller status. | Retains the last known job observation and the corrective action simultaneously. Proposal 3: stack · accept | n9 / n10 / n12 / n13 | Keep equal-grow paired actions with measured minima and center Job/Return to job with its icon. On short bars arrange state plus Refresh in the first row and the remaining routes below; keep the last-reported path readable and conditional return_to logic intact. | Brings the useful query into view without turning Alarms or Job into commands. Proposal 4: scroll_area · accept | n7 | Place the character-wrapped full last-reported path and overflow actions in one vertical viewport with external Back/Home/Stop. Minimize compact heading height while retaining Job recovery and its symbol. | Makes long paths readable by non-touch operators and retains the first correction. Checks/uncertainties: Test no timestamp, idle with a last path, selected, running, paused, suspended, failed, complete and transitional states. A path alone must never imply resumability. | Inspect exactly one refresh_status per explicit activation, pending lockout, not_sent, uncertain and acknowledgment without a newer reading. Keep Connection and Alarms navigation distinct from recovery policy. | Verify return_to=job performs one Back and return_to=dashboard pushes job.yaml. Preserve ordinary Back to the actual monitor or caller independently. | Check full mono character-wrapped paths with similar long suffixes, round Return to job fit, touch and non-touch reading traversal, resize with restored focus, and larger workspace/fallback eligibility. | Only the dashboard/no-job case is rendered. The age of job-state observations and acknowledged refresh semantics cannot be inferred from the supplied data. No event history supports a timeline or recovery progress graphic.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/job-recovery.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/job-recovery.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/job-recovery.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/job-recovery.yaml 2 10.0 x 5.3

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../docs/research/screen-reviews/universal-large/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

# universal-large job recovery ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning and first inspection instruction fit. The initial down marker indicates additional content. Later cards still require a scroll check. No machine action was exercised. JPEG SHA-256 `b7ab342177a37bb8c87f0f889736cedf3986f0712b84665eaca228f653e28b46`. ## Round browser consequence copy 360×360 round viewport. The heading is truncated to “After an…”. The complete warning and inspection instructions remain legible. The down marker indicates more content, and a small key hint from the final link is visible before its caption. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `ae545ae9da51a3c36f61acd4d00908acb18ae0c1d2be6fea8476617f8609ee9b`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning, inspection instruction and Open relevant controls are visible simultaneously. The status sidebar and main content remain distinct. No machine action was exercised. JPEG SHA-256 `2055208d394c8dace30de687a270dfc22c76ff3bb88eb441bce25bf40554aac8`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
