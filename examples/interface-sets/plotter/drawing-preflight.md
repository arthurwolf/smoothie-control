# Drawing preparation — screen design history

**Source:** [drawing-preflight.yaml](drawing-preflight.yaml) · ID `plotter-drawing-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a pen plotter job, covering media, pen, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (42), `text` (16), `back` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Drawing preparation`, `Machine type not detected`, `Detect machine`, `Media`, `Pen`, `Drawing origin`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Drawing`, `Drawing prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Plot workflow > [Prepare] Drawing preparation
- Plot workflow > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Drawing preparation
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine > [Preparation] Drawing preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `media-load.yaml`, `pen.yaml`, `shared/machine-v1/motion/coordinate-systems.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [home.md](home.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1038/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1582/−559).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+60/−190).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+152/−112).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+33/−20).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+353/−37).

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

Catalogue case 218. The 800×480 four-tile grid is a good reference: Media, Pen, Drawing origin and Choose file are large, distinct and centered. The 360 list retains all four actions, although Choose file has smaller lettering. The 256×144 grid also fits. On 640×172 the bottom-right Choose file group is visibly start-aligned relative to the other centered actions. This requires a localized alignment and fitting correction rather than a workflow redesign. Proposal 1: alert · accept | prepare-machine-unknown / prepare-detect | For nonready profile states combine the reason and Detect machine action in a nonclosable tonal alert wired to the existing discovery.yaml push. Differentiate loading and read failure when reported. Use a short small variant or retain the standalone labeled button if the alert action cannot fit on 144p. | Associates the remedy with the missing profile instead of using a fifth peer tile; preserves task access. Proposal 2: stack · accept | n6 / n7 / n8 / n9 | Use equal basis-zero, grow-one button peers in two rows on rectangles, center each icon-caption unit including n9 on the bar, and retain the round single-column layout. Refit all four labels together; preserve file_mode:pick and every push target. | Removes the conspicuous bar misalignment without changing the successful large grid or making file selection resemble Start. Checks/uncertainties: Retain the original ordered pushes to media-load.yaml, pen.yaml, shared coordinate-systems.yaml and controller-files.yaml with file_mode:pick. A press opens the task, not media movement, pen actuation, origin selection or drawing start. | Check the round two-line heading and lower exit chord; verify Drawing origin and Choose file under long translations, mirrored layout and key gutters. Refit the 21/26 px bar pins as one peer group if necessary. | For profile loading, error, unknown and ready, inspect the actual expanded alert action below its text. Use a separate large Detect machine button or one continuous body viewport if the alert compromises task reach on 144p. | Traverse by touch, keyboard, rotary, joystick and two buttons; restore focus from each destination and all three entry histories. Check that recovery remains system-owned. | Only the ready branch is pictured. Nonready remediation size, discovery alias behavior and physical hit areas need separate confirmation. The historical plotter checklist concept is superseded: there are no verified completion flags, ordered phases or media/pen telemetry here. A wizard, stepper, checkbox or progress_steps would imply unsupported readiness; tabs would hide independent routes. No additional library control improves the already balanced main grid.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/drawing-preflight.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/drawing-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/drawing-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s15
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s15). Historic evidence; reconcile actual current revision before acting.

Drawing preparation: Four short destinations fit as two balanced rows. The centred icon and caption stay together, and each target gets more height.

### Historical comparison or proposal — shift-notes.html #iris-screen-2f5287d2fdc98895ee388971
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-2f5287d2fdc98895ee388971). Historic evidence; reconcile actual current revision before acting.

Drawing preparation looks like a menu, not a preflight: drawing-preflight.yaml → drawing-preflight.yaml · synthetic-connected-idle-v1 · light Observed: 1024×600: media, pen, drawing origin and choose file are equal destinations but no completion/readiness status is visible. Since this is an entry menu rather than a checklist, do not mark steps required without verified semantics. Recommendation: For a draft, use progress_steps only to display observed task states and not assume a fixed order or missing values; show current selection or “not reported” beside each where available. Keep all existing routes. Component: progress_steps · candidate; evidence required. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-76763ff579b14c6446884a5e
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-76763ff579b14c6446884a5e). Historic evidence; reconcile actual current revision before acting.

Very narrow plotter preflight uses full-width stacked choices: drawing-preflight.yaml → drawing-preflight.yaml · synthetic-connected-idle-v1 Observed: At 172×640 each of Media/Pen/Drawing origin/Choose file is readable and distinct; all four fit. Footer stop label shortened, no status checklist claimed. Recommendation: Keep stacked layout, consider a compact source-backed selection summary only if the data exists; do not mark steps mandatory without evidence. Component: None needed. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-9f11afa9d619ce205f506d78
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r6-screen-9f11afa9d619ce205f506d78). Historic evidence; reconcile actual current revision before acting.

Round drawing preparation has useful visible steps, cramped footer: drawing-preflight.yaml → drawing-preflight.yaml · synthetic-connected-idle-v1 Observed: Media, Pen, Drawing origin, Choose file fit inside round boundary. Footer labels Back/Home/Stop almost touch; title wraps cleanly. Recommendation: Retain strong vertically stacked tasks; expand separation between footer actions and verify rotary/touch access before calling this usable on every round display. Component candidate: None. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — drawing-preflight.md
Source: [drawing-preflight.md](../../../docs/research/screen-reviews/plotter/drawing-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Drawing preflight Source is `examples/interface-sets/plotter/drawing-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `4aa53a31b3e5b040564be4638780bfdef9bd6ccd0e1eb488faff09257000b569`). The historical title truncates. Setup and Media fit. Pen begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `7c61dd82605713b2db39d061d46c740b78884c3fca17c86a9ea6c96e730f7d02` for plotter. The media alignment and drawing-origin guidance and first preparation card fit. Later steps start below the scroll cue. The historical heading repeats in the body. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `1e4328a2c94e78d0da16a53661d8e23c358b21897ced6a710f92ec17991b3243` for plotter. The alignment guidance, Media, Pen and Origin steps and four destination links fit. The historical title repeats. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B9
Actual synthetic static review at 1920×1080: Full desktop plotter preparation shows four equal oversized action tiles but no readiness/selection summary. The operator cannot see whether media, pen, origin or file is already ready at a glance. The stop and return footer remains readable. Investigate using actual progress_steps or status-bearing dashboard component with checked state bindings; no after rendered. See docs/research/shift-notes.html#ref-R12-B9.

