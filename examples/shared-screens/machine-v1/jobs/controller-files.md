# Files — screen design history

**Source:** [controller-files.yaml](controller-files.yaml) · ID `machine-v1-jobs-controller-files` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the job files on the controller's SD card so you can pick one to review and run.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (196), `button` (91), `container` (75), `text` (71), `machine_request` (42), `job_list` (28), `navigate` (28), `job_select` (14), `icon` (8), `back` (7), `empty_state` (7), `list` (7), `search_input` (7), `text_input` (7), `toolbar` (4).
- Current visible labels from authored roots (sample, not a render): `Files`, `parameters.file_mode == "pick" ? "Choose" : "Files"`, `Refresh`, `Refresh files`, `Find`, `(screen.enter_path ?? false) ? "Close" : "Find"`, `Sort`, `Review`, `Review selected job`, `Folder actions`, `Current job`, `Filename starts with`, `Find in folder`, `Exact path`, `Controller file path`, `Use reviewed path`.
- Addressable binding references (sample): `parameters.file_mode == "pick" ? "Choose" : "Files"`, `(screen.enter_path ?? false) ? "Close" : "Find"`, `(screen.file_order ?? "Card") == "Card" ? "Sort" : (screen.file_order ?? "Card")`, `file_prefix`, `screen.manual_path ?? ""`, `concat("Starts with · ", machine.job_listing.prefix ?? "", " · ", text(machine.job_listing.count ?? 0), " matches")`, `screen.more_path ?? ""`.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 760, "min_height": 400, "priority": 26}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 27}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 29}`.

Authored navigation examples:
- Lathe: Lathe operating modes > [Files] Files
- Lathe: Lathe operating modes > [Job] Job > [Choose file] Files
- Lathe: Lathe operating modes > [Prepare] Turning preparation > [Files] Files

Outgoing authored navigation targets (sample): `job-review.yaml`, `job.yaml`, `file-actions.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (26, not a reachability claim): [home.md](../../../interface-sets/lathe/home.md), [job-review.md](../../../interface-sets/lathe/job-review.md), [job.md](../../../interface-sets/lathe/job.md), [turning-preflight.md](../../../interface-sets/lathe/turning-preflight.md), [main.md](../../../interface-sets/marlin/main.md), [drawing-preflight.md](../../../interface-sets/plotter/drawing-preflight.md), [home.md](../../../interface-sets/plotter/home.md), [job-review.md](../../../interface-sets/plotter/job-review.md), [job.md](../../../interface-sets/plotter/job.md), [media.md](../../../interface-sets/plotter/media.md), [home.md](../../../interface-sets/prusa/home.md), [main.md](../../../interface-sets/smoothie-glcd/main.md), [drawing-preflight.md](../../../interface-sets/universal/drawing-preflight.md), [home.md](../../../interface-sets/universal/home.md), [job-review.md](../../../interface-sets/universal/job-review.md), [job.md](../../../interface-sets/universal/job.md), [laser-preflight.md](../../../interface-sets/universal/laser-preflight.md), [laser-setup.md](../../../interface-sets/universal/laser-setup.md). Additional callers use the same source route.

