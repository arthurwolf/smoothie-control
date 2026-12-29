# Info screen — screen design history

**Source:** [home.yaml](home.yaml) · ID `marlin-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Marlin-style info screen, the idle display showing status, file and progress, with the main menu and tune.

- Root kind: `container`.
- Component/node kinds in current source: `container` (63), `text` (49), `button` (28), `navigate` (28), `icon` (6), `progress` (6).
- Current visible labels from authored roots (sample, not a render): `Info screen`, `Waiting for status`, `Job state`, `Progress`, `Job progress`, `File unavailable`, `Menu`, `Tune`, `Settings`, `Interface settings and machine health`, `Stop`.
- Addressable binding references (sample): `machine.job.percent.value ?? 0`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Info screen is the start screen of this interface.

Outgoing authored navigation targets (sample): `main.yaml`, `shared/machine-v1/common/tune-alt.yaml`, `settings.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+911/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1588/−367).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+46/−132).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+53/−16).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1313/−656).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; git log --oneline -3 -- examples/interface-sets/marlin/main.yaml; git diff --stat -- examples/interface-sets/marlin/main.yaml examples/interface-sets/marlin/home.yaml examples/interface-sets/smoothie-glcd/main.yaml; ls scripts packages/core/src | head -60; grep -n '"screens:\|"test\|"components\|"check' package.json | cut -c1-220; ls -la --time-style=+%H:%M packages/core/generated; ls -la --time-style='+%d %H:%M' examples/interface-sets/{generate,design_system,controller_files}.py
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: /shared; cp -r examples/interface-sets/marlin/. $S/sc/marlin/src/marlin/; cp -r examples/interface-sets/smoothie-glcd/. $S/sc/marlin/src/smoothie-glcd/; cp -r examples/shared-screens/. $S/sc/marlin/src/shared/; for p in marlin/home.yaml smoothie-glcd/home.yaml marlin/main.yaml; do TMPDIR=$S background-run bun tools/screens-compile.ts --src $S/sc/marlin --out $S/sc/marlin/out --target rect-480x480 --only $p --jsonl 2>&1 | cut -c1-700 | tail -4; done [/external_agent_tool_call]
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; sed -n 1095,1150p examples/interface-sets/marlin/home.yaml; S=/media/arthur/tmp/smoothie-control-shift-fixes; for f in examples/interface-sets/*/; do n=$(basename $f); [ -f $f/package.yaml ] && rm -rf $S/sc/marlin/src/$n && cp -r $f $S/sc/marlin/src/$n; done; TMPDIR=$S background-run bun tools/screens-compile.ts --src $S/sc/marlin --out $S/sc/marlin/out --target rect-480x480 --target round-360x360 --target rect-800x480 --target rect-640x172 --target adaptive --jsonl > $S/sc/all.jsonl 2>&1; tail -1 $S/sc/all.jsonl; grep '"type":"error"' $S/sc/all.jsonl | python3 -c "
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; sed -n 1095,1150p examples/interface-sets/marlin/home.yaml; S=/media/arthur/tmp/smoothie-control-shift-fixes; for f in examples/interface-sets/*/; do n=$(basename $f); [ -f $f/package.yaml ] && rm -rf $S/sc/marlin/src/$n && cp -r $f $S/sc/marlin/src/$n; done; TMPDIR=$S timeout 170 background-run bun tools/screens-compile.ts --src $S/sc/marlin --out $S/sc/marlin/out --target adaptive --jsonl > $S/sc/all.jsonl 2>&1; wc -l $S/sc/all.jsonl; tail -1 $S/sc/all.jsonl; cat > $S/scerr.py <<'E'
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d=yaml.safe_load(open('marlin/home.yaml'));v=d['variants'][2]
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - `examples/interface-sets/marlin/home.yaml`, `examples/interface-sets/smoothie-glcd/home.yaml`: regenerated; the only two screens changed vs a clean generation (verified).
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - `examples/interface-sets/layout_refinements.py`: `_raise_maximum(layout)` + call (earlier; fixed Marlin/GLCD Home); `marlin/home.yaml`, `smoothie-glcd/home.yaml` regenerated (earlier).
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes/b7/examples/interface-sets; python3 ../../../t2.py root marlin/heaters.yaml marlin/fans.yaml marlin/fan.yaml marlin/home.yaml printer/prepare.yaml printer/babystep.yaml universal/status.yaml | cut -c1-420 # nofilter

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

