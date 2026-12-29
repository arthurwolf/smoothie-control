# Plot workflow — screen design history

**Source:** [home.yaml](home.yaml) · ID `plotter-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The start screen of this interface, showing machine state and the main tasks. Check that the most frequent actions are obvious.

- Root kind: `container`.
- Component/node kinds in current source: `container` (126), `text` (100), `button` (49), `navigate` (49), `icon` (7), `line` (6), `canvas` (2).
- Current visible labels from authored roots (sample, not a render): `Plot workflow`, `Plotter`, `MACHINE STATE`, `Waiting for status`, `Static plotter illustration, not a live preview`, `Prepare`, `Files`, `Files on the controller`, `Job`, `Current job`, `Move`, `Move axes`, `X position`, `Y position`, `Z position`, `A position`.
- Addressable binding references (sample): `(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for status" : text(machine.machine_state)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Plot workflow is the start screen of this interface.

Outgoing authored navigation targets (sample): `drawing-preflight.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `job.yaml`, `shared/machine-v1/common/motion.yaml`, `settings.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1424/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+3/−1).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3479/−739).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+61/−177).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1622/−527).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+33/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+34/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1312/−549).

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

Catalogue case 222. The 800×480 Plotter entry shows Idle and a small static diagram above four otherwise balanced task cells, whose icons are tiny relative to the captions. XYZ values 10/20/30 mm occupy the first observation row. At 360 these are XY plus Z; at 256×144 no usable value is visible, and 640×172 exposes XYZ with further content below. Active and inactive Job buttons have different IDs, which risks losing focus on transitions. Settings is visible at the bottom on wide, round and micro roots but not initially on the bar. Proposal 1: heading · revise | n4 / Plotter | Use a verified configured name through heading.bindings.text only on fitting regular roots, with the original home icon and Plotter fallback. Keep primitive rotated and compact title nodes where required. Verify one controller-required entry extension rather than adding recovery copy to this page. | The configured display-name binding is not identified; heading has no text_rotation or short_text prop and its title is limited to 80 characters. Proposal 2: status_bar · revise | n9 / n10 / n6 | Use a centered foreground machine-state text with consistent handling of missing, empty and unknown casing and verified freshness. Reserve separate job status where needed, replacing decorative space before reducing primary targets. Keep one stable Job button per root with conditional styling where supported, or explicitly reconcile focus between variants. Show running percent only when known, non-null, in range and in percent units. | status_bar uses a micro/caption role, its text is not centered and its end group shares free width. It would demote the existing prominent machine state. Duplicate Job nodes do not inherently preserve focus. Proposal 3: label · revise | n20–n36 | Retain exact centered primitive text in measured equal-width axis cells, using safe metric roles and one verified frame heading. Require known evidence for every numeric branch. Use controller_length only with a verified human unit mapping; otherwise distinguish Unit unavailable, Stale and No reading. Filter by established configuration, not missing observations. | label cannot guarantee centered text or adapt its internal value role to a long signed number. The current controller_length fallback bypasses validity and strips units. Proposal 4: stack · accept | Prepare / Files / Job / Move | Retain the 2×2 order and equal growth. Refit icon and text as a group, choosing inline layouts on short rows. On 144p reclaim redundant vertical padding and try a compact primary-axis line before secondary content; preserve a visible Settings route on the bar. | Uses space for meaningful readings and recognizable symbols rather than an almost invisible icon above a caption. Proposal 5: scroll_area · accept | X position / A position | Use one bounded area for genuinely overflowing configured readings, starting with complete primary axes, retaining a cue for secondary rows. Keep task actions, Settings and Stop accessible, without nesting scrolling containers. | Exposes missing compact-panel information without arbitrary pagination. Checks/uncertainties: Check configured identity, XY-only, XYZ, optional rotary axes, stale retained controller_length, zero and large signed values on all four sizes. | Exercise running, starting, Hold, paused, resuming, cancelling, suspended and missing progress while Job stays focused. No duplicated target or restart. | Verify Prepare, Files without injected pick argument, Job, shared motion.yaml and Settings pushes, Stop navigation, root Back/Home policy and recovery blocking without replay. | Check secondary passive-list reading by physical controls as well as touch, resize and return. | Name source, coordinate-frame metadata and live-state freshness contract are not shown. The historical home navigation rails, drawer, carousel, FAB and clock would displace working tasks or introduce unverified state.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/home.yaml 4 33.6 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/home.yaml 6 23.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/home.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/home.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch plotter/home.yaml 2 52.4 x 6.1