Shared body for 6 explicit aliases: [lathe/jobs.yaml](../../../interface-sets/lathe/jobs.md), [marlin/jobs.yaml](../../../interface-sets/marlin/jobs.md), [plotter/jobs.yaml](../../../interface-sets/plotter/jobs.md), [prusa/jobs.yaml](../../../interface-sets/prusa/jobs.md), [smoothie-glcd/jobs.yaml](../../../interface-sets/smoothie-glcd/jobs.md), [universal/jobs.yaml](../../../interface-sets/universal/jobs.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3593/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+55/−149).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−34).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3390/−3486).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {'kind': 'button', 'text': 'Choose file', 'layout': {'shrink': 0, 'grow': 1, 'basis': 0, 'min_width': 0}, 'style': {'text_role': 'button', 'background': 'accent', 'foreground': 'on_accent', 'radius': 8}, 'events': {'activate': [{'kind': 'navigate', 'target': 'shared/machine-v1/jobs/controller-files.yaml', 'mode': 'push'}]}, 'id': 'n8', 'asset': 'shared/icons/folder.png', 'icon_stack': True}
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: expect(["shared/machine-v1/jobs/file-browser.yaml", "shared/machine-v1/jobs/controller-files.yaml"])
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type":"error","source":"shared/machine-v1/jobs/controller-files.yaml","target":"adaptive","path":"shared/machine-v1/jobs/controller-files.yaml","line":80,"column":19,"code":"unknown_field","message":"Unknown field path"}
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: utdated picture run walk43 on purpose (its "failed" notice was expected); the same command killed its own shell, then walk44 was started properly. - **OPEN:** tree b44 compiled 938, failed 4: "Unknown field path" in `shared/machine-v1/jobs/controller-files.yaml:80`, `shared/machine-v1/jobs/file-browser.yaml:53`, `universal-large/jobs.yaml:299`, `universal-small/jobs.yaml:80`. These 4 files are unchanged from live, so another agent is concurrently changing the contract/decoder (recently modified, not by me: `contracts/types/machine.yaml`, `contracts/schema/screen.schema.json`, `packages/contracts/src/mach
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type":"error","source":"shared/machine-v1/jobs/controller-files.yaml","target":"adaptive","path":"shared/machine-v1/jobs/controller-files.yaml","line":53,"column":10,"code":"unknown_field","message":"Unknown field path"}

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 158. All supplied manage-mode renders show File commands unavailable, disabled Refresh/Reload and an active Sort with nothing to order. The 800×480 white viewport is spacious; the 360 and 256×144 empty regions are already readable, and the bar keeps a useful right rail. These are not populated browser views. The primitive list has dynamic file_rows, 4096 window size and variant-specific 40/48/56 px row heights. data_table supports only 12 authored row keys, tree_view 20 static nodes at depth two, and listbox 16 static choices. None preserves this contract. The live prefix search and exact path entry are distinct tasks. Proposal 1: toolbar · accept | job-list-actions / n8 / file_find / file_sort | Keep the text toolbar; suppress order selection when there are no source entries and no order/filter to clear. Retain Refresh under job.list and nonpending guards, Find only for supported search/path tasks and manage-only Review/Current job. Preserve the compact strip's continuous horizontal overflow and labeled controls. | Removes a misleading active Sort from the pictured unavailable state while keeping recovery and valid actions accessible. Proposal 2: select · revise | file_sort | Trial Order on wide populated roots using literal Card/Name/Size/Recent keys, initial Card, a separate bind key and bindings.value from screen.file_order. On change copy the selected key into file_order, clear more_path and close enter_path without a request. Preserve Refresh/search resets. Keep the compact cycling button if a popup reduces usable list or physical access. | A small select adds a 32 px minimum field, label and popup. Its static options fit, but the component's default caret glyph and popup focus behavior need validation. Cycling also currently performs specific local resets. Proposal 3: empty_state · accept | n26 / n25 / file_recent_empty | Unify mutually exclusive empty branches: pending, denied/error, unsupported, path-only, complete empty, incomplete, prefix no matches and no recent records. Give no-match and no-recent cases a clear return to unfiltered Card order using the existing guarded listing or local state actions. Do not describe an incomplete list as empty. | Provides the correct next decision without contradictory empty messages or a useless sort control. Proposal 4: breadcrumbs · revise | file_path_line | Keep the complete current folder in wrapping mono text, separate from selected-program and delivery state. Defer ancestor navigation until authoritative parent paths and bounded trail updates exist; do not derive targets from abbreviated file_rows or assume a parent action. | breadcrumbs needs an authored trail of at most six segments and an actual writer for trail_key. No validated ancestor-path contract, parent route or session-safe trail producer is demonstrated. Proposal 5: alert · accept | file_path_line / n27 / n28 | Use a titleless nonclosable alert for selection failure or uncertain delivery with distinct reason and next action. Keep selection pending and the controller-reported selected file separate from the browsed path. Preserve browse-only and partial-list notices. Require a nonempty reviewed path and closed Find state around the entire file_choose visibility expression in every variant. | Prevents a long path obscuring failure and avoids a stray Select affordance without a reviewed file. Proposal 6: scroll_area · revise | controller_files / file_detail / job_path | Preserve the wide simultaneous list/detail layout where authored and a single scroll owner per pane; use mutually exclusive reading/form regions on compact roots. Retain list bindings, history, 120-character prefix and 128-character exact input. Format sizes only from verified numeric metadata; otherwise retain the supported detail text. Maintain a separate valid focus/scroll anchor when more_path clears. | One root keeps the list visible with more_path set, so list/detail are not universally exclusive. Raw byte metadata is not established by the supplied details string. Checks/uncertainties: Exercise all six families plus direct shared entry in both modes. Check unavailable, path-only, list-only, empty, filtered, incomplete, many rows, Recent and selection mismatches. | Verify change/submit cannot double-list a folder; preserve initial load and pending gates. File inspection must remain local, Select sends job_select once, Review pushes return_to=file_list, and Manage captures path/session before clearing detail. No start. | Test stable path keys, changed epoch, selection denial/timeout/unreadable/uncertain, long suffixes, keyboard commits, swipe/wheel and physical offscreen selection with Back restoration. | Populated rows, ancestor metadata, numeric file sizes and host keyboard support are not shown.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/jobs.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: File commands unavailable appears tiny halfway down a tall empty pane, with muted Refresh but enabled-looking Sort. recommendation: Move unavailable context near the action row and explain the command capability condition. Sort behavior still needs interactive verification.

### Historical comparison or proposal — component-adoption-gallery.html #folder-empty
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#folder-empty). Historic evidence; reconcile actual current revision before acting.

Tell an empty folder from a failed read: Earlier version. The screen source has changed since this capture. The centered message identifies a completed empty result. It changes for a pending request, denied access, timeout or unreadable response. Simulation test 210 checks file selection, exact paths, prefix searches and the separate job review. The search comparison opens Find on both sides.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/jobs.yaml: 3.49-inch bar, landscape lathe/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jobs.yaml: 3.49-inch bar, landscape marlin/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jobs.yaml: 3.49-inch bar, landscape plotter/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jobs.yaml: 3.49-inch bar, landscape prusa/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jobs.yaml: 3.49-inch bar, landscape smoothie-glcd/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jobs.yaml: 3.49-inch bar, landscape universal/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/jobs.yaml: 2.41-inch lathe/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jobs.yaml: 2.41-inch marlin/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jobs.yaml: 2.41-inch plotter/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jobs.yaml: 2.41-inch prusa/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jobs.yaml: 2.41-inch smoothie-glcd/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jobs.yaml: 2.41-inch universal/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/jobs.yaml: 1.85-inch round lathe/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jobs.yaml: 1.85-inch round marlin/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jobs.yaml: 1.85-inch round plotter/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jobs.yaml: 1.85-inch round prusa/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jobs.yaml: 1.85-inch round smoothie-glcd/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jobs.yaml: 1.85-inch round universal/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/jobs.yaml: 3.49-inch bar, portrait lathe/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jobs.yaml: 3.49-inch bar, portrait marlin/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jobs.yaml: 3.49-inch bar, portrait plotter/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jobs.yaml: 3.49-inch bar, portrait prusa/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jobs.yaml: 3.49-inch bar, portrait smoothie-glcd/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jobs.yaml: 3.49-inch bar, portrait universal/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #jobs-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#jobs-0-2). Historic evidence; reconcile actual current revision before acting.

Give the filename the space back: Stop · 80 × 28 → 80 × 40 px The immediate decision is whether the selected machine job is the intended file. Tighten the selected-job card and surrounding gaps so the filename stays prominent and the path action has more room above Back and Stop. On the shortest displays, reclaim card padding without shrinking text or touch targets. On narrow portrait displays, enlarge the filename, path field and footer using the available vertical space. On Universal Small, balance oversized actions against the cramped input and footer. Center the live state in the Universal Large sidebar. Keep the round layouts and landscape action rails intact. Persistent Path labeling, a pen icon, missing folder symbols, percentage placement and moving the connection explanation below the selection need changes outside the permitted fields. Verify long filenames, populated and partial lists, local-program visibility, focus reveal, unpictured roots and companion rail frames separately. Check Universal Large eligibility against the requested threshold above 800 × 600 rather than the generator minimum of 600 × 400.

### Historical comparison or proposal — shift-notes.html #iris-r7-screen-7eb11997171669c1f0643fb3
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r7-screen-7eb11997171669c1f0643fb3). Historic evidence; reconcile actual current revision before acting.

lathe · jobs.yaml: shared/machine-v1/jobs/controller-files.yaml · synthetic-connected-idle-v1 Observed: File commands unavailable appears tiny halfway down a tall empty pane, with muted Refresh but enabled-looking Sort. Recommendation: Move unavailable context near the action row and explain the command capability condition. Sort behavior still needs interactive verification.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Distinguish a missing listing from a result: Both disconnected screens say Unknown. Find replaces Enter path. Compare this with the one-entry listing above.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../../docs/research/screen-reviews/lathe/jobs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/jobs.yaml: # Jobs Source is `examples/interface-sets/lathe/jobs.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `44e4ef0e7ce14771490a384e4b2d7ea75040b01b52a6e27a2ff8ff16873ca569`). The historical title truncates. The two-SD explanation and disabled refresh control fit. The incomplete listing message continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `f8076c7cd5de5351d69ccb77a1001e4cc6ba6c0dfdc26c9ef80e34b7beefee4c`. The storage distinction and missing-list warning fit. Refresh is subdued and the selection action is visible. Historical desktop Lathe browser replay JPEG SHA-256 `27c53b5e5c72d715c84039316aee7395e8a64aa20e1f555ff424dafe0c6414a4`. Storage notice, listing status, path field and both selection choices fit. ## Current compact and round browser capture disposition The retained 256×144 and 360×360 round Chromium images and the authored source match the current connected-idle catalogue. Keep the connected-idle initial view with file commands unavailable. The reason is readable before the disabled refresh and path controls at both sizes. Back and Stop stay visible. The round view leaves path selection below the scroll boundary.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../../docs/research/screen-reviews/marlin/jobs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jobs.yaml: # Machine SD jobs Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0970f523a28690f90adee25a7cffc632aebd6b0b10c7f70c33380c02b22e559a`). The header ends at “Machine SD…”. The explanation distinguishes machine storage from panel storage and says selection does not start a job. Refresh is visibly disabled, and the listing status continues below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. The job path placeholder uses the [shared Machine SD path repair](../host/jobs-path-placeholder.md). ## Browser initial 256×144 compact This capture is byte-identical to the [inspected compact view](../universal-small/jobs.md#browser-initial-256144-compact). Historical simulated fixture. No control was activated. [Current disconnected state check](../universal-small/jobs.md#rebuilt-empty-and-disconnected-state). JPEG SHA-256 `5e64c4adbaa0c780b22023bf0fd06fc31cd84cddc91aab7df443e23a858b8337`. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/jobs.md#historical-desktop-job-and-motion-overview). No control was activated. JPEG SHA-256 `2c6c2aaf6bd1e671479933c0f601788ed8fc570543b10a79a42386d91dc9e525`.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../../docs/research/screen-reviews/plotter/jobs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jobs.yaml: # Machine SD jobs Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c4ddffff897c04f5a874bb12a085000719fe037cc3b4b7533744c77708b41cd1`). The header ends at “Machine SD…”. The explanation distinguishes machine storage from panel storage and says selection does not start a job. Refresh is visibly disabled, and the listing status continues below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. The job path placeholder uses the [shared Machine SD path repair](../host/jobs-path-placeholder.md). ## Browser initial 256×144 compact The retained JPEG is a 384×216 preview of the compact capture. The machine-storage guidance and the two-line incomplete-listing advisory fit above the fixed Back and Stop footer. Refresh looks disabled, while Select highlighted file stays visually prominent without a loaded listing. The scroll cue indicates additional controls below the fold. Historical synthetic fixture, initial position, no actions. See the [current disabled-state reproduction](../universal-small/jobs.md#rebuilt-empty-and-disconnected-state). JPEG SHA-256 `cee24c42f3aa5b78c0ed7481b90bb22155737dfe33a3abe7287584e8dbf84f5c`. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/jobs.md#historical-desktop-job-and-motion-overview). No control was activated. JPEG SHA-256 `2c6c2aaf6bd1e671479933c0f601788ed8fc570543b10a79a42386d91dc9e525`.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../../docs/research/screen-reviews/prusa/jobs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jobs.yaml: # Machine SD jobs Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3e484891cd3ff6e3a9fd8227d98100ccd773608719af3ed9bbfd7c1a78a108ff`). The header ends at “Machine SD…”. The explanation distinguishes machine storage from panel storage and says selection does not start a job. Refresh is visibly disabled, and the listing status continues below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. The job path placeholder uses the [shared Machine SD path repair](../host/jobs-path-placeholder.md). ## Browser initial 256×144 compact This capture is byte-identical to the [inspected compact view](../universal-large/jobs.md#browser-initial-256144-compact). Historical simulated fixture. No control was activated. [Current disconnected state check](../universal-small/jobs.md#rebuilt-empty-and-disconnected-state). JPEG SHA-256 `f6f2d47cc8a8ac4d7e32e0d4d921e7f3410f230b8672b5366710ef56060800d8`. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/jobs.md#historical-desktop-job-and-motion-overview). No control was activated. JPEG SHA-256 `2c6c2aaf6bd1e671479933c0f601788ed8fc570543b10a79a42386d91dc9e525`.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../../docs/research/screen-reviews/smoothie-glcd/jobs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jobs.yaml: # Machine SD jobs Historical round browser first frame at 360×360 with the synthetic profile (JPEG `2f88bdc08e3a8bf477a95e4cc09d5a980269c8f52fbbc13423315c66b8a7392f`). The header ends at “Machine SD…”. The explanation distinguishes machine storage from panel storage and says selection does not start a job. Refresh is visibly disabled, and the listing status continues below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. The job path placeholder uses the [shared Machine SD path repair](../host/jobs-path-placeholder.md). ## Browser initial 256×144 compact This historical synthetic-fixture capture is byte-identical to the [inspected Universal Large compact frame](../universal-large/jobs.md#browser-initial-256144-compact). No action was invoked. JPEG SHA-256 `f6f2d47cc8a8ac4d7e32e0d4d921e7f3410f230b8672b5366710ef56060800d8`. ## Historical desktop job and motion overview 1280×720 engine viewport, scaled preview, synthetic fixture. The advisory and path field fit. Both selection buttons stand out despite the empty listing. See the [shared disabled styling comparison](../universal-small/jobs.md#matched-disabled-selection-repair). No control was activated. JPEG SHA-256 `2c6c2aaf6bd1e671479933c0f601788ed8fc570543b10a79a42386d91dc9e525`.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../../docs/research/screen-reviews/universal/jobs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jobs.yaml: # Jobs Source is `examples/interface-sets/universal/jobs.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `e528e5d6e675f2032e79f6e262fc53b54960325b44700a145f02a6833a894a22`). The explanation distinguishing the machine and panel cards fits. Refresh is disabled and the incomplete-listing message continues below the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `90a5497a1046ac21c6477b3d67a82dba982cfa6557d0f0d100c785041b55d250`. The storage and missing-list guidance fit. The selection action begins at the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `bc5ea1a27c71951c611463a8aa40921db2ef1a865d8445cc16d8665d2ad829a2`. Unloaded listing status, path entry and selection actions fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R16 R16-S5 actual operator navigation
Read-only synthetic lathe, panel-portrait; staged YAML SHA-256 03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5. R16-S5-F2: Root Files displays seven rows and sizes, Read only.; R16-S5-F3: Matched explicit root response.; R16-S5-F4: Projects lists four entries plus Up; breadcrumb shows /sd/Projects/.; R16-S5-F5: Sub shows one file finish.nc and Up.; R16-S5-F6: Local detail displays exact /sd/Projects/Sub/finish.nc and 6.3 kB, Select file disabled.; R16-S5-F7: Back to files restores Sub listing.; R16-S5-F8: Up returns to Projects listing and exact entries.; R16-S5-F9: Up returns to /sd root and exact seven entries.. See docs/research/shift-notes.html#ref-R16-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S8 actual operator navigation
Read-only synthetic plotter, long-bar-portrait; staged YAML SHA-256 03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5. R16-S8-F2: Seven root rows visible.; R16-S8-F3: Same root confirmed by explicit read.; R16-S8-F4: No files in this folder, explicit Up at bottom.; R16-S8-F5: Up restores seven root entries.. See docs/research/shift-notes.html#ref-R16-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S9 actual operator navigation
Read-only synthetic plotter, 144p; staged YAML SHA-256 03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5. R16-S9-F2: Entered read-only Files.; R16-S9-F3: Explicit root read confirmed exact entries.; R16-S9-F4: Find view and prefix field visible; action disabled before text.; R16-S9-F5: Actual keyboard displays typed missing, visible Done below.; R16-S9-F6: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F7: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F8: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F9: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F10: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F11: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F12: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F13: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F14: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F15: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F16: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F17: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F18: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F19: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S9-F20: Blocked on the still-visible typed keyboard, not an actual failed search.. See docs/research/shift-notes.html#ref-R16-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S10 actual operator navigation
Read-only synthetic printer, small-panel; staged YAML SHA-256 03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5. R16-S10-F3: Root rows in card order.; R16-S10-F4: Explicit seven-entry root confirmed.; R16-S10-F5: Name shows Empty, Projects, alpha then notes.; R16-S10-F6: Size shows folders then zeta, part beta.; R16-S10-F7: Recent says No recent files here.; R16-S10-F8: Card order restores original rows.. See docs/research/shift-notes.html#ref-R16-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S11 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5. R16-S11-F2: Root shows 18 rows, shortened middle of long names.; R16-S11-F3: Explicit root list confirmed.; R16-S11-F4: Scrolled to entries 7–17.; R16-S11-F5: Full /sd/Part-17-outer-contour-finish-revision-09.nc and 217 B; disabled Select file.; R16-S11-F6: Return retains scroll position.. See docs/research/shift-notes.html#ref-R16-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S12 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5. R16-S12-F3: Files root with seven entries.; R16-S12-F4: Explicit root read.; R16-S12-F5: zeta.nc exact path, 9 kB and disabled Select.; R16-S12-F6: Return to file rows.; R16-S12-F7: Scrolled to alpha.nc.; R16-S12-F8: alpha.nc exact path, 100 B; disabled Select.; R16-S12-F9: Returned to list.; R16-S12-F10: Name reflects sorted labels at current scroll.; R16-S12-F11: Size shows zeta then part beta.; R16-S12-F12: Recent shows alpha then zeta.. See docs/research/shift-notes.html#ref-R16-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S18 actual operator navigation
Read-only synthetic printer, esp-square; staged YAML SHA-256 03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5. R16-S18-F2: Partial file list, one alpha.nc row.; R16-S18-F3: Explicit partial read returns one valid row.; R16-S18-F4: Exact /sd/alpha.nc, 100 B; Select file disabled.; R16-S18-F5: Return keeps partial warning.. See docs/research/shift-notes.html#ref-R16-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S20 actual operator navigation
Read-only synthetic plotter, 144p; staged YAML SHA-256 03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5. R16-S20-F2: One root row visible.; R16-S20-F3: Seven exact entries returned.; R16-S20-F4: Find opens with prefix field.; R16-S20-F5: Keyboard text missing; title visibly clipped as Edit va.; R16-S20-F6: Enter commits missing.; R16-S20-F7: Actual scroll reveals Find in folder.; R16-S20-F8: Zero matches; status wraps mid-word at 144p.; R16-S20-F9: Reload restores root.. See docs/research/shift-notes.html#ref-R16-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R19 astra-157-6: pin visible file-return action
First vertical design clipped small-screen filename; rejected. Final horizontal split uses compact File list at 144p, Back to files on long bar. Short path and size fit, long filename can wrap and needs reading scroll; return stays visible. Actual isolated read-only simulated UI tests, not hardware or full input/locale qualification. Baseline 03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5; draft 1b51763cefa7577c0c5b1ed777e321e79e82ed410205693795d669c5d5727736. [Paired evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r19-astra-157-6).

### 2026-12-29 · M189–M191 active-job browsing and denial confinement
12/12 actual native lathe/plotter paths return Home with Stop visible and no refusal. Active selection disabled before request; synthetic idle-to-active selection refusal intercepted in isolation only. Compact inspection lacks reason, tiny denial line clipped; isolated heading restores browse-only/denied visible in 8/8 compact cases with Select and Stop unchanged. Round Home Current job remains clipped; owner/pixel review open. [Evidence and exact proposal](../../../../docs/research/shift-notes-iris-20261224/M189-M191-ACTIVE-FILE-BROUSING-20261229.json). No source adoption.
