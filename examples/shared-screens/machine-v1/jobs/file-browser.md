# Files — screen design history

**Source:** [file-browser.yaml](file-browser.yaml) · ID `machine-v1-jobs-file-browser` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Browse job files on the controller SD card (and local programs on a Raspberry Pi) and choose one to review.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (196), `button` (98), `container` (75), `text` (71), `machine_request` (42), `navigate` (35), `job_list` (28), `job_select` (14), `icon` (8), `back` (7), `empty_state` (7), `list` (7), `search_input` (7), `text_input` (7), `toolbar` (4).
- Current visible labels from authored roots (sample, not a render): `Files`, `parameters.file_mode == "pick" ? "Choose" : "Files"`, `Refresh`, `Refresh files`, `Find`, `(screen.enter_path ?? false) ? "Close" : "Find"`, `Sort`, `Review`, `Review selected job`, `Folder actions`, `Current job`, `Programs on this Pi`, `Filename starts with`, `Find in folder`, `Exact path`, `Controller file path`.
- Addressable binding references (sample): `parameters.file_mode == "pick" ? "Choose" : "Files"`, `(screen.enter_path ?? false) ? "Close" : "Find"`, `(screen.file_order ?? "Card") == "Card" ? "Sort" : (screen.file_order ?? "Card")`, `file_prefix`, `screen.manual_path ?? ""`, `concat("Starts with · ", machine.job_listing.prefix ?? "", " · ", text(machine.job_listing.count ?? 0), " matches")`, `screen.more_path ?? ""`.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 760, "min_height": 400, "priority": 26}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 27}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 29}`.

Authored navigation examples:
- CNC: CNC operating modes > [Files] Files
- CNC: CNC operating modes > [Job] Job > [Choose file] Files
- CNC: CNC operating modes > [Setup] Milling preparation > [Files] Files

Outgoing authored navigation targets (sample): `job-review.yaml`, `job.yaml`, `shared/device-v1/responsive/local-programs.yaml`, `file-actions.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (14, not a reachability claim): [home.md](../../../interface-sets/cnc/home.md), [job-review.md](../../../interface-sets/cnc/job-review.md), [job.md](../../../interface-sets/cnc/job.md), [milling-preflight.md](../../../interface-sets/cnc/milling-preflight.md), [stock.md](../../../interface-sets/cnc/stock.md), [home.md](../../../interface-sets/laser/home.md), [job-review.md](../../../interface-sets/laser/job-review.md), [job.md](../../../interface-sets/laser/job.md), [laser-preflight.md](../../../interface-sets/laser/laser-preflight.md), [laser-setup.md](../../../interface-sets/laser/laser-setup.md), [home.md](../../../interface-sets/printer/home.md), [job-review.md](../../../interface-sets/printer/job-review.md), [job.md](../../../interface-sets/printer/job.md), [print-preflight.md](../../../interface-sets/printer/print-preflight.md).

