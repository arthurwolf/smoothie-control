# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `printer-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `63388a763449524b703c05b54006f4f934e606f5da932327ac34a1eea0ef30c7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Check the selected file and machine readiness before starting the job.

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `container` (62), `text` (58), `navigate` (48), `back` (24), `machine_request` (16), `job_start` (8), `refresh_status` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Review job`, `Choose file`, `No file selected`, `Reported job state`, `File selected · verify setup.`, `Print readiness`, `Surface · Material · Heat`, `Thermal controls`, `Print monitor`, `Choose another file`, `Current job`, `Refresh`, `Refresh job status`, `Back`, `Start`, `Start selected job`.
- Addressable binding references (sample): `(screen.start_path ?? "") != "" ? text(screen.start_path) : "Review job"`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Printer dashboard > [Files] Files > [Review] Review job
- Printer dashboard > [Job] Job > [Review before start] Review job
- Printer dashboard > [Job] Job > [Print monitor] Print monitor > [Review before start] Review job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/file-browser.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `run-printer.yaml`, `job.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1161/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+39/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+8/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3233/−446).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+87/−258).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+728/−445).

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

Catalogue case 245. At 800×480 and 360 round, Choose file precedes two No file selected messages and a readiness checklist; the 256×144 title appears vertically cut and little beyond the empty selection fits. At 640×172 disabled Start occupies the first strip while Choose file is in the next row. The lower links may be legitimately offscreen. Both return_to branches and the captured start_context are essential. This is a selection/readiness decision, not a sequence of operator attestations. Proposal 1: empty_state · revise | review-choose-first-file/n7 | Use the centered empty state with action_text:Choose file and events.action carrying the original conditional pick push or back on fitting roots only. On micro/bar keep a full first-view button and one short idle/no-file line. Never suppress delivery, changed-selection or non-idle reports. | The small empty_state still adds wide padding, an 8 px gap and a minimum 44 px action, which can consume nearly the entire micro body. Proposal 2: key_value · accept | n9/n10 Reported job state | Use an inline Reported state pair with the complete existing state mapping; keep it separate from file and delivery status, shortening the label on micro and circle. | Removes the awkward round wrap and differentiates Idle from a successful selection. Proposal 3: stack · revise | n4/n7/n13/n15 | Keep Review job as the stable title, restore measured micro title height and use character-wrapped mono reviewed and differing reported paths. Remove procedural readiness text and redundant heading; retain actual readiness reasons, Thermal controls under its profile gate, monitor, file, job and Refresh routes. Preserve fixed Start and exits without letting them obscure the reviewed identity. | Surface · Material · Heat and verify setup are unsupported checklist/advice rather than observations. An ellipsized filename is insufficient for commitment. Proposal 4: scroll_area · accept | n7–n20 | Use one continuously scrolling review body with fixed exits and accessible reading/focus behavior. Keep the selected identity and reason visible at commitment; permit full path reading before activation. | Makes Thermal controls, Print monitor, Choose another file, Current job and Refresh usable without pages. Proposal 5: alert · accept | n11/n13 status binding | Separate request delivery feedback from observed job-state text so changed selection, waiting, not-sent, uncertain, acknowledged and running cannot mask one another. Use short nonclosable blocker messages and existing corrective routes; keep Refresh's delivery separate. | Prevents acknowledgment or an unrelated controller report from masquerading as successful Start. Proposal 6: stack · additional | review-start and selection context | Align the selected path summary, current blocker and Start in a compact vertical decision group, using the existing readable disabled button. Preserve the captured path and require equality to the reviewed controller path before dispatch. | Keeps the actual job identity in view rather than placing a consequential action above unrelated readiness copy. Checks/uncertainties: Test new_list push with file_mode:pick and file_list Back, no auto-start, selection return and every supporting detour including Refresh delivery. | Simulate Idle plus selected, normalized /sd/ session path, matching epoch/session/path/state/context, start_changed latch, capability and authorization. Verify one job_start with screen.start_path only; no repeat pending, uncertain or acknowledged. | Check long path suffixes, 256 title and pinned Start sizing, bar rail, round chord, full physical reading, touch scrolling and restored focus after resize. | Only the idle new_list view is pictured. Capture lifecycle, supported rejection codes and physical path reading remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/job-review.yaml 6 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/job-review.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/job-review.yaml 8 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/job-review.yaml 5 6.9 x 3.7

### Historical comparison or proposal — astra-screen-design.html #job-review-1-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#job-review-1-7). Historic evidence; reconcile actual current revision before acting.

One glance from filename to state: Now fully in view — Thermal controls Job review should make the reported file, its state and the reason Start is disabled immediately legible, with Back always readable. On wide panels and short landscape bars, put the filename and reported state in one balanced row, giving the filename the flexible space. On 144-pixel displays, reclaim vertical space inside the summary and readiness cards without shrinking controls. On narrow portrait displays, give the state its own line so the label no longer breaks awkwardly beside the value. Use the already legible compact footer typography on both Universal round-capable defaults, where Back and Start visibly split across lines. Keep the existing specialized round footers and unpictured miniature round layouts unchanged. Bring Progress and its value together in the large navigation rail. The horizontal summaries trade some filename width for earlier access to readiness controls, so verify long filenames, unavailable states, conditional file selection and focus reveal. The large panel also shows Idle beside a reported paused job, which needs an observation and refresh consistency check. Request companion destination frames to check rail stability, populated device and alarm fixtures, and a Universal Large size-policy check against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum. Unpictured sizes and states remain unverified.

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../docs/research/screen-reviews/printer/job-review.md). Historic evidence; reconcile actual current revision before acting.

# Job review Source is `examples/interface-sets/printer/job-review.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `363d7cb8d9b3a61e706e66fc4f79e92462c4da313a5f49c7b87aad0414fe25f9`). The empty-file and readiness cards fit. The first inspection step reaches the bottom of the scroll region. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `0866184d09f3290fa81ccec652a820eaa5ac2a73d617ce2e993b4bf4f651b5ad`. Historical reported state clips ‘unknown’. See the shared browser text-width repair. Historical desktop Printer browser replay JPEG SHA-256 `8b6cb7417aaedc4adde5f738b39f65afb3e7214da5a5d3c8c2bc213407a68dac`. The selection, readiness checklist and job actions fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R29 astra-244-5: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 3/3 matching static pairs. Compact brighter blocker exposes print monitor partly; original larger blocker text easier to read. Compact strip exposes more of print readiness; same reason and disabled Start. Neutral strip only; original legibility adequate. No separate unconfirmed/pending delivery evidence. No production change or workflow approval. Baseline `63388a763449524b703c05b54006f4f934e606f5da932327ac34a1eea0ef30c7`; draft `dd6782542206434593113d26b7260d06fcc7c2e98c09d43258231352d3ef04f7`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-244-5).
