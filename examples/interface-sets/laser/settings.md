# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `laser-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `navigate` (112), `container` (51), `text` (9), `back` (7), `icon` (7), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Health`, `Machine health`, `Connection`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `All tasks`, `Detect machine`, `Interface preferences`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Laser workflow > [Settings] Settings and information
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [Settings] Settings and information

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/connection.yaml`, `shared/device-v1/responsive/interfaces.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`, `shared/gestures-v1/settings.yaml`, `workspace-guide.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/machine-settings.yaml`, `shared/machine-v1/connection/console.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+978/−0).
- 2026-10-19 · `5528d2f5` · Add shared SD device-screen library and fix ESP32 startup, storage and debug issues (+159/−39).
- 2026-11-07 · `8230f207` · Examples and documentation: interface sets, shared screens, UI manual, research, plans (+60/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+42/−42).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+126/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3228/−467).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+137/−377).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−27).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+131/−13).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+30/−54).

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

Catalogue case 136. The 800×480 Laser settings hub already shows both groups and all visible non-Pi links, with a small unused area under Special presses. On the circle the compact list reaches Detect machine; micro and bar show Special presses crossing the scroll edge. These fragments are normal if focus reveals complete rows. The short bar has ample width for pairs beyond the first four links. This page navigates to settings and diagnostics; it does not directly edit configuration or authorize machine operations. Proposal 1: scroll_area · revise | n5 | Reuse a single labeled sizing:fill vertical viewport where needed. Keep natural-height group content, fade false and a runtime continuation cue clear of focused text. Retain fixed Back/Home/Stop and the existing bar rail. When Pi-only rows appear or disappear, restore focus to the same stable destination or a safe nearby entry. | The supplied n5 already uses scroll_area with fade false in at least one root. Its fade has no dynamic overflow test and the expansion always overlays the bottom 20px if enabled. A scrollbar is not a declared component prop. Proposal 2: section · accept | panel_links.title / machine_links.title | Use noncollapsible small-gap sections with rule off for the two existing categories on landscape. Keep them side by side where measured to fit. On narrow roots retain compact action-first placement and introduce the second section label at the natural category break, avoiding a second introduction above Health. | Clarifies device versus machine routes without forcing accordion interaction. Proposal 3: stack · accept | Display and sound through Diagnostics | On the bar use two equal-growth peers per row where measured labels fit, pairing Display and sound with Input capabilities and reflowing later short links within their groups. Keep long captions full-width as needed; keep the compact round and micro first pairs. Use consistent insets and button fitting across offscreen peers. | Uses unused horizontal room to expose more useful choices before scrolling. Proposal 4: divider · additional | Compact boundary between Special presses and All tasks | Compare a small noninteractive separator with the proposed second group heading when vertical clearance is tight. Use one boundary treatment, not both, and retain the filtered link order. | Separates panel settings from machine tasks without adding disclosure or pushing Health down. Checks/uncertainties: Test both Laser Home and More controls entry paths. Verify exact shared targets, particularly Interface versus Interface preferences, Connection versus Detect machine, local workspace-guide.yaml and the device settings routes. | Exercise target_pi true/false, long Raspberry Pi Login and Tools and coordinates labels and status changes while focused. Do not infer package activation from entry into the chooser. | Compare 800 split, 360 chord, micro and both bar orientations in light/dark and mirrored layouts. Count fully visible usable targets rather than row fragments. | Use touch, wheel, arrows, encoder, joystick and two buttons through Diagnostics, return from a selection and resize retaining position. No requests on hub navigation. | Pi-only layouts and real physical traversal are not shown. The historical settings accordion and fieldset proposals would add hidden groups or form semantics; neither improves these existing direct links without comparative evidence.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/settings.yaml 15 15.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/settings.yaml 15 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/laser/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `7d71e30f0185d11f9b3ae614701a8507431e127cf7607e32a7762e00e34fa16c` | [Reviewed frame](../plotter/settings.md) | Historical compact Laser browser replay JPEG SHA-256 `2de5cec302aba2bd1fdbdd58dc7d5be75e9e7f318b513c4bbeb88b694ab2b3dd`. Four destinations fit above the scroll cue and fixed footer. Historical desktop Laser browser replay JPEG SHA-256 `aa8b5ef8b6df14be1577b275f79d40b04927c42da17c78f1a8d8017d387f2812`. The settings menu and workspace guide are visible; the next item starts at the scroll edge.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S7 actual operator navigation
Read-only synthetic laser, long-bar-portrait; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R14-S7-F2: All Settings entries fit in one vertical list.; R14-S7-F6: Back restores Health focus.. See docs/research/shift-notes.html#ref-R14-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S5 actual operator navigation
Read-only synthetic laser, 144p; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R15-S5-F2: Settings shows top items and a scroll indicator.; R15-S5-F3: Wheel exposes middle items.; R15-S5-F4: Second wheel exposes Diagnostics.. See docs/research/shift-notes.html#ref-R15-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S6 actual operator navigation
Read-only synthetic laser, small-panel; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R15-S6-F2: Settings shows Health among the top items.. See docs/research/shift-notes.html#ref-R15-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S18 actual operator navigation
Read-only synthetic laser, 144p; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R15-S18-F2: Settings top rows.; R15-S18-F3: Wheel reveals middle rows.; R15-S18-F4: Second wheel reveals Diagnostics.; R15-S18-F8: Back restores Diagnostics at lower scroll.. See docs/research/shift-notes.html#ref-R15-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S19 actual operator navigation
Read-only synthetic laser, small-panel; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R15-S19-F2: Settings exposes Health.; R15-S19-F8: Back highlights Health.. See docs/research/shift-notes.html#ref-R15-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S8 actual operator navigation
Synthetic read-only browser preview laser, small-panel; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R17-S8-F2: Settings presents Panel and connection navigation.; R17-S8-F8: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S12 actual operator navigation
Synthetic read-only browser preview laser, long-bar-portrait; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R17-S12-F2: Settings shows local panel preferences.; R17-S12-F8: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S3 actual operator navigation
Synthetic read-only browser preview laser, esp-square; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R18-S3-F2: Settings.; R18-S3-F9: Settings restored.. See docs/research/shift-notes.html#ref-R18-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S7 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R18-S7-F2: Settings with local Wi-Fi.; R18-S7-F11: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S10 actual operator navigation
Synthetic read-only browser preview laser, 144p; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R18-S10-F2: Settings with local Wi-Fi.. See docs/research/shift-notes.html#ref-R18-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S14 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R18-S14-F2: Settings.; R18-S14-F14: Settings restored.. See docs/research/shift-notes.html#ref-R18-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S16 actual operator navigation
Synthetic read-only browser preview laser, 144p; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R18-S16-F2: Settings.; R18-S16-F11: Settings restored.. See docs/research/shift-notes.html#ref-R18-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R21 astra-135-3: paired settings links
Trial a transparent, equal-width row for Display and sound / Input capabilities on bar and applicable wide layouts. Actual read-only fixture: both routes open, Back restores origin focus, Home return verified. Wide roots deliberately unchanged as negative controls. No Pi-specific, locale or all-input tests. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb; draft f9ec448305aeba555cca01071e4bcafc9140e88e6c70bb0d8bdf208b0f650512. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r21-astra-135-3).

### 2026-12-25 · R19 R19-S15 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R19-S15-F2: Settings and information.; R19-S15-F12: Settings.. See docs/research/shift-notes.html#ref-R19-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S7 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R21-S7-F2: Two-column Settings.; R21-S7-F5: Settings.. See docs/research/shift-notes.html#ref-R21-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S4 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R24-S4-F2: Two-column settings lists clear, but text is small relative to available space.; R24-S4-F7: Back to settings; Connection focus restored.. See docs/research/shift-notes.html#ref-R24-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S11 actual operator navigation
Synthetic read-only browser preview laser, small-panel; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R24-S11-F2: Settings Health link is reachable.; R24-S11-F9: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S12 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R24-S12-F2: Settings Health link is reachable.; R24-S12-F7: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S14 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 3382c5332bff4141bc7346a7be28cfa1ce168aad14561c35bf52d7c1a865babb. R25-S14-F2: Settings All tasks visible.; R25-S14-F9: Back restores All tasks.. See docs/research/shift-notes.html#ref-R25-S14, exact trace and actual capture. No production change or physical qualification.