Shared body for 3 explicit aliases: [cnc/jobs.yaml](../../../interface-sets/cnc/jobs.md), [laser/jobs.yaml](../../../interface-sets/laser/jobs.md), [printer/jobs.yaml](../../../interface-sets/printer/jobs.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3819/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+63/−173).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−34).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3478/−3696).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n43 'Choose next file' [heigh=48] ['shared/machine-v1/jobs/file-browser.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: expect(["shared/machine-v1/jobs/file-browser.yaml", "shared/machine-v1/jobs/controller-files.yaml"])
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: grep -n "file_select\|file_play\|height: 40\|height: 56\|list_row" examples/shared-screens/machine-v1/jobs/file-browser.yaml | head -60; git diff HEAD --stat -- examples/shared-screens/machine-v1/jobs examples/interface-sets/controller_files.py; grep -n "file_select\|file_play\|56\|40" examples/interface-sets/controller_files.py | head -40; grep -n "Partial\|Reported work\|adhesion\|unavailable on this" -r examples/interface-sets/*.py | head
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type":"error","source":"shared/machine-v1/jobs/file-browser.yaml","target":"adaptive","path":"shared/machine-v1/jobs/file-browser.yaml","line":53,"column":10,"code":"unknown_field","message":"Unknown field path"}
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: notice was expected); the same command killed its own shell, then walk44 was started properly. - **OPEN:** tree b44 compiled 938, failed 4: "Unknown field path" in `shared/machine-v1/jobs/controller-files.yaml:80`, `shared/machine-v1/jobs/file-browser.yaml:53`, `universal-large/jobs.yaml:299`, `universal-small/jobs.yaml:80`. These 4 files are unchanged from live, so another agent is concurrently changing the contract/decoder (recently modified, not by me: `contracts/types/machine.yaml`, `contracts/schema/screen.schema.json`, `packages/contracts/src/machine.ts`, `packages/machine/src/{service,jobs}.t
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: firmware/tests/host/interface_catalogue.test.cpp:171: "required_content: [shared/machine-v1/jobs/file-browser.yaml, job-review.yaml]\n");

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

Catalogue case 73. All four manage-mode previews show File commands unavailable beside disabled Refresh/Reload and an apparently available Sort. This is not an empty folder example. At 360 the message wraps cleanly; 256×144 and 640×172 have little room for extra utility rows. The real list is dynamic file_rows with full-path keys, equal rows and a 4096 window. Neither historical file data_table (12 literal row IDs), tree_view (20 static nodes, three levels), autocomplete/combobox (10 static suggestions), nor breadcrumbs (six segments and a separate trail) can replace arbitrary controller folders. The existing search_input and toolbar are better foundations. Proposal 1: toolbar · accept | job-list-actions | Retain the small text toolbar and original typed actions. Hide or disable ordering when there are no sortable entries, without trapping a user in an empty Recent view. Keep Find available when list or select is supported and keep manage-only Review/Current job/Pi links under their original predicates. Use horizontal overflow only for the utility strip. | Removes the misleading Sort affordance from the unavailable fixture while keeping normal tasks discoverable. Proposal 2: select · revise | file_sort | On roots with measured space trial label: Sort by, size:small, four literal keys Card/Name/Size/Recent, bind:order_choice and bindings.value:screen.file_order ?? 'Card'. On change copy only an allowlisted screen.order_choice to file_order, clear more_path and close enter_path. Preserve the existing cycle button on constrained roots if popup navigation or fit regresses. Ensure Card remains reachable from empty Recent. | select can represent the four options, but its overlay costs space and its caret and focus behavior require verification. Binding the displayed value without consuming a separate choice key would leave ordering unchanged. Proposal 3: empty_state · accept | n26/file_recent_empty | Derive one empty result from the final visible rows and effective prefix/order. Distinguish pending, denied, timeout, unreadable, unsupported, exact-path-only, no matches, no recent files, genuinely empty complete folder and incomplete listing. Do not call an unknown count zero. Retain the existing verified initial-list gate and manual Reload. | Prevents empty search results being mistaken for an empty SD card or a successful listing. Proposal 4: label · revise | file_path_line | Separate short folder/count and delivery lines from character-wrapped mono full paths in details. Keep the existing literal field captions, 120-character prefix search and 128-character exact text_input with its draft and connection capture. Add only a verified passive edit asset beside the input. Do not add per-row button slots that the primitive list lacks. | The 120-character label and one-line file_path_line cannot guarantee full file identity. A trailing edit symbol is not a search_input slot. Proposal 5: alert · accept | file_path_line/n27 | Use nonclosable local warning/error alerts for denied, rejected, unreadable, timeout, not-sent or uncertain selection/listing outcomes even when older rows exist. Keep pending distinct and do not promote acknowledgment to controller selection without matching job state/path evidence. | Protects against reviewing an old file after a failed selection. Proposal 6: panel · accept | controller_files/file_detail | Use plain growing list and detail panes on wide roots; compact roots switch between list and full detail with Back to files. Require a nonempty reviewed candidate and closed entry panel around the entire file_choose visibility expression, retaining mode-specific behavior and existing enable checks. Preserve full typed Select, Manage and Review actions, context capture and return_to:file_list. | Reduces context loss and avoids stray Select controls from the unparenthesized alternative branch. Proposal 7: scroll_area · revise | controller_files | Verify which existing viewport owns the full list and retain exactly one. Preserve file_rows, history_connection, 40/48/56 px root-specific row sizes and full identity keys. Restore the last focused path separately from a cleared reviewed candidate where supported. Use a separate mutually exclusive reading viewport for compact entry/detail. | The primitive list is already height-bound to the complete row set; another scroll_area could duplicate vertical scroll ownership. The selected_key is cleared by file_dismiss and management navigation. Checks/uncertainties: Exercise CNC, laser and printer manage/pick, Pi-only programs, list-only and select-only support, empty search/Recent, incomplete and changing listings, duplicate basenames and long paths. Check compact mono filenames and human-readable sizes against original bytes. | Confirm search uses committed prefix only, normalized exact entry retains full path, folder activation produces at most one job_list despite change/submit, and initial listing respects its existing gate. | Verify listed candidate plus session/epoch and job-state guards, permitted job_select only, Manage context capture, Review return_to:file_list and no Start. Test each failure with old selection still visible. | Traverse the last entry by touch, wheel and physical focus, restore each folder/filter/order context, resize and reconnect without auto-selecting. | Populated list rendering, file_rows formatting and dispatch deduplication, per-folder restoration, and Pi input behavior are not demonstrated. Inline right-hand row actions need a verified list/engine contract.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jobs.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Round files view shows unavailable command state tiny in huge empty center, muted reload but enabled-looking Sort. recommendation: Explain capability and disable/relabel irrelevant sort if confirmed unusable; move explanation near actions.

### Historical comparison or proposal — component-adoption-gallery.html #files-offline
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#files-offline). Historic evidence; reconcile actual current revision before acting.

Distinguish unavailable file commands from an empty folder: The message sits in the file area below the toolbar. It explains why there is no listing. Reload remains disabled. Sort is visible and no file can be selected.

### Historical comparison or proposal — component-adoption-gallery.html #file-prefix
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#file-prefix). Historic evidence; reconcile actual current revision before acting.

Distinguish a filename search from an exact path: Earlier version. The screen source has changed since this capture. The magnifier identifies the prefix field. Committing a draft leaves the operator in control of when to search. Entering a path stays a separate action. Simulation test 210 checks file selection, exact paths, prefix searches and the separate job review. The search comparison opens Find on both sides.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jobs.yaml: 3.49-inch bar, landscape cnc/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jobs.yaml: 3.49-inch bar, landscape laser/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jobs.yaml: 3.49-inch bar, landscape printer/jobs.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jobs.yaml: 2.41-inch cnc/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jobs.yaml: 2.41-inch laser/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jobs.yaml: 2.41-inch printer/jobs.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jobs.yaml: 1.85-inch round cnc/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jobs.yaml: 1.85-inch round laser/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jobs.yaml: 1.85-inch round printer/jobs.yaml 6 11.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jobs.yaml: 3.49-inch bar, portrait cnc/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jobs.yaml: 3.49-inch bar, portrait laser/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jobs.yaml: 3.49-inch bar, portrait printer/jobs.yaml 3 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-22
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-22). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jobs.yaml: Machine SD: The file browser names the highlighted controller entry and places Review selected job near the selection. Session transcript line 2251. The controller file browser shows which entry is highlighted and puts Review selected job near the reported selection. Before route examples/interface-sets/cnc/jobs.yaml · source SHA-256 72790048d72e545f47df71126e40eefd512872ad2603cf828846b93a2840fb58 After route examples/interface-sets/cnc/jobs.yaml · source SHA-256 e6db42aee7f3acd44649bfa1bd4babbcfe0bbf036cea2395b9a8f878af17c380

### Historical comparison or proposal — research-screen-comparisons.html #comparison-4
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-4). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jobs.yaml: Machine SD: Machine SD brings controller files above more supporting material, includes partial listings, and shows the selected path beside Review. Session transcript line 45254. Machine SD brings controller files into the initial view on constrained round and rectangular screens and keeps the selected path beside Review. Before route examples/interface-sets/cnc/jobs.yaml · source SHA-256 72790048d72e545f47df71126e40eefd512872ad2603cf828846b93a2840fb58 After route examples/interface-sets/cnc/jobs.yaml · source SHA-256 e6db42aee7f3acd44649bfa1bd4babbcfe0bbf036cea2395b9a8f878af17c380

### Historical comparison or proposal — panel-design-study.html #s4
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s4). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jobs.yaml: Machine files: The folder matches the file chooser. It separates selection from playback while keeping the selected program above the controls.

### Historical comparison or proposal — astra-screen-design.html #jobs-1-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#jobs-1-2). Historic evidence; reconcile actual current revision before acting.

Give the filename the space back: Stop · 80 × 28 → 80 × 40 px The immediate decision is whether the selected machine job is the intended file. Tighten the selected-job card and surrounding gaps so the filename stays prominent and the path action has more room above Back and Stop. On the shortest displays, reclaim card padding without shrinking text or touch targets. On narrow portrait displays, enlarge the filename, path field and footer using the available vertical space. On Universal Small, balance oversized actions against the cramped input and footer. Center the live state in the Universal Large sidebar. Keep the round layouts and landscape action rails intact. Persistent Path labeling, a pen icon, missing folder symbols, percentage placement and moving the connection explanation below the selection need changes outside the permitted fields. Verify long filenames, populated and partial lists, local-program visibility, focus reveal, unpictured roots and companion rail frames separately. Check Universal Large eligibility against the requested threshold above 800 × 600 rather than the generator minimum of 600 × 400.

### Historical comparison or proposal — screen-layout-trials.html #trial6
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial6). Historic evidence; reconcile actual current revision before acting.

Job browser: My assessment Missed improvement. I agree about keeping filenames left aligned. Dense also does that and reveals the full path field on the shorter screen. Kilo Image 2 centers the Selected machine job label, breaking left alignment with the path input below; image 3 compresses the label-value spacing too tightly; image 4 shows no visible improvement over image 1.

### Historical comparison or proposal — screen-layout-trials.html #trial6
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial6). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jobs.yaml: Job browser: My assessment Missed improvement. I agree about keeping filenames left aligned. Dense also does that and reveals the full path field on the shorter screen. Kilo Image 2 centers the Selected machine job label, breaking left alignment with the path input below; image 3 compresses the label-value spacing too tightly; image 4 shows no visible improvement over image 1.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-52c2a08ba164025bdcde99d8
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-52c2a08ba164025bdcde99d8). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jobs.yaml: printer/jobs.yaml: shared/machine-v1/jobs/file-browser.yaml · synthetic-connected-idle-v1 Observed: Round files view shows unavailable command state tiny in huge empty center, muted reload but enabled-looking Sort. Recommendation: Explain capability and disable/relabel irrelevant sort if confirmed unusable; move explanation near actions.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-52c2a08ba164025bdcde99d8
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-52c2a08ba164025bdcde99d8). Historic evidence; reconcile actual current revision before acting.

printer/jobs.yaml: shared/machine-v1/jobs/file-browser.yaml · synthetic-connected-idle-v1 Observed: Round files view shows unavailable command state tiny in huge empty center, muted reload but enabled-looking Sort. Recommendation: Explain capability and disable/relabel irrelevant sort if confirmed unusable; move explanation near actions.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Review the path before starting: The same listing contains part 170.nc. Find replaces Enter path and the row says Review. The separate 200-entry test in the first chapter checks whether the name can be found.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../../docs/research/screen-reviews/cnc/jobs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jobs.yaml: # CNC Jobs Reviewed the default-theme initial browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact frames are resized to target dimensions from the harness JPEG. Round and landscape were reviewed in scaled previews. Reproduction and exact scene hashes are in the [browser capture matrix](browser-capture-matrix.md). The empty-list status and disabled Refresh are visible at all sizes. Compact overlaps the Select highlighted file action with the scroll marker. Round truncates Machine SD jobs and clips the lower status. Landscape shows the path and review controls. See [shared findings](../shared-causes.md) for round headings and scroll indicator placement. Alternate themes, focus, scrolled and native states remain open where applicable. The job path placeholder uses the [shared Machine SD path repair](../host/jobs-path-placeholder.md). The [current matching-engine replay](../research-led-pilot.md#job-routes-and-file-collection) records nine current frames and exercised selection, acknowledgement and return across round, compact and short-landscape layouts. The historical findings above describe the earlier source.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../../docs/research/screen-reviews/laser/jobs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jobs.yaml: # Jobs The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `0970f523a28690f90adee25a7cffc632aebd6b0b10c7f70c33380c02b22e559a` | [Reviewed frame](../marlin/jobs.md) | Historical 720p browser replay JPEG SHA-256 `2c6c2aaf6bd1e671479933c0f601788ed8fc570543b10a79a42386d91dc9e525` for laser. The initial viewport is byte-identical to the frame documented in the [marlin jobs review](../marlin/jobs.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `24e35f4ea4bae1e3760d1003c9f17a8ddeb69da5a90de7fcf36c714f158a16e5`. The storage distinction, subdued refresh action and missing-list warning fit. Select highlighted file is visible above the scroll cue.

### Existing Markdown review (recorded at earlier revision) — jobs.md
Source: [jobs.md](../../../../docs/research/screen-reviews/printer/jobs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jobs.yaml: # Jobs Source is `examples/interface-sets/printer/jobs.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6e07a10e7da638c12e7b76be60012fd131bc89be56730d0cf63b59045b75e245`). The explanation distinguishing the machine and panel cards fits. Refresh is disabled and the incomplete-listing message continues below the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `8640bf988df0926d11341d9912e03cfea6a344de762a1278db9ff2e515eea6f6`. The storage advice and missing-list warning fit. The selection action begins at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `d944a0c814285acbbffced829b846e58a2a4a515454d2f162efc9f06aafc7c2b`. The storage warning, listing status, path input and actions fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R16 R16-S4 actual operator navigation
Read-only synthetic cnc, panel-landscape; staged YAML SHA-256 311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d. R16-S4-F2: Files already lists seven entries and clearly says Read only; review column is empty.; R16-S4-F3: Actual root Refresh confirms all seven returned entries, with visible file sizes.; R16-S4-F4: Clicking zeta.nc shows /sd/zeta.nc and Size · 9 kB; Select file disabled, Back to files available.; R16-S4-F5: Back to files closes local details and restores review placeholder.. See docs/research/shift-notes.html#ref-R16-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S6 actual operator navigation
Read-only synthetic laser, esp-square; staged YAML SHA-256 311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d. R16-S6-F2: Files opens with seven synthetic rows, Read only.; R16-S6-F3: Explicit root read verified.; R16-S6-F4: Find shows a prefix field and disabled Find button before input.; R16-S6-F5: Actual keyboard is open with typed part and cursor; Control+A also highlights page text.; R16-S6-F6: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F7: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F8: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F9: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F10: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F11: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F12: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F13: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F14: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F15: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F16: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F17: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F18: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F19: Keyboard remains open; Done is visibly available, and wheel input cannot reach the behind-modal Find button.; R16-S6-F20: Blocked endpoint still shows keyboard; no query or machine action.. See docs/research/shift-notes.html#ref-R16-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S7 actual operator navigation
Read-only synthetic laser, esp-square; staged YAML SHA-256 311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d. R16-S7-F2: Entered read-only Files.; R16-S7-F3: Explicit root read confirmed exact entries.; R16-S7-F4: Find view and prefix field visible; action disabled before text.; R16-S7-F5: Actual keyboard displays typed part , visible Done below.; R16-S7-F6: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F7: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F8: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F9: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F10: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F11: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F12: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F13: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F14: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F15: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F16: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F17: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F18: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F19: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S7-F20: Blocked on the still-visible typed keyboard, not an actual failed search.. See docs/research/shift-notes.html#ref-R16-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S15 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d. R16-S15-F4: Choose shows Read only.; R16-S15-F5: Seven root entries confirmed; only one row fits.; R16-S15-F6: Scrolled to alpha.nc.; R16-S15-F7: Exact path and 100 B; Select disabled.; R16-S15-F8: Scrolled to Back to files.; R16-S15-F9: List restores alpha.nc.. See docs/research/shift-notes.html#ref-R16-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S16 actual operator navigation
Read-only synthetic laser, wide; staged YAML SHA-256 311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d. R16-S16-F2: Entered read-only Files.; R16-S16-F3: Explicit root read confirmed exact entries.; R16-S16-F4: Nested Projects directory opened, exact listing confirmed.; R16-S16-F5: Find view and prefix field visible; action disabled before text.; R16-S16-F6: Actual keyboard displays typed ring, visible Done below.; R16-S16-F7: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F8: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F9: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F10: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F11: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F12: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F13: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F14: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F15: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F16: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F17: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F18: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F19: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F20: Keyboard remains open during harness scroll; typed text unchanged (duplicates preserved).; R16-S16-F21: Blocked on the still-visible typed keyboard, not an actual failed search.. See docs/research/shift-notes.html#ref-R16-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S19 actual operator navigation
Read-only synthetic laser, esp-square; staged YAML SHA-256 311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d. R16-S19-F2: Read-only seven-entry root.; R16-S19-F3: Explicit root read.; R16-S19-F4: Find field before text.; R16-S19-F5: Keyboard displays part plus a trailing space.; R16-S19-F6: Enter closes modal; Find enabled, part visible.; R16-S19-F7: Two matches, part beta.nc and part alpha.nc.; R16-S19-F8: Root restored, seven entries.. See docs/research/shift-notes.html#ref-R16-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S23 actual operator navigation
Read-only synthetic laser, wide; staged YAML SHA-256 311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d. R16-S23-F2: Root seven entries.; R16-S23-F3: Root explicit read.; R16-S23-F4: Projects folder shows four entries plus Up.; R16-S23-F5: Find opens in current nested directory.; R16-S23-F6: Keyboard displays ring.; R16-S23-F7: Enter commits ring, Find enabled.; R16-S23-F8: Two matches ring one and ring two, Up retained.; R16-S23-F9: Refresh restores full Projects.; R16-S23-F10: Up restores root.. See docs/research/shift-notes.html#ref-R16-S23, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R19 astra-72-6: pin visible file-return action
First vertical design clipped small-screen filename; rejected. Final horizontal split uses compact File list at 144p, Back to files on long bar. Short path and size fit, long filename can wrap and needs reading scroll; return stays visible. Actual isolated read-only simulated UI tests, not hardware or full input/locale qualification. Baseline 311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d; draft 9e5c9eecdfede39b7ff18468d8614d58ddfac12629ac4d018e4a13a2162054b8. [Paired evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r19-astra-72-6).

### 2026-12-25 R30 astra-72-4: isolated comparison
Passive path reading only: character wrapping with 3–4 line allowance and existing themed filename role, retaining ellipsis on overflow. Exact original path expressions including reported vs captured distinctions, all guards, labels, title, typed events, node IDs and authored layout retained. No new actions or source provenance semantics; no navigation/production change. 3/3 matching static pairs. Still severely truncated: Selected breaks into fragments and path ends with ellipsis. Header pushes controls downward. Reject round; supplemental failed-fit evidence. Full selected path fits in two lines, but file list row is now cut off at bottom. Reject as complete view; relevant path tradeoff. Complete selected path is visible, but breaks the final extension into a one-character line and shifts list down. Needs a dedicated full-width detail row. No production change or workflow approval. Baseline `311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d`; draft `909303c25fa2042bf2140135c850f0651a36d096f6dc9f8285409b0e100aec5c`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r30-astra-72-4).

### 2026-12-29 · A07–A09 read-only and denied path
15/15 actual native CNC file journeys: read-only never permits selection; denied synthetic request isolated; manual draft stays blank or hidden with capability removed; denial clears on Back. Read-only/denied title candidate v1 clipped on rotated bar, v2 visible 15/15 with original geometry/gates unchanged. [Evidence and proposal](../../../../docs/research/shift-notes-iris-20261224/A07-A09-READONLY-DENIED-PATH-20261229.json). Owner/pixels and diagnostic event history pending.
