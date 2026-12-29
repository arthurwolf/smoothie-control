# Watch — screen design history

**Source:** [home.yaml](home.yaml) · ID `smoothie-glcd-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Smoothieware GLCD-style \"watch\" screen, the idle display showing status, file and progress, with the main menu and tune.

- Root kind: `container`.
- Component/node kinds in current source: `container` (63), `text` (49), `button` (28), `navigate` (28), `icon` (7), `progress` (6).
- Current visible labels from authored roots (sample, not a render): `Watch`, `Waiting for status`, `Job state`, `Progress`, `Job progress`, `File unavailable`, `Menu`, `Tune`, `Settings`, `Interface settings and machine health`, `Stop`.
- Addressable binding references (sample): `machine.job.percent.value ?? 0`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Watch is the start screen of this interface.

Outgoing authored navigation targets (sample): `main.yaml`, `shared/machine-v1/common/tune-alt.yaml`, `settings.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+911/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1601/−367).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+47/−133).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+53/−16).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1313/−656).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: amples/interface-sets/marlin/. $S/sc/marlin/src/marlin/; cp -r examples/interface-sets/smoothie-glcd/. $S/sc/marlin/src/smoothie-glcd/; cp -r examples/shared-screens/. $S/sc/marlin/src/shared/; for p in marlin/home.yaml smoothie-glcd/home.yaml marlin/main.yaml; do TMPDIR=$S background-run bun tools/screens-compile.ts --src $S/sc/marlin --out $S/sc/marlin/out --target rect-480x480 --only $p --jsonl 2>&1 | cut -c1-700 | tail -4; done [/external_agent_tool_call]
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - `examples/interface-sets/marlin/home.yaml`, `examples/interface-sets/smoothie-glcd/home.yaml`: regenerated; the only two screens changed vs a clean generation (verified).
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - `examples/interface-sets/layout_refinements.py`: `_raise_maximum(layout)` + call (earlier; fixed Marlin/GLCD Home); `marlin/home.yaml`, `smoothie-glcd/home.yaml` regenerated (earlier).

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

Catalogue case 278. Watch is a monitoring entry, not just a launcher. At 800×480 Waiting for status appears above Job state: Idle; these are not necessarily contradictory, but need explicit separation. At 360 round Menu and Tune are small above a large unused band. At 256×144 the first view shows File · None selected and Settings but not Menu or Tune. At 640×172 the main two actions are visible while Settings appears below the scroll boundary. Menu is essential access to the GLCD hierarchy. Proposal 1: heading · revise | Watch | Keep Watch as the task title and the admitted Home symbol. Add the actual configured machine name only after verifying its source and fit, preferably as a bound heading subtitle on roomy roots; retain compact/rotated text. Verify the entry-only requires-controller policy separately. | No configured identity binding or entry extension is demonstrated. A normal heading cannot rotate or select short_text automatically. Proposal 2: label · revise | n6 / n10 | Keep centered high-contrast machine text with the timestamp and unknown gates, explicitly identify Machine versus Job and preserve every job state mapping. Mark stale only where supported. Use compact direct text if a label wrapper would displace the first action. | label has no centered text property and its extra wrapper does not improve an already centered primitive. Idle job must not be promoted to current machine readiness. Proposal 3: key_value · revise | n12 / n13 / n13-progress | Use directly bound inline Progress with a trailing percentage and the existing bar only for known non-null 0–100 percent-unit data. Show stale/missing/invalid separately. On narrow roots give the pair a complete row or retain compact primitives rather than clip. | The proposed gate omits unit verification and key_value cannot guarantee a complete inline pair in a narrow round half-cell. Proposal 4: stack · accept | n16 / n17 / n19 | Keep Menu and Tune equal growing peers. On 256×144 put them in a first-view action row and shorten passive vertical spacing; place Settings with them if measured fit allows, otherwise as the next continuous row. At 640×172 use a three-peer action row above the lower edge. On the circle grow usable action heights within the middle chord instead of leaving the large gap. | Restores discovery of primary routes without shrinking the persistent shell controls or requiring a gesture to find Menu. Proposal 5: scroll_area · accept | n14 | Give overflow content one bounded vertical reading viewport with a visible affordance; permit access to the full character-wrapped path, retaining reported versus last-report provenance and None selected. Keep status and the principal action row fixed where practical. | Makes long job names recoverable while protecting Menu and Stop… from being displaced. Checks/uncertainties: Simulate timestamp zero with idle job, unknown machine, genuine idle, selected, every active transition, completion and failure; compare 0, fractional, 100, invalid and stale percent reports. | Inspect full character-wrapped monospace paths, Reported versus Last report and absent file, with no extrapolated progress. Confirm Menu pushes main.yaml, Tune pushes tune-alt.yaml, Settings pushes settings.yaml and Stop remains navigation. | Check 144p first-action visibility, circle growth, bar Settings reach, long translations and light/dark contrast. Test touch, wheel, arrows, encoder, joystick, two buttons, physical text scrolling, restoration and runtime recovery. | Configured identity, actual timestamp provenance, active layout and scroll behavior are not established. Historical clock and carousel ideas have no demonstrated benefit here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/home.yaml 2 23.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/home.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/home.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch smoothie-glcd/home.yaml 2 52.4 x 6.1

