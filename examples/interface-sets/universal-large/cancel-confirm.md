# Cancel job? — screen design history

**Source:** [cancel-confirm.yaml](cancel-confirm.yaml) · ID `universal-large-cancel-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a82e59f9a62fb5822f44f16a4a98c95b640f11bb5f69d09a1e8df67f9e990e67` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before ending the running job. It should make clear which job is affected and offer an obvious way to keep it.

- Root kind: `container`.
- Component/node kinds in current source: `container` (15), `text` (15), `button` (12), `back` (6), `icon` (3), `job_cancel` (3), `machine_request` (3), `navigate` (3).
- Current visible labels from authored roots (sample, not a render): `Cancel job?`, `Job path unavailable`, `Job state unavailable`, `Job control not permitted`, `Keep job`, `Cancel job now`, `Ends the job.`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Cancel job…] Cancel job?
- Universal workspace > [Job] Job > [Turning monitor] Turning monitor > [Cancel…] Cancel job?
- Universal workspace > [Job] Job > [Drawing monitor] Drawing monitor > [Cancel…] Cancel job?

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (7, not a reachability claim): [job-center.md](job-center.md), [job.md](job.md), [run-cnc.md](run-cnc.md), [run-laser.md](run-laser.md), [run-lathe.md](run-lathe.md), [run-plotter.md](run-plotter.md), [run-printer.md](run-printer.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+939/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+44/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+16/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1989/−492).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+46/−1697).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+7/−4).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+188/−30).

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

Catalogue case 291. At 800×480 and on the 360 circle a No active job to cancel report is followed by large Keep job and disabled Cancel job now controls. On 640×172 the pair is partial and at 256×144 only the heading, message and exits are visible. These are not representative active confirmations or accepted Universal Large geometries. The current logic can let cancelling or cancel_changed hide a delivery outcome, and its broad inactive branch can misreport unknown as inactive. Preserve this as an explicit confirmation route, not an overlay or generic shortcut. Proposal 1: empty_state · accept | n7, dismiss-cancellation, n10 | When positively inactive with no cancellation delivery or changed context, center No active job to cancel and retain the fixed Back exit instead of huge redundant controls. Unknown state gets a separate waiting explanation. Never bypass an active confirmation. | Removes the misleading Keep job choice when there is nothing to keep. Proposal 2: alert · accept | n7, locked-job-cancel | Show nonclosable, condition-specific warnings for identity unverified, changed job, unsupported control and uncertain/not-sent delivery. Distinguish controller capability from host denial. Keep delivery visible independently of reported cancelling or changed context; after dispatch make the safe exit say Back rather than suggesting it can undo cancellation. | Prevents false confidence that a request succeeded or leaving reverses it. Proposal 3: stack · revise | n6, n11, dismiss-cancellation, n10 | Keep the capture/changed latch and full original final guard; additionally verify nonempty screen.cancel_path equals the reported reviewed path at dispatch. Keep exact allowed states running, paused, suspended or pause_requested. Show full reviewed identity, current state, consequence and independent delivery before two clearly separated choices; keep safe initial focus and ordinary Back behavior. After dispatch label the safe exit Back. | The existing context encodes a Boolean group of active states, not the exact state, and capture accepts resume_requested although final eligibility does not. A layout change cannot establish source identity merely from the caption. Proposal 4: scroll_area · accept | n6, n7 | Use a labeled continuous reading region for long paths and outcomes with character wrapping for unbroken paths. Keep decision controls outside where space permits; maintain a full target on compact layouts and fixed exits. | Allows reading the distinguishing filename suffix before confirming. Checks/uncertainties: Exercise Job, Turning monitor and Drawing monitor callers. Test inactive, selected, failed, unknown, starting, running, paused, suspended, pause_requested, resume_requested and cancelling, including state changes within the captured Boolean group. | Test absent actual path with reported_name or session choice, similar long paths, changed job, epoch/session mismatch, capability and authorization loss. Never promote an unverified name into screen.cancel_path. | Verify exactly one job_cancel with the captured path only on guarded confirmation. Preserve pending/uncertain/acknowledged suppression and not_sent distinction; subsequent idle must not hide unresolved delivery. Keep job, Back, Home and Stop navigation issue no cancellation. | Compare supported large rectangles around both 800×600 and 1024×600 boundaries before adapting small previews. Check full passive reading, touch, wheel, keyboard, encoder, joystick, button focus and recovery blocking. | No active job, correlated cancellation result, accepted family-size matrix or safe-focus trace is shown. A sheet would not supply confirmation semantics; slide/hold accessibility and state invalidation are not justified here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/cancel-confirm.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/cancel-confirm.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/cancel-confirm.yaml 2 10.0 x 5.3

### Historical comparison or proposal — panel-random-check.html #s22
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s22). Historic evidence; reconcile actual current revision before acting.

Cancel job: Identical · 0 pixels changed (0.00%) Keep job and the disabled cancellation action retain their positions and emphasis.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../docs/research/screen-reviews/universal-large/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

# Universal Large cancel confirm ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../lathe/cancel-confirm.md). SHA-256 `b6d1e67eb225bf16d5480b5922779042cffa09fe801344143f1f1323b467e539`. Alternate states and interactions need separate evidence. ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning wraps across two lines. The disabled cancel and return captions are legible. No machine action was exercised. JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. ## Round browser consequence copy 360×360 round viewport. Complete warning and both choices fit. The heading is truncated to “Cancel…”. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `b6d1e67eb225bf16d5480b5922779042cffa09fe801344143f1f1323b467e539`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The heading, full warning and both choices are visible. Cancel remains disabled in this state. The status sidebar and main content remain distinct. No machine action was exercised. JPEG SHA-256 `b8c63394afb05d18c2b5170799178aec66164088e137584031f914788b72db23`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
