# Demo files — screen design history

**Source:** [files.yaml](files.yaml) · ID `files` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d9f043c76151107664144ef8de1c9bbf967e9519254b55af6f653c0b94dde479` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo file list with sample print jobs.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (170), `button` (90), `navigate` (88), `container` (63), `text` (42), `back` (40), `menu_link` (28), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `folder`, `Demo files`, `DEMO · No machine commands`, `Demo files · no SD card required`, `Calibration cube · 20 min`, `Benchy · 1 h 25 min`, `Bracket · 45 min`, `Programs on this Pi`, `Open archive`, `Main folder`, `Restore samples`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Print] Demo files
- Printer status > [Paused] Print paused > [Print] Demo files
- Printer status > [Printing] Printing > [Print] Demo files

Outgoing authored navigation targets (sample): `file-details.yaml`, `shared/device-v1/responsive/local-programs.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (31, not a reachability claim): [absolute-move.md](absolute-move.md), [complete.md](complete.md), [demo-move-axis.md](demo-move-axis.md), [display-settings.md](display-settings.md), [extrusion.md](extrusion.md), [fan.md](fan.md), [filament-guide.md](filament-guide.md), [filament.md](filament.md), [file-details.md](file-details.md), [files.md](files.md), [home.md](home.md), [homing.md](homing.md), [level-point.md](level-point.md), [leveling.md](leveling.md), [live-iss.md](live-iss.md), [mesh.md](mesh.md), [motion.md](motion.md), [move.md](move.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+646/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+80/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+219/−150).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+115/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+124/−33).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: demos/3d-printer/files.yaml-66- layout: {height: 72, shrink: 0, basis: {percent: ...

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 10. The three individually keyed sample buttons already preserve the filename, estimate and one-action selection. At 800×480 a repeated no-SD statement consumes space while Bracket is only partly visible. The circle shows all samples but only a fragment of Open archive. At 256×144 and 640×172 roughly one and two rows are visible respectively. This is a small simulated library, not a live SD browser; data_table, tree_view, search_input and sd_status would misrepresent its content or add needless work. Proposal 1: heading · accept | n2 | Bind the heading to Demo files for manage and Choose demo file for pick. Keep a compact simulation indicator, remove the repeated standard-14 no-SD line from the working list, and retain the folder icon where it fits. | Clarifies what selecting a row will do and recovers space for Bracket. Proposal 2: tabs · revise | open_archive | Use Main and Archive tabs with explicit initial: main, a stable select_key and a11y label. Keep sample buttons once outside the slots, using the tab key for membership or synchronizing screen.archive on select. Verify existing archive state restoration and whether the 32 px bar costs a complete sample on 144p; retain the existing folder toggle there if it wins. | Tabs can select two fixed folders, but have no bound external selected-value prop and do not maintain independent scroll/focus positions automatically. Duplicating the sample controls in panel slots would duplicate IDs and actions. Proposal 3: scroll_area · accept | standard-16 | Keep the individually keyed, start-aligned sample buttons in a single bounded vertical area per active folder. Reduce excess 800 row height, reserve full caption padding at 256, allow two-line display, and keep local-programs-link manage-and-Pi-only. Keep Back/Home outside. | Exposes more complete files without dropping the duration or action semantics. Proposal 4: empty_state · revise | open_main | Use a small empty_state titled No samples in Main or No samples in Archive from the same final membership predicates. Omit the action when tabs remain visible; otherwise offer the existing other-folder action only when useful. Keep Pi access and manage-only Restore independent. | A second folder-switch action duplicates always-visible tabs and can create a confusing loop when both folders are empty. Proposal 5: sheet · revise | reset_samples | In manage mode trial a labeled confirmation sheet with open_key, short consequence, explicit Cancel and Restore actions and retained original three assignments only. Validate any selected sample against its current location on subsequent use. Require verified modal focus/Back handling; use inline confirmation instead if unavailable. | Restore currently changes only the three sample location keys. Rewriting selection metadata is an additional behavior, and the sheet template does not itself guarantee hardware Back or initial focus handling. Checks/uncertainties: Check both modes, all folder/deleted combinations and target_pi true/false. Preserve chosen_filename, chosen_duration, sample_id and actual sample_folder before manage push or pick Back. | Exercise continuous scrolling and physical selection of Bracket, resizing and returning through details. Verify Restore does not affect Pi files or print state. | Retain original manage Back/Home replacements, pick Back, and wide manage-only links. | Archive, reset, Pi and pick views are absent. The initialization of sample IDs and modal focus containment are not demonstrated.

### Existing Markdown review (recorded at earlier revision) — files.md
Source: [files.md](../../docs/research/screen-reviews/demo/files.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Print from media Historical browser comparison for `demos/3d-printer/files.yaml`. The browser bundle was already present from 2026-11-26. Open the printer demo in an isolated browser profile, choose the exact route in Screen graph, close the dialog, collapse Controls, and use 100% scale. Each screenshot is the settled runtime scene at device pixel ratio 1. The demo leaves machine commands disabled. | Geometry | Scene PNG SHA-256 | | --- | --- | | 360×360 round | `93d1fd33873f27a34c32a65b37df83d86c30d51f0c4618f136ad440a61412d93` | | 256×144 rectangular | `c86f95b3d811da5e78f6b670c30f25aecb0ed330e2c57cda79f16cdea76f00c2` | | 800×480 rectangular | `a01b97b7204cd1e0627c8a08f6e892e0b5b55247cd21473c7145df0a08732aa3` | At 360×360, the heading visually reads “Print from” and the rest of the heading is clipped next to the demo subtitle. All three file choices fit, but the footer still says “Swipe / scroll for more.” At 256×144 the scroll indicator overlaps the next partially visible choice. At 800×480 the full title, description, three rows and navigation are legible. Scroll interaction, keyboard and physical focus, alternate themes, other contents and sizes, and hardware/native checks remain pending. Compare the indicator across all three routes before deciding which viewport or host layer owns its placement. The recovered browser qualification bundle (build receipt `020f89be09d54c0d97697edf9e28c7b7`) reproduced these observations using the same steps. | Geometry | Recovered build scene PNG SHA-256 | | --- | --- | | 360×360 round | `93d1fd33873f27a34c32a65b37df83d86c30d51f0c4618f136ad440a61412d93` | | 256×144 rectangular | `74399e38af2f3034148eecd946ddf65d88bee6f7ce1e13c0ae3d143fd38225a4` | | 800×480 rectangular | `a01b97b7204cd1e0627c8a08f6e892e0b5b55247cd21473c7145df0a08732aa3` | ## Native renderer comparison At 172×640 all three file choices are reachable in the initial frame. The long Calibration cube label wraps to two legible lines, while Benchy and Bracket fit in single lines. The 600×450, 800×480, and 1024×600 canvases also show all three choices. This used the older Linux headless renderer at the specified scene dimensions. See the [compact scroll instruction repair](compact-scroll-instruction.md) for provenance and scope. | Native geometry | Initial PNG SHA-256 before the repair | | --- | --- | | 172x640 | `37b8c9fa463629ff97940d5fd60c479ba68095c62c36ca9acad205909ef9aa75` | | 600x450 | `c3084a3e76bb2273399ef9107da4eace0581b5a926cd7b43fb538810192bd73b` | | 800x480 | `4061ffdd9d64c425255382b49646e4f413d530f8716e5f8ca3f08aa588aecc7c` | | 1024x600 | `d8b62625d3bc5fcf22ebf1196f2f1ae5f401c5bbbacee66d1a12ac39f9a8b7aa` | ## Initial 256×144 native software frame The first file fits, and the next file is only partly visible. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `3081bbd0afe7976f8f33a2a4af36aed0b910d32a1e7dc6d63e9b393c167fb643`. ## Round firmware emulator See [embedded printer demo navigation](round-emulated-navigation.md) for the current 360×360 no-SD framebuffer replay. ## Current compact and round frames Current source SHA-256 `0b269e20cd3638465c5e1e60386dc4fa2c64201c005541f60ff3d6e75abd53c6`. At 256 × 144 the first file, demo context and navigation are visible; the continuous list contains the other files. At 240 × 240 round the first two files and navigation are visible, and at 360 × 360 all three fit. These are initial synthetic Chromium frames; selecting a file, restoring focus, alternate states and physical input remain open. | Geometry | PNG SHA-256 | | --- | --- | | 256 × 144 | `9a371903a98ebd501e29b3ff6a6bc564587430c35dd9ae10b41403962adc975c` | | 240 × 240 round | `dae17b9512d4f4dffffb8fce2dbd9852edd53738d6b686582d6cb7ed2e78a556` | | 360 × 360 round | `bc803e55d2cb49f5b6709e7087e2a1fac70c76920c7f7ffe3d4557ffddcee018` |

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.


### 2026-12-24 R11 · astra-9-1

Revise draft. Full-size manage/pick headings distinguish selection and the no-SD line disappears. Round manage exposes Open archive. Round pick wraps/clips “file” below “Choose demo”; this is a new regression. Tiny pick title fits, tiny manage unchanged. Shorten round pick heading before further review; actual navigation and translations remain untested.

[Exact paired visual evidence](../../docs/research/astra-visual-pilot-2026-12-24.html#astra-9-1). Current authored YAML unchanged. See pair ledger for exact source hashes, context and render receipt.

### 2026-12-25 · astra-9-1 R12 matched visual evidence
R12 fixes the R11 round title regression; two round pick titles fit and manage is unchanged or improves archive visibility. 240-round still needs scrolling; translation and interactive behavior untested. See docs/research/astra-visual-pilot-2026-12-24.html#astra-9-1-r12; exact before/draft YAML and pair ledger retained. No source change.