### Historical comparison or proposal — research-screen-comparisons.html #comparison-21
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-21). Historic evidence; reconcile actual current revision before acting.

Watch: GLCD Home leads with connection state, removes old file and progress on loss of the link, and keeps Main menu and Tune above progress. Session transcript line 57192. Marlin and Smoothieware GLCD Home screens put the connection state first, clear old file and progress readings when the link drops, and keep Main menu and Tune readable on both long-bar orientations. Before route examples/interface-sets/smoothie-glcd/home.yaml · source SHA-256 71391a7f53e6ead0c97cfb767000b8c0033709888282e137321d4e5bf089d154 After route examples/interface-sets/smoothie-glcd/home.yaml · source SHA-256 c2bf960f0849d8df6120d3ca17a2b4193b9b38715670c4abe16d4b23d6772004 Selected rendered-source diff

### Historical comparison or proposal — panel-changes.html #ranked-19
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-19). Historic evidence; reconcile actual current revision before acting.

Watch: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — astra-screen-design.html #home-7-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#home-7-3). Historic evidence; reconcile actual current revision before acting.

A readable machine at a glance: Tune · 79 × 488 → 166 × 250 px Home should answer whether the machine is ready, what is happening and where to go next, with Stop always available. Center standalone states, turn the very tall narrow action grids into full-width rows, and pair Progress with its percentage. Give the round Prusa menu four equal, shorter rows so Tune and More clear the footer. Reclaim space for coordinates on Hybrid and compact Universal Large, and give the milling work-position line greater prominence where width permits. Preserve short-panel inline controls, scrolling, focus, bindings and exit rails. The narrower layouts trade some tile height for label width and readable values. Unpictured roots and larger displays were assessed from outlines only. Verify signed decimal readings, long filenames, populated devices, alarms, unsupported states and focus reveal after rendering. Request companion destination frames to check rail movement. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Flag Marlin’s redundant Info screen title, its missing portrait title symbol, ambiguous missing-reading dashes, observation refresh, device coverage and combined-axis capabilities for separate review. No behavior or wording changes are included.

### Historical comparison or proposal — shift-notes.html #iris-screen-093542da107acd6c8f042fba
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-093542da107acd6c8f042fba). Historic evidence; reconcile actual current revision before acting.

Same ambiguous waiting/idle pair in a second interface: home.yaml → home.yaml · synthetic-connected-idle-v1 · blueprint-dark Observed: 256×144 Smoothie GLCD Watch repeats Waiting for status above Job state Idle; status areas fit, progress no reading. This is another interface manifestation of the same possible shared state-language issue, not a new unique bug. Recommendation: Reuse compact status presentation from Marlin with labeled distinction between job and telemetry. Verify disconnected, stale, and active synthetic scenarios across both. Component: status_bar · candidate; group with Marlin. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-23dc8c6042d7448ff57c5d76
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-23dc8c6042d7448ff57c5d76). Historic evidence; reconcile actual current revision before acting.

Round GLCD repeats contradictory-looking status wording: home.yaml → home.yaml · synthetic-connected-idle-v1 Observed: Round Watch shows Waiting for status above Idle/No reading and file none; substantial empty area before Settings. Still no evidence what channel is waiting. Recommendation: Use plain status-source label and missing-reading cue; keep Menu/Tune easy to reach and test disconnected/stale/active cases. Component: status_bar. Proposal, not validated.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Smoothie GLCD · Watch: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/smoothie-glcd/home.md). Historic evidence; reconcile actual current revision before acting.