### 2026-12-25 · R13 R13-S6 actual operator navigation
Read-only synthetic plotter, panel-portrait; staged YAML SHA-256 94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb. R13-S6-F2: Drawing preparation contains four large, evenly distributed controls.; R13-S6-F6: Back restores Media focus on preparation.. See docs/research/shift-notes.html#ref-R13-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R13 R13-S9 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb. R13-S9-F2: Drawing preparation fits Media, Pen, Drawing origin and Choose file.; R13-S9-F6: Back restores Pen focus in preparation.. See docs/research/shift-notes.html#ref-R13-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb. R19-S3-F2: Drawing preparation menu; drawing origin.. See docs/research/shift-notes.html#ref-R19-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S9 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb. R19-S9-F2: Drawing preparation.; R19-S9-F7: Drawing preparation.. See docs/research/shift-notes.html#ref-R19-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R24 astra-217-2: isolated comparison
Only existing presentation properties: alignment, icon stacking, text role and named font/icon pins. Exact ordered nodes, layouts, events, targets, arguments, bindings, guards, labels and other values unchanged. Not navigation or complete proposal qualification. 3/3 matching static pairs. Choose file now matches the other text and icon scale. Existing column/chord and exits preserved; modest fit-only improvement. Choose file moves toward the peer alignment, but the lower row still does not center both captions as cleanly as the upper row. Full captions visible; partial improvement. Choose file uses common text role and slightly larger icon; original already fit. No geometry or route improvement. No production change or workflow approval. Baseline `94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb`; draft `5af95b25d2e855a27a795e529b98b7ace65222efec9c213216fe6b72a7c555d3`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r24-astra-217-2).

### 2026-12-25 · R21 R21-S2 actual operator navigation
Synthetic read-only browser preview plotter, panel-landscape; staged YAML SHA-256 94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb. R21-S2-F2: Drawing preparation offers Media and Pen.; R21-S2-F8: Drawing preparation.. See docs/research/shift-notes.html#ref-R21-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S3 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb. R21-S3-F2: Drawing preparation.. See docs/research/shift-notes.html#ref-R21-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S8 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb. R21-S8-F2: Drawing preparation.; R21-S8-F5: Back to preparation.. See docs/research/shift-notes.html#ref-R21-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S13 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 94ad57eb8a08e2ae442129308ef79267ef0b68c716b971c246353a8d1a7ec0bb. R21-S13-F2: Drawing preparation long bar.; R21-S13-F5: Back to drawing preparation.. See docs/research/shift-notes.html#ref-R21-S13, exact trace and actual capture. No production change or physical qualification.
