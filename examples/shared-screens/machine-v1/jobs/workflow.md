# Job workflow — screen design history

**Source:** [workflow.yaml](workflow.yaml) · ID `machine-v1-jobs-workflow` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `00b76aa694fe1b9006ebcbd35e52c1bf1e4215e2d5ecf97f30531280e5af980c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for the job lifecycle (files, review, running job, cancel, recovery).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (43), `back` (8), `text` (8), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Job workflow`, `Choose file`, `Choose file and return`, `Review job`, `Current job`, `Review cancellation`, `Job recovery`, `Back`, `Stop`, `Review cancel`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 27}`; `{"shape": "round", "max_width": 479, "min_height": 320, "max_height": 479, "priority": 28}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 30}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow
- Marlin: Info screen > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow

Outgoing authored navigation targets (sample): `jobs.yaml`, `job-review.yaml`, `job.yaml`, `shared/machine-v1/common/cancel-confirm.yaml`, `shared/machine-v1/jobs/recovery.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (6, not a reachability claim): [workspace-guide.md](../../../interface-sets/cnc/workspace-guide.md), [workspace-guide.md](../../../interface-sets/laser/workspace-guide.md), [workspace-guide.md](../../../interface-sets/lathe/workspace-guide.md), [workspace-guide.md](../../../interface-sets/plotter/workspace-guide.md), [workspace-guide.md](../../../interface-sets/universal/workspace-guide.md), [workspace-guide.md](../common/workspace-guide.md).

Shared body for 9 explicit aliases: [cnc/job-center.yaml](../../../interface-sets/cnc/job-center.md), [laser/job-center.yaml](../../../interface-sets/laser/job-center.md), [lathe/job-center.yaml](../../../interface-sets/lathe/job-center.md), [marlin/job-center.yaml](../../../interface-sets/marlin/job-center.md), [plotter/job-center.yaml](../../../interface-sets/plotter/job-center.md), [printer/job-center.yaml](../../../interface-sets/printer/job-center.md), [prusa/job-center.yaml](../../../interface-sets/prusa/job-center.md), [smoothie-glcd/job-center.yaml](../../../interface-sets/smoothie-glcd/job-center.md), [universal/job-center.yaml](../../../interface-sets/universal/job-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2286/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+72/−216).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+43/−43).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+61/−15).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+149/−127).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 69. Job workflow is a menu of independent destinations, not a linear procedure. In the idle 800×480 image Choose file is left-aligned while Current job and Job recovery are centered. At 360 three short rows leave a broad empty band; at 256×144 all three just fit. The 640×172 lower recovery tile is wider and visually heavier than the two upper choices. Review job and Review cancellation are conditional alternatives, never a pair of consecutive steps. The historical job-center file-table or SD-status treatments would confuse this hub with actual file browsing. Proposal 1: label · accept | Job workflow | Add a compact foreground summary for selected or active machine.job.state values, including paused, suspended and transitional states; use a neutral unreported message for missing evidence. Keep the idle layout concise. Do not derive readiness or recovery eligibility from the summary. | Explains changing choices without creating a false lifecycle stepper. Proposal 2: panel · accept | Choose file | Use a plain growing body with visible edge gaps. Give only visible routes equal proportional height within available space; center each icon-caption unit consistently on tall faces. Preserve direct file_mode:pick navigation, Current job and recovery destinations. | Uses round spare space and removes arbitrary left/center changes between comparable choices. Proposal 3: stack · accept | Review job / Review cancellation | On wide roots use equal growing row peers. When four choices appear, fit two ordered pairs; for three retain a balanced two-plus-one layout or three centered strips where measured labels fit better. Keep the mutual exclusion and original ordering of selected-file review versus cancellation review. Refit pinned fonts together. | Gives hidden-state actions enough width and prevents a misleading oversized recovery priority. Proposal 4: scroll_area · revise | Job recovery | Keep a growing, stretch-aligned layout for fitting routes. For overflow use one labeled vertical viewport with nonshrinking rows, fade:false when the existing continuation marker suffices, and a clear final-row inset if needed. Preserve Back/Home/Stop and restore the remaining nearest logical focus if a conditional entry disappears. | A permanent 20 px fade will materially cover 144p entries even at the end of the list. A scroll_area's natural-height content also does not expand three short round rows into spare space. Checks/uncertainties: Exercise idle, absent state, selected with and without a nonempty path, starting, running, pause_requested, paused, suspended, resume_requested, cancelling, failed and complete. Show Review job only for selected plus path; show cancellation review only for the four source-permitted states. | Check jobs.yaml with file_mode:pick, job-review.yaml, job.yaml, shared cancel-confirm and recovery pushes for each host. No cancellation, file selection or start request belongs on this screen. | Compare three/four-action arrangements at 800×480 and 640×172, the 360 lower chord and 144p overflow. Refit the pinned conditional captions with the longest translation and physical key gutters. | Traverse and return from all routes using touch, wheel, keyboard, encoder, joystick and buttons; inject state changes during scrolling and confirm no newly visible command activates. | Only idle CNC is rendered. The four-entry hierarchy, runtime action sizing, translations and effective return parameters of the local aliases are unverified.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-center.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Round layout has three readable actions and footer entirely inside circle. recommendation: Preserve the small prioritized action group; use spare area for concise context only if evidence warrants.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-center.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Round job workflow 3 large buttons plus footer are entirely visible. recommendation: Preserve this compact high-level workflow; add state context only when it is meaningful.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-center.yaml: 2.41-inch cnc/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-center.yaml: 2.41-inch laser/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-center.yaml: 2.41-inch lathe/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-center.yaml: 2.41-inch marlin/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-center.yaml: 2.41-inch plotter/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-center.yaml: 2.41-inch printer/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-center.yaml: 2.41-inch prusa/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-center.yaml: 2.41-inch smoothie-glcd/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-center.yaml: 2.41-inch universal/job-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-center.yaml: 1.85-inch round cnc/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-center.yaml: 1.85-inch round laser/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-center.yaml: 1.85-inch round lathe/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-center.yaml: 1.85-inch round marlin/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-center.yaml: 1.85-inch round plotter/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-center.yaml: 1.85-inch round printer/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-center.yaml: 1.85-inch round prusa/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-center.yaml: 1.85-inch round smoothie-glcd/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-center.yaml: 1.85-inch round universal/job-center.yaml 7 14.4 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-center.yaml: 3.49-inch bar, portrait cnc/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-center.yaml: 3.49-inch bar, portrait laser/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-center.yaml: 3.49-inch bar, portrait lathe/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-center.yaml: 3.49-inch bar, portrait marlin/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-center.yaml: 3.49-inch bar, portrait plotter/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-center.yaml: 3.49-inch bar, portrait printer/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-center.yaml: 3.49-inch bar, portrait prusa/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-center.yaml: 3.49-inch bar, portrait smoothie-glcd/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-center.yaml: 3.49-inch bar, portrait universal/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-10
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-10). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-center.yaml: Job workflow: The Job workflow menu labels Pause, Resume and Cancellation as guides. Compact versions prioritize the link to the next task. Session transcript line 46897. Job guidance puts the next screen link first on compact and round displays. The job workflow menu labels Pause, Resume and Cancellation links as guides. Before route examples/interface-sets/plotter/job-center.yaml · source SHA-256 05539569e1ea7a1499d2cd1ffe3a5789878f7347591bfea09d8faa58dfb0af1f After route examples/interface-sets/plotter/job-center.yaml · source SHA-256 d0792343b0752b43be09848300051c0b632eddb06ca524c39bfe85de5f5d2b99

### Historical comparison or proposal — panel-design-study.html #s2
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s2). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-center.yaml: Job workflow: A list symbol distinguishes this menu from the command to run a program. The destinations stay in their familiar order.

### Historical comparison or proposal — astra-screen-design.html #job-center-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#job-center-0-0). Historic evidence; reconcile actual current revision before acting.

Five visible steps beside a compact job readout: Now fully in view — Job recovery Make file selection, review, execution, cancellation and recovery visible together on the square display and the 800 × 480 split panel. Reduce list gaps just enough to expose recovery above the fixed Back and Stop controls. Let tall portrait lists fill their unused space and center the icon-label groups on broad tiles. On large layouts, put State and Progress beside their values while retaining a full-width filename and independently scrolling navigation. Keep the clean round and shortest landscape layouts intact. The unpictured compact rectangular variant gets a smaller row minimum to accommodate its 160-pixel lower bound. Verify inline readouts with long states and populated jobs, round-edge key hints, and navigation rail movement with companion frames. Unpictured roots and other resolutions remain visually unverified. Review Universal Large eligibility separately against the requested threshold above 800 × 600 and the current 600 × 400 generator minimum. Missing title symbols on portrait and round variants require structural changes outside this patch.

### Historical comparison or proposal — astra-screen-design.html #job-center-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#job-center-0-2). Historic evidence; reconcile actual current revision before acting.

Five visible steps beside a compact job readout: Review job · 166 × 60 → 166 × 113 px Make file selection, review, execution, cancellation and recovery visible together on the square display and the 800 × 480 split panel. Reduce list gaps just enough to expose recovery above the fixed Back and Stop controls. Let tall portrait lists fill their unused space and center the icon-label groups on broad tiles. On large layouts, put State and Progress beside their values while retaining a full-width filename and independently scrolling navigation. Keep the clean round and shortest landscape layouts intact. The unpictured compact rectangular variant gets a smaller row minimum to accommodate its 160-pixel lower bound. Verify inline readouts with long states and populated jobs, round-edge key hints, and navigation rail movement with companion frames. Unpictured roots and other resolutions remain visually unverified. Review Universal Large eligibility separately against the requested threshold above 800 × 600 and the current 600 × 400 generator minimum. Missing title symbols on portrait and round variants require structural changes outside this patch.

### Historical comparison or proposal — astra-screen-design.html #job-center-0-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#job-center-0-1). Historic evidence; reconcile actual current revision before acting.

Five visible steps beside a compact job readout: Layout changes · text align Make file selection, review, execution, cancellation and recovery visible together on the square display and the 800 × 480 split panel. Reduce list gaps just enough to expose recovery above the fixed Back and Stop controls. Let tall portrait lists fill their unused space and center the icon-label groups on broad tiles. On large layouts, put State and Progress beside their values while retaining a full-width filename and independently scrolling navigation. Keep the clean round and shortest landscape layouts intact. The unpictured compact rectangular variant gets a smaller row minimum to accommodate its 160-pixel lower bound. Verify inline readouts with long states and populated jobs, round-edge key hints, and navigation rail movement with companion frames. Unpictured roots and other resolutions remain visually unverified. Review Universal Large eligibility separately against the requested threshold above 800 × 600 and the current 600 × 400 generator minimum. Missing title symbols on portrait and round variants require structural changes outside this patch.

### Historical comparison or proposal — screen-layout-trials.html #saved24
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved24). Historic evidence; reconcile actual current revision before acting.

Job workflow: Similar symbols made the file, job and recovery destinations hard to separate. Strengthen their names without changing the order.

### Historical comparison or proposal — screen-layout-trials.html #saved24
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved24). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-center.yaml: Job workflow: Similar symbols made the file, job and recovery destinations hard to separate. Strengthen their names without changing the order.

### Historical comparison or proposal — shift-notes.html #iris-r7-screen-7134180a7abceff92a752d47
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r7-screen-7134180a7abceff92a752d47). Historic evidence; reconcile actual current revision before acting.

cnc · job-center.yaml: shared/machine-v1/jobs/workflow.yaml · synthetic-connected-idle-v1 Observed: Round layout has three readable actions and footer entirely inside circle. Recommendation: Preserve the small prioritized action group; use spare area for concise context only if evidence warrants.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-fdf6c5006217362dcb3c5fe1
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-fdf6c5006217362dcb3c5fe1). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-center.yaml: lathe/job-center.yaml: shared/machine-v1/jobs/workflow.yaml · synthetic-connected-idle-v1 Observed: Round job workflow 3 large buttons plus footer are entirely visible. Recommendation: Preserve this compact high-level workflow; add state context only when it is meaningful.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-fdf6c5006217362dcb3c5fe1
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-fdf6c5006217362dcb3c5fe1). Historic evidence; reconcile actual current revision before acting.

lathe/job-center.yaml: shared/machine-v1/jobs/workflow.yaml · synthetic-connected-idle-v1 Observed: Round job workflow 3 large buttons plus footer are entirely visible. Recommendation: Preserve this compact high-level workflow; add state context only when it is meaningful.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../../docs/research/screen-reviews/cnc/job-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/job-center.yaml: # CNC Job Center Reviewed the initial default-theme browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG. Round and landscape were checked in scaled previews. Exact hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). The compact marker touches Cancel and the round marker crosses Resume. Landscape shows the complete lifecycle navigation. See the [shared findings](../shared-causes.md) for the round heading and scroll marker. Alternate themes, scrolled, focused and native states remain open where applicable. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../../docs/research/screen-reviews/laser/job-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/job-center.yaml: # Job center The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `b9f7a7642a530af4c59e51acab34dd12240c985c62d405a4ce62847ba3b2f13b` | [Reviewed frame](../plotter/job-center.md) | Historical 720p browser replay JPEG SHA-256 `59c2b769f2ecb48bd7a102b333c08602408594940b10676b7202b6b1d4cebb86` for laser. The initial viewport is byte-identical to the frame documented in the [marlin job-center review](../marlin/job-center.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `691e19244bb94cb7448a2586ac35441ed37376e3f660c188043dab82e0d616d4`. Four lifecycle actions fit; Cancel begins at the scroll cue. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../../docs/research/screen-reviews/lathe/job-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/job-center.yaml: # Job center Source is `examples/interface-sets/lathe/job-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `77bb33d7a120203c5d2babce83f5cd844f4919fcecf7ed060a762dd1e5028ec3`). Choose and select, Ready to start and Pause fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `dd173a46ca95189fefacb8bbf4614945dff712642e622aef86fc880723c71395`. Four lifecycle destinations fit. Cancel starts at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `ac1447b2aac6503d175d90580175fbf44261e9906d26ae77a9ebb77ffeac1f67`. All six job lifecycle destinations fit. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../../docs/research/screen-reviews/marlin/job-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-center.yaml: # Job lifecycle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c844f18ec44fa51c2b7caa4c094ece5206eb1addac65385893c62d5519e1f889`). The full header and three destinations fit. The next row just enters the scroller at the lower marker. See the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/job-center.md#historical-desktop-job-and-motion-overview). No control was activated. JPEG SHA-256 `59c2b769f2ecb48bd7a102b333c08602408594940b10676b7202b6b1d4cebb86`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `f8aed528e5385e06a898c484dfee0ecba9b95d445c77f42db23503adf2c98c4d` for marlin. The first four job links fit. Cancel is clipped at the lower scroll edge above the visible fixed Back and Stop actions. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../../docs/research/screen-reviews/plotter/job-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/job-center.yaml: # Job lifecycle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b9f7a7642a530af4c59e51acab34dd12240c985c62d405a4ce62847ba3b2f13b`). The full header and three destinations fit. The next row just enters the scroller at the lower marker. See the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/job-center.md#historical-desktop-job-and-motion-overview). No control was activated. JPEG SHA-256 `59c2b769f2ecb48bd7a102b333c08602408594940b10676b7202b6b1d4cebb86`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `045e19ab00c3d0e5404a68d8534cf127abf0bd865a7e2a7644ef06ef1b765776` for plotter. The first four job links fit. Cancel is clipped at the lower scroll edge above the visible fixed Back and Stop actions. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../../docs/research/screen-reviews/printer/job-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/job-center.yaml: # Job center Source is `examples/interface-sets/printer/job-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `1e4dc47cf5a61ef086a102834170667a8c2a45d2b5a23f2cd48edeb6be1803b7`). Choose and select, Ready to start and Pause fit under the heading. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `c4a95b85a8b2c3cfd41c8a979db2bfe4f10334837cb29375629d2ff7ba75c45e`. Four lifecycle destinations fit. Cancel starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `14145b2613598c479d6d1e151de9c8fdcabc49ca7e24da2ead93c4b0981347ff`. All six lifecycle destinations fit. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../../docs/research/screen-reviews/prusa/job-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-center.yaml: # Job lifecycle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d2bb142c8e48e2944f1873509ce95cf48c3e3ef61f88d6b5e272279dae4c5691`). The full header and three destinations fit. The next row just enters the scroller at the lower marker. See the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/job-center.md#historical-desktop-job-and-motion-overview). No control was activated. JPEG SHA-256 `59c2b769f2ecb48bd7a102b333c08602408594940b10676b7202b6b1d4cebb86`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `6cc2be97261ca8473642573e071f9d6a0b32bfa51851c6afc8936581e5c75682` for prusa. The first four job links fit. Cancel is clipped at the lower scroll edge above the visible fixed Back and Stop actions. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../../docs/research/screen-reviews/smoothie-glcd/job-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-center.yaml: # Job lifecycle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `a44ba0d6956127505be578c6d26661a26ca916e01a5cba166a91eeb456444737`). The full header and three destinations fit. The next row just enters the scroller at the lower marker. See the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. Six lifecycle destinations are visible above the fixed footer. No control was activated. JPEG SHA-256 `59c2b769f2ecb48bd7a102b333c08602408594940b10676b7202b6b1d4cebb86`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e49e6023b2136e5b5b95a0b3d52d5257a04bd5dc7eaa10ba7214c2a6a9ce05de` for smoothie-glcd. The first four job links fit. Cancel is clipped at the lower scroll edge above the visible fixed Back and Stop actions. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../../docs/research/screen-reviews/universal/job-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/job-center.yaml: # Job center Source is `examples/interface-sets/universal/job-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `54182232f4a04731a85acb6d91b5fb5da15c0c44c1b385b25c869ba3c883ea25`). Choose and select, Ready to start and Pause fit under the heading. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `eb32ff8125fda6bb185715fdeeeb3a1cc10c81b5f4d6160c44a2972d41efe4b9`. Four lifecycle destinations fit. Cancel begins at the scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `14145b2613598c479d6d1e151de9c8fdcabc49ca7e24da2ead93c4b0981347ff`. All six lifecycle links fit. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R20 R20-S8 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 00b76aa694fe1b9006ebcbd35e52c1bf1e4215e2d5ecf97f30531280e5af980c. R20-S8-F5: Job workflow.; R20-S8-F11: Workflow.. See docs/research/shift-notes.html#ref-R20-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 00b76aa694fe1b9006ebcbd35e52c1bf1e4215e2d5ecf97f30531280e5af980c. R25-S13-F5: Workflow shows three idle options.; R25-S13-F6: Verified idle options and absence of conditional unavailable routes.. See docs/research/shift-notes.html#ref-R25-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S14 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 00b76aa694fe1b9006ebcbd35e52c1bf1e4215e2d5ecf97f30531280e5af980c. R25-S14-F4: Workflow lists three idle options.; R25-S14-F7: Back restores Job recovery.. See docs/research/shift-notes.html#ref-R25-S14, exact trace and actual capture. No production change or physical qualification.
