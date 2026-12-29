# Files — screen design history

**Source:** [jobs.yaml](jobs.yaml) · ID `universal-large-jobs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `684b5695782e13b602d8f1781f6395a6b261b45cc0b06ee751402be8052081bf` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the job files on the controller SD card so you can pick one to review and run.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (84), `container` (44), `text` (43), `button` (39), `navigate` (20), `machine_request` (18), `job_list` (12), `menu_link` (8), `job_select` (6), `divider` (4), `icon` (4), `back` (3), `empty_state` (3), `list` (3), `search_input` (3), `text_input` (3), `toolbar` (3), `progress` (2).
- Current visible labels from authored roots (sample, not a render): `Files`, `parameters.file_mode == "pick" ? "Choose" : "Files"`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Refresh`, `Refresh files`, `Find`, `(screen.enter_path ?? false) ? "Close" : "Find"`, `Sort`.
- Addressable binding references (sample): `parameters.file_mode == "pick" ? "Choose" : "Files"`, `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(screen.enter_path ?? false) ? "Close" : "Find"`, `(screen.file_order ?? "Card") == "Card" ? "Sort" : (screen.file_order ?? "Card")`, `file_prefix`, `screen.manual_path ?? ""`, `concat("Starts with · ", machine.job_listing.prefix ?? "", " · ", text(machine.job_listing.count ?? 0), " matches")`, `screen.more_path ?? ""`.
- Current variant roots: 2 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`; `{"shape": "rect", "min_width": 760, "min_height": 400, "priority": 26}`.

Authored navigation examples:
- Universal workspace > [Files] Files
- Universal workspace > [Job] Job > [Choose file] Files
- Universal workspace > [Tasks] Print preparation > [Files] Files

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `job-review.yaml`, `file-actions.yaml`, `stop.yaml`.

Direct incoming source references (19, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [extensions.md](extensions.md), [health-center.md](health-center.md), [home.md](home.md), [job-center.md](job-center.md), [job-review.md](job-review.md), [job.md](job.md), [laser-preflight.md](laser-preflight.md), [laser-setup.md](laser-setup.md), [media.md](media.md), [milling-preflight.md](milling-preflight.md), [print-preflight.md](print-preflight.md), [run-cnc.md](run-cnc.md), [run-laser.md](run-laser.md), [run-lathe.md](run-lathe.md), [run-plotter.md](run-plotter.md), [run-printer.md](run-printer.md), [stock.md](stock.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+3527/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+656/−200).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+427/−2651).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3437/−757).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+65/−2805).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+113/−63).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1705/−1103).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: its own shell, then walk44 was started properly. - **OPEN:** tree b44 compiled 938, failed 4: "Unknown field path" in `shared/machine-v1/jobs/controller-files.yaml:80`, `shared/machine-v1/jobs/file-browser.yaml:53`, `universal-large/jobs.yaml:299`, `universal-small/jobs.yaml:80`. These 4 files are unchanged from live, so another agent is concurrently changing the contract/decoder (recently modified, not by me: `contracts/types/machine.yaml`, `contracts/schema/screen.schema.json`, `packages/contracts/src/machine.ts`, `packages/machine/src/{service,jobs}.ts`, `packages/machine/src/protoc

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

