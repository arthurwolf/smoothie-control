# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `plotter-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `navigate` (112), `container` (51), `text` (9), `back` (7), `icon` (7), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Health`, `Machine health`, `Connection`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `All tasks`, `Detect machine`, `Interface preferences`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Plot workflow > [Settings] Settings and information
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Settings] Settings and information

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/connection-alt.yaml`, `shared/device-v1/responsive/interfaces.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`, `shared/gestures-v1/settings.yaml`, `workspace-guide.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/machine-settings.yaml`, `shared/machine-v1/connection/console.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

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

Catalogue case 231. The 800×480 plotter settings view already has a useful two-column organization with six machine links and short paired panel links. At 360 the visible list reaches Detect machine. At 256×144 and 640×172 Special presses crosses the scroll edge after the initial pairs. The task is navigating to device settings, machine diagnostics or plotter All tasks, not editing those values inline. Preserve the working wide arrangement and improve compact discovery without adding another navigation state. Proposal 1: scroll_area · accept | n5 | Use one fill-height vertical viewport across the catalogue with an accessible region label and visible overflow cue. Enable fade only if it does not obscure focused entries, otherwise retain a clear scrollbar. Keep Back/Home/Stop outside, and preserve logical focus by destination when Pi links appear. | Makes offscreen machine utilities discoverable without page controls or shrunken labels. Proposal 2: section · accept | panel_links.title / machine_links.title | Use noncollapsible sections with small gaps, no redundant rule and the existing category titles on wide roots. On compact lists use a short Machine and tools heading at the actual group boundary, avoiding a duplicate initial heading that would push Health down. Keep all existing route arguments and conditions. | Distinguishes interface selection from machine preferences and diagnostics without hiding full lists. Proposal 3: panel · revise | Health / Connection / Display and sound / All tasks | Use a natural-height row of two equal-width non-scrolling section columns at 800 with explicit measured minima and no extra panel padding. On the bar trial additional paired short cells in the same logical sequence, retaining full-width rows for long labels. Keep compact roots single-column after the first pairs. Use an admitted input-device icon only after confirming its destination and asset, and remeasure pinned peers. | panel expands into a zero-basis growing root and an inner shrinking container; within scroll_area this can suppress natural content height. Two independently filling panels also cannot establish a shared traversal order automatically. An input-specific asset is not identified. Checks/uncertainties: Exercise capabilities.target_pi true, false and missing; verify Ethernet and Raspberry Pi Login appear only in the Pi branch and disappear without blank rows or hidden focus. | Check both histories from Plot workflow and More controls. All tasks must resolve local workspace-guide.yaml, not the printer shared guide; Interface, Interface preferences, discovery and console retain their separate pushes. | Traverse through Diagnostics by swipe, wheel, rotary, joystick, two-button and keyboard controls, checking full focus reveal, fixed exits, Back and resize restoration. | Measure long translated captions, section title clearance, keyboard gutters, normal/disabled/focused edges and fade:false versus any proposed cue at the last row. | Pi-specific geometry and physical navigation are not shown. The historical accordion would introduce disclosure controls and hide working links. A fieldset, radio group, keyboard, PIN or picker would imply editable settings not owned here. The supplied scroll mark does not establish actual end-of-list behavior.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Seven options fit, but a tiny downward cue is pressed immediately above the footer; round boundary limits useful space. recommendation: Reserve a visible scrolling affordance above the anchored footer; check lower settings with real scroll and focus.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/settings.yaml 15 15.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/settings.yaml 15 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/plotter/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings and machine health Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7d71e30f0185d11f9b3ae614701a8507431e127cf7607e32a7762e00e34fa16c`). The header truncates. Machine health, Wi-Fi setup and Choose interface fit. Additional settings are below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact observation and editor review 256×144 engine viewport, retained browser preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/settings.md#historical-compact-observation-and-editor-review). No control was activated. JPEG SHA-256 `f9e8af012109556183f953b530b4854d865f7126dfbcca0b4cd0d1841ae4abac`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `f1f97cd86f4f84fc855fd58e3c98dbbfb6deb2c20590c02e1e376101e5a6bf06` for plotter. The settings links through Machine configuration fit. Manual console begins at the lower scroll edge, with Back and Stop visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S9 actual operator navigation
Read-only synthetic plotter, small-panel; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R14-S9-F2: Settings shows the first entries and a partially visible next one at the scroll boundary.; R14-S9-F6: Back highlights Connection.. See docs/research/shift-notes.html#ref-R14-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S10 actual operator navigation
Read-only synthetic plotter, portrait-hd; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R14-S10-F2: Settings has two compact grouped columns and a large unused region.; R14-S10-F4: Back highlights Interface.. See docs/research/shift-notes.html#ref-R14-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S7 actual operator navigation
Read-only synthetic plotter, vga; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R15-S7-F2: Settings opens with more items below.; R15-S7-F3: Wheel reveals Diagnostics.. See docs/research/shift-notes.html#ref-R15-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S8 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R15-S8-F2: Settings shows Connection.. See docs/research/shift-notes.html#ref-R15-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S20 actual operator navigation
Read-only synthetic plotter, vga; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R15-S20-F2: Settings upper rows.; R15-S20-F3: Wheel reveals Diagnostics.; R15-S20-F9: Back restores lower Settings and Diagnostics.. See docs/research/shift-notes.html#ref-R15-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S21 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R15-S21-F2: Settings exposes Connection.; R15-S21-F6: Back highlights Connection.. See docs/research/shift-notes.html#ref-R15-S21, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S9 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R17-S9-F2: Settings presents Panel and connection navigation.; R17-S9-F6: Actual Back returns to Settings or Home.; R17-S9-F11: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S14 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R17-S14-F3: Settings shows local panel preferences.; R17-S14-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S4 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R18-S4-F3: Settings.; R18-S4-F8: Settings restored.. See docs/research/shift-notes.html#ref-R18-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S8 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-portrait; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R18-S8-F2: Settings with local Wi-Fi.; R18-S8-F12: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S11 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R18-S11-F2: Settings with local Wi-Fi.; R18-S11-F8: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R20 astra-230-3: paired settings links
Trial a transparent, equal-width row for Display and sound / Input capabilities on bar and applicable wide layouts. Actual read-only fixture: both routes open, Back restores origin focus, Home return verified. CNC wide deliberately unchanged. Plotter wide labels tight; no overall page height reduction. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7; draft 5fbde9da53fe1e4f9caf3ee92b8813621c47f7c3692558b194ae3f86873151db. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r20-astra-230-3).

### 2026-12-25 · R18 R18-S13 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R18-S13-F3: Settings.; R18-S13-F11: Settings restored.. See docs/research/shift-notes.html#ref-R18-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S15 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-portrait; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R18-S15-F2: Settings.; R18-S15-F12: Settings restored.. See docs/research/shift-notes.html#ref-R18-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S8 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R20-S8-F2: Settings.; R20-S8-F3: Scroll exposes All tasks.; R20-S8-F13: Settings.. See docs/research/shift-notes.html#ref-R20-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S6 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R21-S6-F2: Settings.; R21-S6-F3: Scroll reveals Detect machine.; R21-S6-F6: Back to scrolled Settings.. See docs/research/shift-notes.html#ref-R21-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S13 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R22-S13-F2: Settings.; R22-S13-F3: Scroll through Settings.; R22-S13-F4: Scroll to machine options.; R22-S13-F5: Diagnostics visible.. See docs/research/shift-notes.html#ref-R22-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S19 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R22-S19-F2: Settings.; R22-S19-F3: Scroll through settings.; R22-S19-F4: Scroll to machine options.; R22-S19-F5: Diagnostics visible.; R22-S19-F10: Settings.. See docs/research/shift-notes.html#ref-R22-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R24-S3-F2: Settings links visible; lower Stop caption clipped.; R24-S3-F9: Back to Settings; Health focus restored.. See docs/research/shift-notes.html#ref-R24-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S12 actual operator navigation
Synthetic read-only browser preview plotter, small-panel; staged YAML SHA-256 f71e6f94675349cbd2c664cdb5bb5a887058a519516b3ab1f97ec4f1983737e7. R25-S12-F2: Settings Special presses available; lower Detect machine clipped.. See docs/research/shift-notes.html#ref-R25-S12, exact trace and actual capture. No production change or physical qualification.