### Historical comparison or proposal — shift-notes.html #iris-screen-7903aedf1cdc95a8722d5fa5
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-7903aedf1cdc95a8722d5fa5). Historic evidence; reconcile actual current revision before acting.

Tall narrow dashboard is usable but degree wording is inconsistent: home.yaml → home.yaml · synthetic-connected-idle-v1 · light Observed: Four primary destinations fit vertically, followed by X/Y/Z/A readings and Settings. Some text sits close to left edges; Stop label truncated. No overlapping action observed. Recommendation: Keep the tall stacked layout. Standardize units and use concise accessible navigation labels; test 172-width edge padding and preserve each target. No defect inferred for individual device capability. Component: footer · candidate; compact navigation. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-1fb60adb5900f47ee509edac
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-1fb60adb5900f47ee509edac). Historic evidence; reconcile actual current revision before acting.

Plotter scroll hint almost hides beneath Settings: home.yaml → home.yaml · synthetic-connected-idle-v1 Observed: The three visible position cards fit. A tiny clipped downward indicator at the bottom of the position area suggests further content, but visually reads as a stray mark against the Settings bar. State indicator icon at top right is unlabeled. Recommendation: Give the position group a deliberate overflow affordance or fit all eligible axes; compare short geometry before adding content. Component: key_value. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/plotter/home.md). Historic evidence; reconcile actual current revision before acting.