Catalogue case 318. The 800×480 and 360 examples show File commands unavailable, disabled Refresh and an apparently enabled Sort; no directory is populated. At 640×172 only the utility row is visible, and at 256×144 the generic rail displaces the browser. Source supports folder navigation, contextual file review, committed prefix search, exact path entry and separate manage/pick flows. The primitive list has dynamic file_rows, a 4096 window and 56 px equal rows; replacing it with data_table's twelve literal row identifiers, tree_view's twenty static nodes, or autocomplete's ten static suggestions would lose real browsing behavior. Proposal 1: toolbar · revise | job-list-actions / file_choose | Require a nonempty reviewed path and closed exact editor around the complete approved pick/manage selection predicate, with matching confirmed-selection suppression applied explicitly. Preserve existing selectability, context, job, capability and pending gates. Show sorting only when an underlying listing exists, including when a Recent filter is empty. Keep the original guarded Refresh, Find, Review and Current job routes. | The supplied file_choose expression has an ungrouped OR that can escape the path and editor conditions. The exact manage-mode selection policy is not demonstrated. Proposal 2: segmented_control · revise | file_sort | On a measured roomy root use four literal keys Card, Name, Size and Recent, initial Card, bind to a distinct screen key and bindings.value to screen.file_order ?? 'Card'. On change copy the chosen key to file_order, clear more_path and close enter_path. Keep the existing cycling control where the fixed, nonwrapping segments do not fit. | segmented_control.bind names a screen state key rather than a screen-prefixed expression. A local selection alone will not follow Refresh or search resetting the sort order. Proposal 3: search_input · accept | file_prefix | Keep the filled 120-character committed prefix field, leading label and edit affordance. Preserve explicit Find in folder on committed nonempty text only with job.list and no pending listing. Keep job_path as a separate maximum-128 adaptive exact entry with /sd/ normalization and epoch capture. | Avoids treating a partial prefix as a selected path or sacrificing exact entry. Proposal 4: empty_state · revise | n42 / n41 / file_recent_empty | Compute mutually exclusive short empty titles from the actual rendered rows, prefix, order, completion and delivery. Do not assert no matches while results remain partial. Keep the guarded toolbar remedies rather than duplicating them inside empty_state. | Empty folder, no matches, an incomplete result and a list delivery failure must not be merged. A component action cannot have its own bindable enabled prop. Proposal 5: alert · accept | file_path_line / n43 / n44 | Use small nonclosable alerts for selection delivery failures and partial or browse-only restrictions. Keep the current folder and full selected/reviewed paths separately readable. Preserve all original outcome distinctions and prevent stale reviewed paths from becoming selectable after epoch changes. | Makes a failed controller selection obvious without mistaking local focus for selection. Proposal 6: scroll_area · revise | controller_files | Retain the primitive full-height list and its current variant-specific visibility. Use one vertical scroll owner, preserving file_rows and full path keys. Restore focus and scroll by folder, query and path; verify change and submit cannot issue two folder queries. Retain external shell exits. | scroll_area does not supply per-folder restoration automatically; the two list variants also differ in whether details replace the list. Proposal 7: key_value · additional | n49 Size | Use a mono Size pair for validated formatted metadata, keeping No longer listed and Size unavailable distinct. Preserve full paths in character-wrapped mono text and use the existing formatter or verified raw byte source for decimal kB/MB. | Makes the reviewed file identifiable without treating a formatted detail string as a numeric byte count. Checks/uncertainties: Populate nested folders, duplicate basenames, long names, empty/partial results, Recent and maximum listings. Check row hit areas, full-text access and scroll restoration across sort and dismissal. | Test list-only, select-only, denied and active-job cases; exact path normalization, epoch capture, prefix Enter versus encoder commit and no unintended selections. | Inspect single folder job_list, job_select only on explicit selection, Review return_to=file_list, correct manage capture before file-actions.yaml and no direct job_start. | Verify touch, keyboard, wheel, joystick and buttons, changed controller context, recovery, responsive boundaries and eligible large roots. | No populated rows or file_rows formatter implementation is supplied. Right-side per-row action slots, replacement sort behavior and storage ownership cannot be assumed from the list excerpt.

### Historical comparison or proposal — component-adoption-gallery.html #workspace-folder-tools
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#workspace-folder-tools). Historic evidence; reconcile actual current revision before acting.