# Smoothie Glcd home Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `ab866c758112ba97685aed35af1dc8982add4cfd6e4f5420dbbe5499ebba1483`. The Watch title, status cards, main menu and Tune are legible. The footer remains visible and separated from the main controls. Check the loaded-program state and input focus. This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open. ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The Watch heading, empty file message, progress and connection cards fit. Main menu, Tune, Setup and Stop remain visible. No machine action was used. Capture SHA-256 `e92d6a6de0f27cdcb14dea0a1e6af33c25042ff71cf29e5054957e1518c0ae44`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. Watch, status and file empty state fit. Main menu wraps onto two lines with its hint and icon clear. No machine action was used. Capture SHA-256 `964ed92eda87a293b3d1a87347dd58a3109b26af551c3067c26547c380e2ec24`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. Primary actions and the fixed footer are visible. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `8cab76723cb1bb1cd4b8871409de9ff151882acf641dfe433c1a61cbf69c2f5d`. ## Rebuilt compact themes Compared 256×144 initial browser renders for Light, Cyberpunk and Blueprint with a synthetic connected controller. The Watch heading, empty file message, cards and both action pairs remain readable. Interaction and long-content states remain open. - Light JPEG SHA-256 `dbdc02642b114c21ea9244457875d1cf87138cd8e31711cfecc2a95983608010` - Cyberpunk JPEG SHA-256 `32ea3f411a93c3b9fdcdc96b387073a5b27dfc8eca30f752454ffa05dac5dac7` - Blueprint JPEG SHA-256 `cb9a8de314af7fc1091fd9e0820d4fd547931aea1b015d3cdf6a4b2ff75b1d4c`

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S10 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917. R13-S10-F1: Watch shows Idle, unreported job state and progress; the Menu is below the initial scroll boundary.; R13-S10-F2: Actual wheel scroll reveals Menu and Tune, plus the top scroll indicator.. See docs/research/shift-notes.html#ref-R13-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R13 R13-S11 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917. R13-S11-F1: Watch shows Idle and unreported job/progress state; Menu lies below the initial fold.; R13-S11-F2: Actual wheel scroll reveals Menu and Tune.; R13-S11-F6: Exact visible footer Back returns to Watch and restores the previous scroll position and Menu focus.. See docs/research/shift-notes.html#ref-R13-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S11 actual operator navigation
Read-only synthetic cnc, long-bar-portrait; staged YAML SHA-256 6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917. R14-S11-F1: Watch file line wraps the final d to its own line in the narrow viewport.. See docs/research/shift-notes.html#ref-R14-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S18 actual operator navigation
Read-only synthetic cnc, long-bar-portrait; staged YAML SHA-256 6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917. R14-S18-F1: File · Not reported wraps its final letter.; R14-S18-F5: Footer Back returns to Watch and restores Menu focus.. See docs/research/shift-notes.html#ref-R14-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S13 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917. R15-S13-F1: Shallow Watch screen shows no job data; Settings is below fold.; R15-S13-F2: Wheel exposes Settings.. See docs/research/shift-notes.html#ref-R15-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S26 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917. R15-S26-F1: Shallow Watch state and Menu/Tune, Settings below fold.; R15-S26-F2: Wheel exposes Settings.; R15-S26-F8: Watch restores scrolled position and Settings focus.. See docs/research/shift-notes.html#ref-R15-S26, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S12 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917. R16-S12-F1: GLCD Watch.; R16-S12-F14: Watch restored.. See docs/research/shift-notes.html#ref-R16-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S4 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917. R25-S4-F1: Watch reports Idle and no job status.; R25-S4-F6: Back restores Menu focus.. See docs/research/shift-notes.html#ref-R25-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-portrait; staged YAML SHA-256 6428e460fea0076b3a021735a56055079913693a6b3745327c65e2b597c1c917. R25-S7-F1: Watch shows Idle, no job/progress reading.; R25-S7-F12: Watch restored, menu focus.. See docs/research/shift-notes.html#ref-R25-S7, exact trace and actual capture. No production change or physical qualification.