Catalogue case 190. The 800×480 Info screen spends considerable height on two passive tiles despite showing Waiting for status, Job state Idle and Progress No reading. At 360 the Menu/Tune row is small above an empty middle band. At 256×144 neither primary route is visible initially; the scroll cue sits below the file line. The 640×172 bar displays both but pushes Settings toward the boundary. Machine and job state must remain separate. Proposal 1: app_bar · revise | n3 / n4 | First establish the configured name source. Use a centered heading or existing wrapped title with Info fallback; trial app_bar only on the roomy root with show_back:false, explicit a11y.label and a verified name within its 40-character limit. Retain compact and rotated titles. | No configured display-name binding is supplied, and app_bar adds a 40 or 56 px minimum. Its title has no explicit wrapping policy in the expansion. Proposal 2: key_value · revise | n9/n10, n12/n13 | Retain the strong job value where it fits. Use an inline Progress pair above the bar on wider roots and compact stacked or authored text on narrow cells. Gate both numeric text and bar on known non-null in-range percent data; show stale, invalid or missing text instead. | An inline pair helps progress but can crowd the 360 tiles; key_value supplies caption/body typography rather than the existing prominent Job state. Proposal 3: label · revise | n6 | Keep n6 as centered wrapping text with the timestamp and unknown-state checks, using a foreground role that remains prominent. Preserve n14's path, reported-name, last-report and no-selection branches. | label expands to a growing text child and has no text_align prop; centering its container does not establish centered glyphs. Proposal 4: panel · revise | n16 / n17 / n19 | Reserve shell and a visible action row first. Use explicit growing, basis-zero Menu/Tune children and a subordinate Settings route. On 144p compact the fact rows and move secondary file detail into the reading viewport; on the bar trial three fitted cells. Increase round action height within the middle chords. | A fill panel does not distribute its children equally automatically, and clipping is its default overflow behavior. Proposal 5: scroll_area · accept | n14 | Make overflow of file and secondary facts continuously readable in one bounded viewport, with a full-text reading path for ellipsized filenames. Keep action targets and shell exits outside where practical. | Preserves long file identity without displacing Menu/Tune. Checks/uncertainties: Check all job states against independently missing, Idle, Hold and active machine states, including 0%, fractional progress and invalid units. | Verify Menu, Tune and Settings push their original destinations; inspect actual root Back/Home behavior and Stop navigation. | Check keyboard, rotary, buttons and touch access on all sizes, recovery blocking and restoration of focus and file reading position. | Configured name field, entry marker, shell injection and active-job layout are not established by these excerpts.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/home.yaml 2 23.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/home.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/home.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch marlin/home.yaml 2 52.4 x 6.1

### Historical comparison or proposal — panel-changes.html #ranked-18
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-18). Historic evidence; reconcile actual current revision before acting.

Info screen: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — astra-screen-design.html #home-6-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#home-6-3). Historic evidence; reconcile actual current revision before acting.

A readable machine at a glance: Tune · 79 × 488 → 166 × 250 px Home should answer whether the machine is ready, what is happening and where to go next, with Stop always available. Center standalone states, turn the very tall narrow action grids into full-width rows, and pair Progress with its percentage. Give the round Prusa menu four equal, shorter rows so Tune and More clear the footer. Reclaim space for coordinates on Hybrid and compact Universal Large, and give the milling work-position line greater prominence where width permits. Preserve short-panel inline controls, scrolling, focus, bindings and exit rails. The narrower layouts trade some tile height for label width and readable values. Unpictured roots and larger displays were assessed from outlines only. Verify signed decimal readings, long filenames, populated devices, alarms, unsupported states and focus reveal after rendering. Request companion destination frames to check rail movement. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Flag Marlin’s redundant Info screen title, its missing portrait title symbol, ambiguous missing-reading dashes, observation refresh, device coverage and combined-axis capabilities for separate review. No behavior or wording changes are included.

### Historical comparison or proposal — shift-notes.html #iris-screen-ec906e7ac1d6e48498031c70
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-ec906e7ac1d6e48498031c70). Historic evidence; reconcile actual current revision before acting.

Waiting for status and Idle describe different layers without labels: home.yaml → home.yaml · synthetic-connected-idle-v1 · material-dark Observed: 256×144 Marlin home: centered “Waiting for status”, Job state Idle, Progress No reading, File None selected. Progress unknown is clear, but status heading and actual Idle look contradictory. Recommendation: Identify the waiting channel explicitly or show one current status with freshness; keep job state distinct from telemetry connection. Use compact status bar and complete status/value pair, no invented status. Component: status_bar · candidate; shared tiny layout. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-611171ee73f8a276942c70c6
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-611171ee73f8a276942c70c6). Historic evidence; reconcile actual current revision before acting.