Keep folder actions distinct from file actions: Earlier version. The screen source has changed since this capture. Refresh, Find and Sort share a toolbar above the partial listing. File details and selection stay in the review pane. Simulation test 210 checks file selection, exact paths, prefix searches and the separate job review. The search comparison opens Find on both sides.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/jobs.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/jobs.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/jobs.yaml 10 0.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/jobs.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-46
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-46). Historic evidence; reconcile actual current revision before acting.

Files: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #jobs-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#jobs-3-1). Historic evidence; reconcile actual current revision before acting.

Give the filename the space back: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The immediate decision is whether the selected machine job is the intended file. Tighten the selected-job card and surrounding gaps so the filename stays prominent and the path action has more room above Back and Stop. On the shortest displays, reclaim card padding without shrinking text or touch targets. On narrow portrait displays, enlarge the filename, path field and footer using the available vertical space. On Universal Small, balance oversized actions against the cramped input and footer. Center the live state in the Universal Large sidebar. Keep the round layouts and landscape action rails intact. Persistent Path labeling, a pen icon, missing folder symbols, percentage placement and moving the connection explanation below the selection need changes outside the permitted fields. Verify long filenames, populated and partial lists, local-program visibility, focus reveal, unpictured roots and companion rail frames separately. Check Universal Large eligibility against the requested threshold above 800 × 600 rather than the generator minimum of 600 × 400.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Files: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../docs/research/screen-reviews/universal-large/jobs.md). Historic evidence; reconcile actual current revision before acting.

# Machine SD jobs Historical round browser first frame at 360×360 with the synthetic profile (JPEG `2b25502009582a790b6e24e01734bb2b981122c6ceaf97d6a9e3e306a53658a1`). The header ends at “Machine SD…”. The explanation distinguishes machine storage from panel storage and says selection does not start a job. Refresh is visibly disabled, and the listing status continues below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. The job path placeholder uses the [shared Machine SD path repair](../host/jobs-path-placeholder.md). ## Browser initial 1280×720 desktop The empty listing and selected-job states, path placeholder, review link and guidance all fit. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `04ae6e7fc57c369e00a3a43c5c1a5b6fe42a967c75c64a0d65d040bbf7243f5a`. ## Browser initial 256×144 compact The listing advisory and title fit. Refresh is dim, while Select highlighted file has a prominent accent fill despite no listed item in view. The path field continues below the initial scroll boundary. Back and Stop fit. Historical simulated fixture. No control was activated. [Current disconnected state check](../universal-small/jobs.md#rebuilt-empty-and-disconnected-state). JPEG SHA-256 `f6f2d47cc8a8ac4d7e32e0d4d921e7f3410f230b8672b5366710ef56060800d8`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R16 R16-S14 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 684b5695782e13b602d8f1781f6395a6b261b45cc0b06ee751402be8052081bf. R16-S14-F2: Entered read-only Files.; R16-S14-F3: Explicit root read confirmed exact entries.; R16-S14-F4: Find view and prefix field visible; action disabled before text.; R16-S14-F5: Actual keyboard displays typed item-59, visible Done below.; R16-S14-F6: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F7: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F8: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F9: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F10: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F11: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F12: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F13: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F14: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F15: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F16: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F17: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F18: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F19: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S14-F20: Blocked on the still-visible typed keyboard, not an actual failed search.. See docs/research/shift-notes.html#ref-R16-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S22 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 684b5695782e13b602d8f1781f6395a6b261b45cc0b06ee751402be8052081bf. R16-S22-F2: Root contains 60 entries; first group only visible.; R16-S22-F3: Exact 60-entry read confirmed.; R16-S22-F4: Find open with blank field.; R16-S22-F5: Full-screen keyboard displays item-59.; R16-S22-F6: Enter commits item-59.; R16-S22-F7: One match item-59.nc.; R16-S22-F8: Local details for item-59, disabled Select file.; R16-S22-F9: Return restores matched row.. See docs/research/shift-notes.html#ref-R16-S22, exact trace and actual capture. No production change or physical qualification.
