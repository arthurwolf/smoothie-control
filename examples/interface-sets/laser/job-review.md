# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `laser-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b7c23dca1e380fd3cbcfec09513a3ca25220794e9b8fb8991b54158664fb4d9b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Check the selected file and machine readiness before starting the job.

- Root kind: `container`.
- Component/node kinds in current source: `text` (82), `button` (72), `container` (70), `navigate` (48), `back` (24), `machine_request` (16), `job_start` (8), `refresh_status` (8), `status_led` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Review job`, `Choose file`, `No file selected`, `Reported job state`, `File selected · verify setup.`, `Laser readiness`, `Controller readings`, `Door open`, `Reported door · Unavailable`, `Work system · Unavailable`, `Material · Enclosure · Focus / origin`, `Enclosure / material`, `Focus / origin`, `Choose another file`, `Current job`, `Refresh`.
- Addressable binding references (sample): `(screen.start_path ?? "") != "" ? text(screen.start_path) : "Review job"`, `(machine.door ?? "") == "open"`, `concat("Reported door · ", text(machine.door ?? "No reading"))`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Laser workflow > [Files] Files > [Review] Review job
- Laser workflow > [Job] Job > [Review before start] Review job
- Laser workflow > [Job] Job > [Laser monitor] Laser monitor > [Review before start] Review job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/file-browser.yaml`, `laser-material.yaml`, `laser-setup.yaml`, `job.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1158/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+39/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+8/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3518/−347).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+79/−250).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+8/−8).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+791/−529).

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

Catalogue case 123. The 800×480 and round review repeat No file selected, then show Laser readiness and Controller readings before the useful observations. On 256×144 the Review job heading itself appears vertically cut; the scroll cue below the reported state is a different issue. On 640×172 Start precedes the review content, while the right exit rail remains usable. The fixture has no file, not a valid start review. The decisive contract is the immutable captured path/context and its invalidation, not a checklist or decorative progress step. Proposal 1: empty_state · revise | review-choose-first-file / n7 / n11 | Use the centered component only where it improves the verified idle/no-file branch. Otherwise keep one compact Choose file action and one status fact. Preserve the two existing return_to branches exactly, retaining unknown/running and selection-change warnings. | empty_state centers its whole content with wide padding and a minimum 44px action. It may displace the first useful observation on round and bar as well as micro. Proposal 2: section · revise | n13–n17 | Keep a stable Review job title with measured line height. Put the full captured mono path in character-wrapped body text with no two-line truncation; show a different reported path separately. Use a noncollapsible Laser readiness section, gap small, rule false, with observed door/frame and corrective links, omitting redundant headings and preparation prose. | section with collapsible false does not provide an expandable filename, and hiding a consequential path behind disclosure is undesirable. The title's one-line height needs explicit repair. Proposal 3: key_value · accept | n9/n10 / n15 / n16 | Use inline Reported job, Door and Work system pairs, with explicit missing/stale values, existing job-state mapping and validated integral work index. Use stacked layout only where measured text requires it. | Compact facts replace redundant labels without inventing readiness. Proposal 4: status_led · accept | n15_door_light | Bind on to the open predicate, visible only for known open/closed observations. Use a meaningful accessible label and warning tone; leave the explicit no-reading text visible otherwise. | Corrects the apparent prop mismatch without treating a lamp as a protective function. Proposal 5: menu_link · accept | n18 / n19 / n21 | Use normal navigation links with existing push actions. Rename Enclosure / material to Enclosure status to match laser-material.yaml; retain Focus / origin and Current job. Keep compact labeled buttons when necessary for full caption fit. | Clarifies which issues can actually be reviewed and avoids promising material configuration. Proposal 6: alert · revise | n11 / n13 status variants | Use a compact persistent blocker and a separate concise Start delivery line. Show changed selection/context, absent authorization when reported, missing capability and non-Idle accurately; distinguish sending, not sent, uncertain, acknowledged and actual starting/running. Use short wrapping equivalents on 144p. | A separate 36px warning for every missing prerequisite can crowd Start and the viewport. The current n11 precedence can hide delivery and context change. Proposal 7: slide_to_confirm · revise | review-start | Retain an accessible deliberate final Start path. Trial a slide only where a separate Cancel and Start are fully operable; explicitly disarm on exit, detour, file/context change or recovery. Recheck the complete existing predicate and captured path equality at final confirmation, including normalized session path, context, unchanged flag, Idle, selected, capability and delivery exclusions. Preserve host authorization and interlocks. | The existing explicit review already protects execution. slide_to_confirm retains armed state on disable and has no timeout event; physical adjustment paths are not established for every host. Proposal 8: scroll_area · accept | review-choose-first-file–n22 | Use one continuously scrolling body for full path, facts and correction links; keep urgent status, Start and exits fixed. On the bar retain rail width and put review context before the reserved Start action. Show a trailing affordance clear of text. | Makes the clipped readiness information reachable without shrinking labels or adding pages. Checks/uncertainties: Test new_list push with file_mode=pick and file_list Back from both chooser actions. Check near-identical paths, changed job, session/epoch invalidation, return from setup and no silent recapture. | Verify door open/closed/unknown and integral frame mapping without treating observations as completed human checks. Check pending Refresh and Start outcomes independently. | Check all four sizes, title bounds, continuous reading and focus through Refresh, physical alternatives and touch cancellation. Only final valid activation sends one job_start with screen.start_path. | No selected-file or enabled Start view is supplied. Correlated denial, door freshness and host interlocks are not proven. Historical checkbox, wizard and stepper proposals cannot certify readiness.

### Historical comparison or proposal — component-adoption-gallery.html #door-review
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#door-review). Historic evidence; reconcile actual current revision before acting.

Check the reported door state before starting: Earlier version. The screen source has changed since this capture. The door observation stands out beside the work system and readiness checks. Start stays disabled for a file selected elsewhere. The paired renders preserve the original command targets. Alarm test 206 checks open, closed and unknown states. The lamp reports an input and has no interlock function.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/job-review.yaml 6 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/job-review.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/job-review.yaml 8 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/job-review.yaml 5 6.9 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-21
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-21). Historic evidence; reconcile actual current revision before acting.

Review job: Review puts the selected file and delivery status above the process checks, with Start in the footer. Laser checks include controller-reported enclosure and work-system information where available. Session transcript line 25002. Job review keeps Start in the footer and shows the selected file and delivery status above the process checks. Relevant checks include the reported tool, work coordinate system index and enclosure door state. Before route examples/interface-sets/laser/job-review.yaml · source SHA-256 d3d13e6e846bf623fde24419a2e8ea62397b07af95fefe3fa6c89af5d3c8399d After route examples/interface-sets/laser/job-review.yaml · source SHA-256 e2c78291bb787e66084290f6a084f7fc53d584d3ca45cdf3390ebf04726cb9da Selected rendered-source diff

### Historical comparison or proposal — research-screen-comparisons.html #comparison-5
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-5). Historic evidence; reconcile actual current revision before acting.

Review job: When a connected controller has no selected file, Choose file takes priority and the short layout puts the missing-file status beside it. Session transcript line 71494. Review job puts Choose file first when a connected controller has no file selected and shows the missing-file status beside it on short, wide displays. Before route examples/interface-sets/laser/job-review.yaml · source SHA-256 d3d13e6e846bf623fde24419a2e8ea62397b07af95fefe3fa6c89af5d3c8399d After route examples/interface-sets/laser/job-review.yaml · source SHA-256 e2c78291bb787e66084290f6a084f7fc53d584d3ca45cdf3390ebf04726cb9da Selected rendered-source diff

### Historical comparison or proposal — panel-design-study.html #s3
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s3). Historic evidence; reconcile actual current revision before acting.

Review job: A checked document identifies the review step. The previous play symbol could suggest that opening the page would start the job.

### Historical comparison or proposal — astra-screen-design.html #job-review-4-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#job-review-4-7). Historic evidence; reconcile actual current revision before acting.

One glance from filename to state: Now fully in view — Controller readings, Reported door · Unavailable Job review should make the reported file, its state and the reason Start is disabled immediately legible, with Back always readable. On wide panels and short landscape bars, put the filename and reported state in one balanced row, giving the filename the flexible space. On 144-pixel displays, reclaim vertical space inside the summary and readiness cards without shrinking controls. On narrow portrait displays, give the state its own line so the label no longer breaks awkwardly beside the value. Use the already legible compact footer typography on both Universal round-capable defaults, where Back and Start visibly split across lines. Keep the existing specialized round footers and unpictured miniature round layouts unchanged. Bring Progress and its value together in the large navigation rail. The horizontal summaries trade some filename width for earlier access to readiness controls, so verify long filenames, unavailable states, conditional file selection and focus reveal. The large panel also shows Idle beside a reported paused job, which needs an observation and refresh consistency check. Request companion destination frames to check rail stability, populated device and alarm fixtures, and a Universal Large size-policy check against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum. Unpictured sizes and states remain unverified.

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../docs/research/screen-reviews/laser/job-review.md). Historic evidence; reconcile actual current revision before acting.

# Job review Source is `examples/interface-sets/laser/job-review.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `70b43d38cb38befacc651d98d6ed8479cafc3537d30645fb36d0f405b5d2ebed`). The empty file and Laser readiness cards fit. The material inspection guidance continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Laser browser replay JPEG SHA-256 `4ce87216518f35f7a3fc41350aae5a6cc4848585b868fb59be8e7b2ece551011`. Historical job state reads ‘unknow’; see the matched browser text-width repair in the review records. The readiness card starts below the selection summary. Historical desktop Laser browser replay JPEG SHA-256 `6ddf026782b9183fee4b36e36801423f3a2f7f9b23fe4a358cd0078672965607`. Selection and readiness cards, checklist, Start and both navigation links fit. The [current shared review replay](../research-led-pilot.md) checked selected, changed, starting, running, unknown, missing-capability and disconnected states at all twenty catalogue presets with the matching engine. The missing-capability caption now explains why Start is disabled. Start request dispatch was simulated, with Back restoring the test entry. At 360×360 round, 256×144 and 640×172, button focus opened both Enclosure / material and Focus / origin. Back restored the focused link and the reviewed path. Opening either link emitted no machine request. Live controller denial and scrolled browser frames remain open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R14 astra-122-5: isolated comparison
Rename the existing link to match the destination; no action, icon or guard changes. 3/3 matching static pairs. No file selected; target Enclosure / material is below the visible scroll fold. No change is demonstrated; test a scrolled/selected-file fixture. Target link is hidden below the visible scroll fold; unchanged. This capture cannot assess its fit. The link is below the fold even at this size. Same disabled Start and no-file state; no visible proof of the renamed link. No production change or workflow approval. Baseline `b7c23dca1e380fd3cbcfec09513a3ca25220794e9b8fb8991b54158664fb4d9b`; draft `2409692cd7f7bb34fc13aaec88f66b1f6c3eccade8d70fa1f0057af532c28c5b`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r14-astra-122-5).

### 2026-12-25 R29 astra-122-6: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 3/3 matching static pairs. Blocker still fully visible with higher contrast, compact strip exposes more setup text. Start still disabled; source filename truncated. Blocker visible in compact strip, readiness gains controller heading; no delivery state. Blocker separated by subtle neutral background, no new meaningful warning hierarchy. Original body text already fits. No production change or workflow approval. Baseline `b7c23dca1e380fd3cbcfec09513a3ca25220794e9b8fb8991b54158664fb4d9b`; draft `9ee4fd274f411e41f768dd81b4dd0a61d902f07b3e559919f329092f1cd2496a`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-122-6).