Bar-style Marlin clipped lower content: home.yaml → home.yaml · synthetic-connected-idle-v1 Observed: 640×172 rotates footer to the right and shows Waiting for status, Idle, file and Menu/Tune. A thin partial card beneath appears at lower scroll edge; active context remains ambiguous. Recommendation: Use separate labeled status and job state, compact lower navigation and visible scroll affordance. This extends R4 same issue, not a new defect class. Component: status_bar. Proposal, not validated.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Marlin · Info screen: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/marlin/home.md). Historic evidence; reconcile actual current revision before acting.

# Marlin home Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `ec02801d0d692785f2e34cee762f5c82a7acae6e8440d7777887621fb7d4ffb9`. The information page has clear state and progress cards. Main menu wraps cleanly and Tune and the footer are distinct. Check loaded-file and missing-machine states. This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open. ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The status, empty file message, progress and connection cards fit. Main menu, Tune, Setup and Stop remain visible. No machine action was used. Capture SHA-256 `87ad23669d3dfd9c96fa2971b86d37eaf36751ef9b4041f8009204d9a56faa05`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. Info screen, status and file empty state fit. Main menu wraps onto two lines with its hint and icon clear. No machine action was used. Capture SHA-256 `6b4489800977c3b37266b36e511e5440af6bb5a302f6cd31e467d19bdbad7fbe`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. Primary actions and the fixed footer are visible. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `87b5a1641411319f0452403e93cb4a0d2a1094fad9be99234410a0a2c8daafc6`. ## Rebuilt compact themes Compared 256×144 initial browser renders for Light, Cyberpunk and Blueprint with a synthetic connected controller. Status, cards and all four actions stay readable in all three themes. Interaction and long-content states remain open. - Light JPEG SHA-256 `9aae73295646b61c7b768c12a29ba4de21d255425e0a07d579291bc757340fec` - Cyberpunk JPEG SHA-256 `97bd2e013863a80023a1ff8459113810f3d8235cf994175dce5d97cef964dc42` - Blueprint JPEG SHA-256 `21fd63c5b4356b67872cbe32e2b616c5a9e349226d3103027c7db098a8bfc356` The separate Connection metric on Marlin Home also paints connected with a complete value clip at 360×360 round and 256×144 in the rebuilt browser with a synthetic controller. Scene PNG SHA256 values are `3141ca0d77eb2488c667b73c11a9277d0f6f3e081e4bd0cc80dd664b1bafd4f2` and `33f9a39bcfc20616cc321839d8b00ff98a9b2f43fd228055041052774781fb3f`. No machine action was invoked.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S14 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9. R14-S14-F1: Shallow Info screen fits readbacks, Menu and Tune with vertical navigation.. See docs/research/shift-notes.html#ref-R14-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S17 actual operator navigation
Read-only synthetic printer, pi-touch; staged YAML SHA-256 69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9. R14-S17-F1: Info screen has large readback cards and visible Menu/Tune.. See docs/research/shift-notes.html#ref-R14-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S19 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9. R14-S19-F1: Shallow Info screen shows unreported job/progress.; R14-S19-F9: Footer Back reaches Info screen and restores Menu focus.. See docs/research/shift-notes.html#ref-R14-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S20 actual operator navigation
Read-only synthetic printer, pi-touch; staged YAML SHA-256 69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9. R14-S20-F1: Info screen shows Idle and no job data.; R14-S20-F7: Footer Back restores Menu focus on Info screen.. See docs/research/shift-notes.html#ref-R14-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S11 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9. R15-S11-F1: Portrait Info screen has unreported job/progress data.. See docs/research/shift-notes.html#ref-R15-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S24 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9. R15-S24-F1: Portrait Info screen shows large absent job/progress cards.; R15-S24-F11: Footer Back returns to Info screen with Menu highlighted.. See docs/research/shift-notes.html#ref-R15-S24, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S10 actual operator navigation
Read-only synthetic printer, small-panel; staged YAML SHA-256 69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9. R16-S10-F1: Marlin Info screen.; R16-S10-F10: Info screen restored.. See docs/research/shift-notes.html#ref-R16-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S3 actual operator navigation
Synthetic read-only browser preview printer, esp-square; staged YAML SHA-256 69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9. R25-S3-F1: Info Idle, job/progress not reported.; R25-S3-F9: Back to Info Menu focus.. See docs/research/shift-notes.html#ref-R25-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S9 actual operator navigation
Synthetic read-only browser preview printer, panel-landscape; staged YAML SHA-256 69df83c738004cb730c2e03eabaef879b10fa743fdd649f2480e9f6ee509c9d9. R25-S9-F1: Info screen Idle, job unavailable.; R25-S9-F10: Back restores Menu.. See docs/research/shift-notes.html#ref-R25-S9, exact trace and actual capture. No production change or physical qualification.
