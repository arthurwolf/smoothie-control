# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `lathe-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `00b6503df869098464b16c23d157353a1c2b16825af963e777b6c3dba2470b4e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Check the selected file and machine readiness before starting the job.

- Root kind: `container`.
- Component/node kinds in current source: `text` (74), `button` (72), `container` (62), `navigate` (48), `back` (24), `machine_request` (16), `job_start` (8), `refresh_status` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Review job`, `Choose file`, `No file selected`, `Reported job state`, `File selected · verify setup.`, `Turning readiness`, `Reported tool · Unavailable`, `Work system · Unavailable`, `Workholding · Tool · Datum`, `Turning setup`, `Work system`, `Choose another file`, `Current job`, `Refresh`, `Refresh job status`, `Back`.
- Addressable binding references (sample): `(screen.start_path ?? "") != "" ? text(screen.start_path) : "Review job"`, `concat("Reported tool · ", (machine.tool.validity ?? "") == "known" ? text(machine.tool.value ?? "No reading") : "No reading")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Lathe operating modes > [Files] Files > [Review] Review job
- Lathe operating modes > [Job] Job > [Review before start] Review job
- Lathe operating modes > [Job] Job > [Turning monitor] Turning monitor > [Review before start] Review job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `turning.yaml`, `shared/machine-v1/motion/coordinate-systems.yaml`, `job.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1158/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+30/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+8/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3424/−372).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+79/−250).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+808/−493).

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

Catalogue case 156. The simulated idle/no-file view repeats No file selected on 800×480 and 360. Turning readiness is partly below the 800 scroll edge; on 256×144 the title itself appears vertically cut, and on the bar Start is at the top with readiness below the fold. Start is correctly distinct from choosing or reviewing a file. This task needs the exact captured path, reported selection, machine readiness and request outcome, not a new sequence of checkboxes, a wizard or a progress_steps display suggesting validated physical setup. Proposal 1: empty_state · revise | review-choose-first-file / n7 / n11 | Use the centered small empty_state only where the confirmed idle/no-path branch fits, action_text Choose file and events.action preserving both return_to conditions. On micro retain the existing button and one compact no-file line. Do not suppress changed-context or delivery feedback even if the paths subsequently empty. | empty_state brings wide padding and a minimum 44 px action. Its static action_text is suitable, but replacing the current compact chooser everywhere could consume the entire micro body. Proposal 2: key_value · revise | n9–n10, n15, n16 | Use independent Reported job, Reported tool and Work system pairs where bound values fit, preserving the full state mapping, tool validity and integral G-code conversion. Remove n17's checklist and the verify-setup advice; retain Turning setup and Work system as separate corrective pushes. Use wrapping text for longer tool IDs. | The proposed manual check conflicts with the current no-checklist rule. key_value only accepts a fixed label and an 80-character value. Proposal 3: panel · accept | Turning readiness / n18–n22 | On wide roots use two related plain panes for file identity/status and turning checks/actions. Keep the on-page task title Review job and put the captured name in the file pane rather than replacing the title. At 144p fix title height and inset before allocating the body. Keep the bar's exit rail fixed. | Shows both the reviewed file and immediate prerequisites without a large clipped readiness card. Proposal 4: scroll_area · accept | n7 and readiness content | Use one continuous reading viewport on narrow variants. Character-wrap the complete captured path, label a reported-only path separately and show both when selection changed. Keep the commitment and exits outside scrolling; remove the two-line limit from the full review text. | Allows verification of differing filename suffixes and physical access to setup actions. Proposal 5: alert · accept | n11 / n13 readiness feedback | Separate persistent changed-context, refusal and uncertain-delivery warnings from current machine/job state. Show pending and acknowledged as request states, not proof of running. Keep stale-context review blocked and provide the existing Choose another file or Current job route as appropriate. | Prevents a new state message from concealing unresolved Start delivery. Proposal 6: slide_to_confirm · revise | review-start | Preserve review-start and the entire existing context guard as baseline. If increased deliberateness is required, compare a separate explicit confirmation state with Cancel and unchanged guarded job_start on the reviewed screen.start_path. A slide trial requires verified non-touch completion, context/timeout invalidation and guard recheck at confirmation; do not remove the established accessible path. | A slide occupies at least 44 px and retains arming across disabled periods. It cannot alone supply a reliable physical alternative or capture freshness on this already constrained route. Checks/uncertainties: Exercise new_list push with file_mode pick and file_list Back, including reported-only files, /sd/ normalization, changed job state and different path suffixes. | Verify screen.start_context captures epoch, session, reported path/state and local path, start_changed stays blocking, and Idle, job.start and pending/uncertain/acknowledged locks remain intact. No automatic start after detours. | Test touch, wheel, encoder, joystick and buttons through full-path review and setup navigation, including 144p title bounds and fixed Stop. | Selected-job, delivery and changed-context renders are absent. The effective Start confirmation pipeline and host refusal vocabulary need separate evidence.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/job-review.yaml 6 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/job-review.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/job-review.yaml 8 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/job-review.yaml 5 6.9 x 3.7

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../docs/research/screen-reviews/lathe/job-review.md). Historic evidence; reconcile actual current revision before acting.

# Job review Source is `examples/interface-sets/lathe/job-review.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `03e725775ca2da08852fb21ec73ba09ae47d38621d14c434e372865bd58e928d`). The empty file and Turning readiness cards fit. The workholding inspection guidance continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `6c4b279f6eccb02a3d0f55dfe6a11586d16293cf9dca40bd1c9a3ec2e418993b`. The historical reported state clips the final letter of ‘unknown’. The turning readiness card begins below; see the shared browser text-width finding. Historical desktop Lathe browser replay JPEG SHA-256 `aaf7c8daa5c7ac7cb98134a27028794cddc8d3cd0bdf9274af3a8bbeb8838196`. File status, readiness checklist and job actions fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R29 astra-155-5: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 3/3 matching static pairs. Blocker fully visible, compact strip exposes part of Turning setup; filename remains truncated. Compact blocker strip makes room for reported tool; original larger label read better. Neutral strip separates blocker without changing its content. Existing readiness remains scrollable; original already clear. No production change or workflow approval. Baseline `00b6503df869098464b16c23d157353a1c2b16825af963e777b6c3dba2470b4e`; draft `3fa03bc00fc9480767933bdf8377c1e6608889c749b00510288b3998bc05bded`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-155-5).