# Plotter home Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `87df1e9978cd482bfac8da01879bbf03a0341a9bb916c6718f99f8203e8b9acc`. The four primary actions fit with their icons and the title remains readable. The first position values reach the ellipsis-free scroll boundary and are partly hidden. Verify focus reveal with plotter-specific data. This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open. ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The secondary position row is only partly visible above the fixed footer. The scroll hint shares its edge in this historical capture. Recheck with the shared scroll repair. No machine action was used. Capture SHA-256 `da6c32d1b04f8c89805fda19742c6e501d8728380704615f53770dd7df95ec45`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. All primary actions fit. The lower position values extend below the initial scroll window. No machine action was used. Capture SHA-256 `28ebd5d21fb390298c59ac05993627e8a32583527a6531cd0e80be693df34502`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. Primary actions and the fixed footer are visible. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `66fc161c2623d5edfa3110eff040d85d602b0bdc7028500c7db871569c993243`. ## Rebuilt compact themes Compared 256×144 initial browser renders for Light, Cyberpunk and Blueprint with a synthetic connected controller. The primary actions stay readable. The lower position cards meet the scrolling boundary in all themes. The marker now occupies a separate gutter. Interaction and long-content states remain open. - Light JPEG SHA-256 `3dfca26e012a5fad9f8fce4685724cfd5534915729f2f71d4a4d9021637642f3` - Cyberpunk JPEG SHA-256 `ac5df2a8a8d9ab5d7f534f0388e883ecd1a9f31cbb7134fb93e4dc9137c57244` - Blueprint JPEG SHA-256 `3a2e72d36447de96fed9b79be7cca86c26536b290ac763daa4f22e60f1b9b4a6`

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S6 actual operator navigation
Read-only synthetic plotter, panel-portrait; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R13-S6-F1: Home fits Prepare, Files, Job and Move with X/Y position.; R13-S6-F7: Home restores Prepare focus.. See docs/research/shift-notes.html#ref-R13-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R13 R13-S9 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R13-S9-F1: Plotter Home gives X/Y and four touch targets.; R13-S9-F7: Home restores Prepare focus.. See docs/research/shift-notes.html#ref-R13-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S9 actual operator navigation
Read-only synthetic plotter, small-panel; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R14-S9-F1: Plotter Home has clear X/Y and primary actions.; R14-S9-F7: Back highlights Settings on Home.. See docs/research/shift-notes.html#ref-R14-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S10 actual operator navigation
Read-only synthetic plotter, portrait-hd; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R14-S10-F1: Tall panel devotes most height to four primary actions.; R14-S10-F5: Back highlights Settings.. See docs/research/shift-notes.html#ref-R14-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S7 actual operator navigation
Read-only synthetic plotter, vga; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R15-S7-F1: Plotter Home shows XY.. See docs/research/shift-notes.html#ref-R15-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S8 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R15-S8-F1: Round plotter Home has the main tiles and XY.. See docs/research/shift-notes.html#ref-R15-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S20 actual operator navigation
Read-only synthetic plotter, vga; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R15-S20-F1: Home shows XY.; R15-S20-F10: Home restores Settings.. See docs/research/shift-notes.html#ref-R15-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S21 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R15-S21-F1: Round Home shows plotter and XY.; R15-S21-F7: Home highlights Settings.. See docs/research/shift-notes.html#ref-R15-S21, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S8 actual operator navigation
Read-only synthetic plotter, long-bar-portrait; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R16-S8-F1: Tall Plotter Home with stacked controls.; R16-S8-F6: Plotter Home restored.. See docs/research/shift-notes.html#ref-R16-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S9 actual operator navigation
Read-only synthetic plotter, 144p; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R16-S9-F1: Selected family Home.. See docs/research/shift-notes.html#ref-R16-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S20 actual operator navigation
Read-only synthetic plotter, 144p; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R16-S20-F1: Tiny Plotter Home.; R16-S20-F10: Home restored.. See docs/research/shift-notes.html#ref-R16-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S4 actual operator navigation
Disconnected browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R17-S4-F1: Connection gate covers Home; controller not connected.; R17-S4-F2: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F3: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F4: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F5: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F6: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F7: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F8: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F9: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F10: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F11: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F12: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F13: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F14: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F15: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S4-F16: Blocked at the still-open connection gate.. See docs/research/shift-notes.html#ref-R17-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S9 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R17-S9-F1: Family Home on selected panel.; R17-S9-F12: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S14 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R17-S14-F1: Selected panel Home, connected only to the synthetic telemetry fixture.; R17-S14-F2: Actual scroll exposes intended control without activating it.; R17-S14-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S4 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R18-S4-F1: Plotter Home.; R18-S4-F2: Actual scroll to Settings.; R18-S4-F9: Home restored.. See docs/research/shift-notes.html#ref-R18-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S8 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-portrait; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R18-S8-F1: Selected family Home.; R18-S8-F13: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S11 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R18-S11-F1: Selected family Home.; R18-S11-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S13 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R18-S13-F1: Short horizontal Plotter Home.; R18-S13-F2: Scroll reveals Settings.; R18-S13-F12: Home restored.. See docs/research/shift-notes.html#ref-R18-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S15 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-portrait; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R18-S15-F1: Tall Plotter Home.; R18-S15-F13: Home restored.. See docs/research/shift-notes.html#ref-R18-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R19-S3-F1: Plotter home with XY.. See docs/research/shift-notes.html#ref-R19-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S9 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R19-S9-F1: Square home, XY.; R19-S9-F8: Home.. See docs/research/shift-notes.html#ref-R19-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S12 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R19-S12-F1: Horizontal long-bar plotter idle.; R19-S12-F6: Home.. See docs/research/shift-notes.html#ref-R19-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S4 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R20-S4-F1: Idle plotter home.. See docs/research/shift-notes.html#ref-R20-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S8 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R20-S8-F1: Idle plotter home.; R20-S8-F14: Home.. See docs/research/shift-notes.html#ref-R20-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S11 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R20-S11-F1: Portrait home 25%.; R20-S11-F6: Home.. See docs/research/shift-notes.html#ref-R20-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S16 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R20-S16-F1: Long-bar home reports 25%.. See docs/research/shift-notes.html#ref-R20-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S19 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R20-S19-F1: Home reports job 25%.. See docs/research/shift-notes.html#ref-R20-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S22 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R20-S22-F1: Home 25%.. See docs/research/shift-notes.html#ref-R20-S22, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S2 actual operator navigation
Synthetic read-only browser preview plotter, panel-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R21-S2-F1: Idle plotter with XY.; R21-S2-F9: Home.. See docs/research/shift-notes.html#ref-R21-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S3 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R21-S3-F1: Portrait plotter idle.. See docs/research/shift-notes.html#ref-R21-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S6 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R21-S6-F1: Square plotter home.; R21-S6-F7: Home.. See docs/research/shift-notes.html#ref-R21-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S8 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R21-S8-F1: Portrait plotter home.; R21-S8-F6: Home.. See docs/research/shift-notes.html#ref-R21-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S13 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R21-S13-F1: Long-bar plotter home.; R21-S13-F6: Home.. See docs/research/shift-notes.html#ref-R21-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S2 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R22-S2-F1: Square plotter home.; R22-S2-F6: Home.. See docs/research/shift-notes.html#ref-R22-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S8 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R22-S8-F1: Long-bar plotter home.; R22-S8-F6: Home.. See docs/research/shift-notes.html#ref-R22-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S13 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R22-S13-F1: Square plotter home.. See docs/research/shift-notes.html#ref-R22-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S19 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R22-S19-F1: Square plotter home.; R22-S19-F11: Home.. See docs/research/shift-notes.html#ref-R22-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R23-S3-F1: Home shows running and Job 25%. Stop label is ellipsized.; R23-S3-F9: Home shows running and Job 25%. Stop label is ellipsized. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R24-S3-F1: Home accurately reflects the synthetic machine state.; R24-S3-F10: Home accurately reflects the synthetic machine state. Focus restored.. See docs/research/shift-notes.html#ref-R24-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S8 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R24-S8-F1: Home shows reported controller state and visible navigation.; R24-S8-F6: Home shows reported controller state and visible navigation. Returned from job.. See docs/research/shift-notes.html#ref-R24-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S12 actual operator navigation
Synthetic read-only browser preview plotter, small-panel; staged YAML SHA-256 7b17ae84e01af36eaf26f7ce9d4424e48e63d3d929cd7b294bad2fd289ff7e4a. R25-S12-F1: Plotter Home Idle.. See docs/research/shift-notes.html#ref-R25-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · M189–M191 active-job browsing and denial confinement
12/12 actual native lathe/plotter paths return Home with Stop visible and no refusal. Active selection disabled before request; synthetic idle-to-active selection refusal intercepted in isolation only. Compact inspection lacks reason, tiny denial line clipped; isolated heading restores browse-only/denied visible in 8/8 compact cases with Select and Stop unchanged. Round Home Current job remains clipped; owner/pixel review open. [Evidence and exact proposal](../../../docs/research/shift-notes-iris-20261224/M189-M191-ACTIVE-FILE-BROUSING-20261229.json). No source adoption.

### 2026-12-29 · M190 active-job priority on compact Home
Round 240 Current job was clipped while Files visible. V1 serialization rejected by native parser; v2 changed a nonwinning round variant and was ineffective. V3 exact max-width319 variant orders active Job first, Files second, Prepare third, preserving idle order. 8/8 active journeys on 240 round and 172 tall: Job and Files fully visible, Stop preserved; Prepare focus fully visible; other sizes unchanged. [Evidence and exact proposal](../../../docs/research/shift-notes-iris-20261224/M190-ACTIVE-JOB-PRIMARY-20261229.json). No owner adoption or compositor validation.
