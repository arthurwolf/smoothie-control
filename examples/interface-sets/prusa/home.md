# Home — screen design history

**Source:** [home.yaml](home.yaml) · ID `prusa-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The start screen of this interface, showing machine state and the main tasks. Check that the most frequent actions are obvious.

- Root kind: `container`.
- Component/node kinds in current source: `button` (70), `navigate` (70), `container` (63), `text` (14), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Home`, `Prusa`, `Not reported`, `Files`, `Job`, `Current job`, `Preheat`, `Filament`, `Control`, `Settings`, `Info`, `Tune`, `More controls`, `Stop`, `More`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Home is the start screen of this interface.

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `job.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/common/filament.yaml`, `control.yaml`, `settings.yaml`, `info.yaml`, `shared/machine-v1/common/tune-alt.yaml`, `shared/machine-v1/extensions.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1022/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2657/−632).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+103/−279).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+76/−61).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+25/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+445/−196).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 262. The Prusa home grid already has a strong primary Files tile and balanced four-by-two layout at 800×480. The 360 circle uses stacked icon/caption units within the central chord. The 256×144 and 640×172 grids place all eight destinations in view, with small type and shallow targets. The configured machine identity is not established by the literal Prusa title. Files changes to Job for active states; this is a route substitution, not a locally selected tab. Proposal 1: heading · revise | Prusa | Verify the host/profile identity contract and entry marker first. On roomy roots use heading with align:center and the existing admitted icon, binding text to the verified name with a truthful family fallback. Keep the rotated and measured compact primitives and do not duplicate recovery policy on descendants. | No actual configured-name path or entry extension is included. heading lacks rotation and adaptive short_text support. Proposal 2: label · revise | n6 | Retain centered n6 primitive text with foreground contrast and the existing null/empty/unknown/Unknown fallback. Preserve each active-state caption; show running progress only for a known non-null percent observation in 0–100, distinguishing stale from unavailable where it fits. Keep the complementary Files/Job visibility predicates. | label does not expose inner text alignment, and the current Job caption accepts a known percentage without verifying its unit or range. Proposal 3: stack · accept | Files | Retain the two-column visual order, share free width and height equally among visible peers with usable minimums and preserve the Files/Job slot. Reflow after thermal filtering, center icon/caption pairs together, refit the compact inline and round stacked roles including the longest Job caption. Keep the existing footer and right rail stable. | Uses spare bar width for labels and avoids holes on non-extruder profiles while retaining familiar navigation. Proposal 4: scroll_area · accept | More controls | Provide one continuous vertical grid viewport only where measured minimums overflow. Keep machine identity, state and exits outside; reveal the focused tile without scrolling the host. | Protects minimum touch size rather than forcing an unreadable grid on every variant. Checks/uncertainties: Inspect active running, paused, suspended, starting, pause_requested, resume_requested and cancelling with long captions and valid zero/100 versus malformed progress. A newly visible tile must not inherit an activation in progress. | Exercise extruder-only, bed-only and neither; Preheat and Filament retain their independent predicates. Preserve all push targets including controller-files.yaml, job.yaml, control.yaml, settings.yaml, info.yaml, tune-alt.yaml, extensions.yaml and Stop. | Check page-wide fitting against 16/23 pins, chords, edge gutters, translated labels and normal/focused contrast. Traverse grid by touch, wheel, arrows, encoder, joystick and two buttons, returning with restored focus after resize. | Confirm the controller-required entry policy and runtime recovery behavior without command replay. | No active Job, configured-name source, filtered grid, entry marker or physical target measurement is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/home.yaml 8 33.6 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/home.yaml 10 23.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/home.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/home.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch prusa/home.yaml 2 52.4 x 6.1

### Historical comparison or proposal — panel-random-check.html #s8
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s8). Historic evidence; reconcile actual current revision before acting.

Prusa home: Identical · 0 pixels changed (0.00%) Print was already highlighted in the eight-tile menu.

### Historical comparison or proposal — shift-notes.html #iris-screen-36af05e4575d18a66592493c
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-36af05e4575d18a66592493c). Historic evidence; reconcile actual current revision before acting.

Prusa grid has readable hierarchy: home.yaml → home.yaml · synthetic-connected-idle-v1 · material-dark Observed: At 360 square, all eight menu tiles, selected Files, and Back/Home/Stop fit. Selected contrast is strong; no missing labels except the standard Stop ellipsis. Recommendation: Keep the grid. Verify focus and accessible selected vs active state with real navigation; no visual change required from this frame. Component: None needed · no change. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-fc14452fe08ae4bc44dcf747
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-fc14452fe08ae4bc44dcf747). Historic evidence; reconcile actual current revision before acting.

Portrait Prusa menu stays clear: home.yaml → home.yaml · synthetic-connected-idle-v1 Observed: All eight destinations have readable labels and generous surfaces, selected Files contrast strong and footer visible. No clipping except standard Stop shortening. Recommendation: Keep this hierarchy; verify that selection differs visually from action or active state with actual interaction. Component: None needed. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/prusa/home.md). Historic evidence; reconcile actual current revision before acting.

# Prusa home Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `9b4f686f3ff055f947b89948d721bfa9f026ebc753a1c4ae1c1ddf7891833ccf`. The main entry, temperature, control, settings, information, tune and extended controls are legible, with setup and stop separate at the bottom. Check the compact eight-action arrangement and keyboard traversal independently. This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open. ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. All eight menu actions and both footer actions fit with readable captions. No machine action was used. Capture SHA-256 `beea9b1cf9f7b07e8aa06360d03b5bdcb71313422b99f821d3e56a7a8b018d4c`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. All eight primary buttons are visible. Extended controls shows only “Extended” below its icon, despite the full compact caption. Recheck the icon and text allocation on the current layout. No machine action was used. Capture SHA-256 `1930dc964154751ab0619b4fed846f3dcda947e057598d2a359b2ddc4620e2e3`. The rebuilt browser also clips “controls” in Material, Light, Blueprint and Cyberpunk at 360×360. In each, the icon takes a line above the label and the button is too short for both text lines. Nearby Control, Tune and Info keep their icons inline. The browser painter inserts the icon as an inline span, while the native painter explicitly measures the icon and label together. Reproduce on another authored icon/caption pair before choosing shared browser painting or a shorter canonical label. The rebuilt Material frame SHA-256 is `a2e9c841e8c29b23490997de6dd3f07a4161b78ff22860e16110833041f4db7b`. A shared-painter pilot that put the caption in an inline block did not reduce overflow on this button. In the same disconnected round scene, changing only the caption to “More controls” removed the 27 px overflow and kept both words. The canonical menu author now generates the shorter caption and accessible name for all three shipped users of this label. All nine generated variants retain their existing destination, actions and layout. All 15 updated packs compiled (build receipt `33a3a9bb83784b488d7ddcbfbfb82b3f`). The canonical-source browser replay focused the button in Prusa Home, Marlin Configuration and Smoothieware GLCD Main menu with a disconnected controller. At 256×144, 360×360 round and 1280×720, all nine before/after pairs retained the same button bounds and the revised caption fit. The focus outline remains visible on the Prusa round frame. To reproduce, choose each package and viewport, navigate to the named screen, and focus the link by its accessible name. | Round consumer | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | Prusa Home | `e3a7bad33a1d2e4e15a343c96096c237a1e57256cd8d472dab474e6cf911e1a5` | `5bb9fab532dbd5b72e8b23224b9f1a30d1d68431c95c2c2527669a5504dbbe14` | | Marlin Configuration | `d146c5bdfe80145327fc0c03a3990e1648588e31dfbcada898d7787de5f29cf9` | `541d4ab9c43982ef983dd2b17a4a3b245c52b56ab0668bb54557f76350f2f4f9` | | Smoothieware GLCD Main menu | `5a212aa32883cf6c85406c0168a5c229c1aff0eb6f8cae34b9e19c25ee506cca` | `ba0793546216da789439e03633e1cf85c7257080db71d78bf4fd0dbf4593c326` | ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. Primary actions and the fixed footer are visible. The Extended controls button shows its full label at this width. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `6981a31da53b0382ecd55874996c761099424a7708b2b13dc10126a0f2e8bb9f`. ## Rebuilt compact themes Compared 256×144 initial browser renders for Light, Cyberpunk and Blueprint with a synthetic connected controller. All eight primary links and both footer actions remain readable. These frames precede the More controls caption change. Interaction and long-content states remain open. - Light JPEG SHA-256 `883f5aac25f9bba9eb829507fb2c855690b9339c4eaeed1b899ee373ea49b03b` - Cyberpunk JPEG SHA-256 `96a920c68c8413d0d4c1fc6beceb9fc6a5e018870360384b17f9fdc25c6da0f2` - Blueprint JPEG SHA-256 `d66b06874e988ec9f519258da5dd937ecffee8c7cdeb20ead0efebff01a7ecdf`

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S15 actual operator navigation
Read-only synthetic printer, esp-round; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R14-S15-F1: Round Home accentuates Files and fits Control, Settings, Info, Tune and More.; R14-S15-F5: Back highlights Info on Home.. See docs/research/shift-notes.html#ref-R14-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S16 actual operator navigation
Read-only synthetic printer, square-720; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R14-S16-F1: Prusa Home has visible primary Files action and other selections.; R14-S16-F5: Back highlights Settings.. See docs/research/shift-notes.html#ref-R14-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S12 actual operator navigation
Read-only synthetic printer, esp-square; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R15-S12-F1: Square Prusa Home accentuates Files and offers Info.. See docs/research/shift-notes.html#ref-R15-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S25 actual operator navigation
Read-only synthetic printer, esp-square; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R15-S25-F1: Square Prusa Home accentuates Files.; R15-S25-F7: Home highlights Info.. See docs/research/shift-notes.html#ref-R15-S25, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S11 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R16-S11-F1: Portrait Prusa Home.; R16-S11-F7: Home restored.. See docs/research/shift-notes.html#ref-R16-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S18 actual operator navigation
Read-only synthetic printer, esp-square; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R16-S18-F1: Square Prusa Home.; R16-S18-F6: Home restored.. See docs/research/shift-notes.html#ref-R16-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S2 actual operator navigation
Synthetic read-only browser preview printer, panel-portrait; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R25-S2-F1: Prusa home Preheat available.; R25-S2-F7: Return to home, Preheat focus.. See docs/research/shift-notes.html#ref-R25-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S5 actual operator navigation
Synthetic read-only browser preview printer, wide; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R25-S5-F1: Home Control available.; R25-S5-F6: Back restores Control focus.. See docs/research/shift-notes.html#ref-R25-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S6 actual operator navigation
Synthetic read-only browser preview printer, small-panel; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R25-S6-F1: Prusa Home shows Idle; Control available.. See docs/research/shift-notes.html#ref-R25-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S8 actual operator navigation
Synthetic read-only browser preview printer, esp-square; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R25-S8-F1: Home Info accessible.; R25-S8-F6: Back restores Info.. See docs/research/shift-notes.html#ref-R25-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S15 actual operator navigation
Synthetic read-only browser preview printer, 1080p; staged YAML SHA-256 668d96b794efbde7d4f5687c2b5ba9f11426e0e030e57903b7599a8cb1830aec. R25-S15-F1: Prusa Home Idle.; R25-S15-F6: Home restored.. See docs/research/shift-notes.html#ref-R25-S15, exact trace and actual capture. No production change or physical qualification.

- 2026-12-25 R25-S6-R1: corrected read-only test title (actual Cooling fan). Actual Prusa home → Control → fan → Back → Home, unknown cooling, output permission denied, five presets confirmed disabled; 15 allowed telemetry requests, no unexpected wire. 10.512s browser elapsed. Original failed assertion retained; no source layout or machine change. [Review proof](file:///home/arthur/dev/smoothieware/smoothie-control/docs/research/shift-notes.html#ref-R25-S6-R1).
