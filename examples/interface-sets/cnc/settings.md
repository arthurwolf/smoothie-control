# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `cnc-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `navigate` (112), `container` (51), `text` (9), `back` (7), `icon` (7), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Health`, `Machine health`, `Connection`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `All tasks`, `Detect machine`, `Interface preferences`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- CNC operating modes > [Settings] Settings and information
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Settings] Settings and information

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
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+29/−53).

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

Catalogue case 96. The 800×480 Settings and information view already has useful parallel Panel and connection and Machine and tools groups, with all 13 non-Pi destinations visible. The round view reaches Detect machine; 256×144 and 640×172 show part of Special presses at a scroll boundary. That is not proof of a clipped control. The bar has ample horizontal space but very little body height. Interface and Interface preferences lead to different tasks. This is a navigation hub, not an editable settings form. Proposal 1: scroll_area · revise | n5 | Retain or consolidate to one labeled vertical fill viewport per overflowing root, fade false, with the engine's continuation indication clear of row text. Keep the two wide columns in one natural-height content group and the shell outside. Preserve stable entry IDs and positions through filtering. | n5 already uses scroll_area in at least one variant. Its fade is a fixed 20px overlay, not conditional on remaining overflow; there is no scrollbar prop. Proposal 2: section · accept | panel_links.title; machine_links.title | Use noncollapsible sections with short titles, small gap and no redundant inner rule on wide roots. Keep links in their existing logical order and improve surface boundaries in both themes. Distinguish the interface chooser from jog preferences with concise destination-consistent labels after verifying arrivals. On compact roots do not add a second introduction above Health; introduce the machine group at its boundary if space permits. | Clarifies group membership without imposing an accordion or losing the first actionable row. Proposal 3: panel · revise | Panel and connection; Machine and tools | Keep the 800 split. On 640 trial ordered pairs of short links in stretch row stacks with grow 1, basis 0 and measured minima, particularly Display and sound/Input capabilities. Keep long and conditionally unpaired rows full width. If using panel for the columns, explicitly establish content height and one vertical overflow owner. Refit pinned peers together. | A row panel adds a growing, basis-zero wrapper and defaults to clip. Inside a vertical scroller this does not guarantee a natural height or correct wrapping. Two fully independent columns can also complicate physical traversal. Proposal 4: divider · additional | Boundary before All tasks in compact variants | Where the two wide headings are omitted, trial a small horizontal separator at the group boundary only, with no focus or additional heading above Health. | Identifies the change from panel setup to machine tasks without hiding a destination behind an accordion. Checks/uncertainties: Check both entry histories, all push targets, Pi-only Ethernet and Raspberry Pi Login with target_pi true/false, and the different chooser versus preferences arrivals. | Compare visible complete targets on 800×480, 360 round, 256×144 and both bar orientations with long translations and key gutters. | Traverse to Diagnostics by touch, wheel and supported physical inputs; return, resize and restore the correct focus and scroll. No requests from the hub. | The full wrapper hierarchy, runtime scroll indicator behavior and Pi-specific populated layout are not supplied. Historical accordion and fieldset proposals offer no demonstrated advantage over visible navigation groups.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/settings.yaml 15 15.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/settings.yaml 15 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/cnc/settings.md). Historic evidence; reconcile actual current revision before acting.

# CNC Settings and information Historical default-theme browser replay of `settings.yaml` with the synthetic CNC profile. The [capture matrix](browser-capture-matrix-2.md) records the original scene hashes at 256×144, 360×360 round and 1280×720. Initial links are readable and the title fits both rectangular sizes. Round truncates the title. The old scroll indicator covers Workspace guide in the compact frame and touches Special presets on round. Open the lower sections and test navigation separately. Current indicator and title evidence is tracked in the [shared findings](../shared-causes.md). Other themes, native rendering and physical input remain open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S2 actual operator navigation
Read-only synthetic cnc, esp-round; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R13-S2-F2: Settings initially displays the upper controls and a downward scroll indication.; R13-S2-F3: Actual wheel input exposes Diagnostics and an upward scroll indication.; R13-S2-F7: Back restores the scrolled Settings position and Diagnostics selection.. See docs/research/shift-notes.html#ref-R13-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S2 actual operator navigation
Read-only synthetic cnc, 1440p; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R14-S2-F2: Settings divides panel/connection and machine/tools into columns with extensive unused area below.; R14-S2-F6: Back restores Diagnostics selection.. See docs/research/shift-notes.html#ref-R14-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S3 actual operator navigation
Read-only synthetic cnc, long-bar-portrait; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R14-S3-F2: The tall Settings list fits all visible entries.; R14-S3-F4: Back restores Display and sound focus.. See docs/research/shift-notes.html#ref-R14-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S1 actual operator navigation
Read-only synthetic cnc, panel-portrait; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R15-S1-F2: Settings fits the diagnostic destination.. See docs/research/shift-notes.html#ref-R15-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S2 actual operator navigation
Read-only synthetic cnc, esp-square; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R15-S2-F2: Settings starts with the top controls.; R15-S2-F3: Wheel reveals lower settings.; R15-S2-F4: Second wheel reveals Diagnostics.. See docs/research/shift-notes.html#ref-R15-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S14 actual operator navigation
Read-only synthetic cnc, panel-portrait; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R15-S14-F2: Settings exposes Diagnostics.; R15-S14-F8: Back restores Diagnostics.. See docs/research/shift-notes.html#ref-R15-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S15 actual operator navigation
Read-only synthetic cnc, esp-square; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R15-S15-F2: Settings opens at top.; R15-S15-F3: Wheel reveals middle Settings items.; R15-S15-F4: Second wheel exposes Diagnostics.; R15-S15-F10: Back restores lower Settings scroll and Diagnostics.. See docs/research/shift-notes.html#ref-R15-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S6 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R17-S6-F2: Settings presents Panel and connection navigation.; R17-S6-F5: Actual Back returns to Settings or Home.; R17-S6-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S10 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R17-S10-F2: Settings presents Panel and connection navigation.; R17-S10-F5: Actual Back returns to Settings or Home.; R17-S10-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S15 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R17-S15-F2: Settings shows local panel preferences.; R17-S15-F5: Actual Back returns to Settings or Home.; R17-S15-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R18-S1-F2: Settings with Wi-Fi.; R18-S1-F9: Settings restored.. See docs/research/shift-notes.html#ref-R18-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S5 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R18-S5-F2: Settings with local Wi-Fi.; R18-S5-F6: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S9 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R18-S9-F2: Settings with local Wi-Fi.; R18-S9-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R20 astra-95-3: paired settings links
Trial a transparent, equal-width row for Display and sound / Input capabilities on bar and applicable wide layouts. Actual read-only fixture: both routes open, Back restores origin focus, Home return verified. CNC wide deliberately unchanged. Plotter wide labels tight; no overall page height reduction. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b; draft 6072d8d0e0cad822a3ae9c185e8578cf91b04f408a05d2adde3bf60b299801c0. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r20-astra-95-3).

### 2026-12-25 · R21 R21-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R21-S1-F2: Settings has Detect machine.; R21-S1-F5: Back to Settings.. See docs/research/shift-notes.html#ref-R21-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S12 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R21-S12-F2: Settings.; R21-S12-F3: Scroll reveals All tasks.; R21-S12-F8: Back to Settings.. See docs/research/shift-notes.html#ref-R21-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S12 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R22-S12-F2: Settings.; R22-S12-F7: Settings.. See docs/research/shift-notes.html#ref-R22-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S5 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R24-S5-F2: Settings Health visible; Detect machine partly clipped.. See docs/research/shift-notes.html#ref-R24-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S6 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R24-S6-F2: Settings Health link is reachable. Detect machine partly clipped.; R24-S6-F7: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S7 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R24-S7-F2: Settings Health link is reachable. Two-column layout spans wide canvas.; R24-S7-F7: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R24-S13-F2: Settings Health link is reachable. Stop label clipped.; R24-S13-F7: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S10 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R25-S10-F2: Wide Settings shows both lists; no Ethernet option.; R25-S10-F3: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F4: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F5: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F6: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F7: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F8: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F9: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F10: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F11: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F12: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F13: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F14: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F15: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F16: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F17: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F18: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F19: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F20: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F21: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F22: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F23: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F24: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F25: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F26: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F27: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F28: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F29: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F30: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F31: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F32: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F33: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F34: Scroll attempt; screenshot identical, Ethernet route absent by source platform gate.; R25-S10-F35: Blocked endpoint remains Settings; no Ethernet route.. See docs/research/shift-notes.html#ref-R25-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 7a11e74d1fbb00890624f1fe448a2c67f5b042e3a975f6dcb882121deea9583b. R25-S13-F2: Settings first page; All tasks below.; R25-S13-F3: Scroll reveals All tasks.; R25-S13-F8: Back focus restored to All tasks.. See docs/research/shift-notes.html#ref-R25-S13, exact trace and actual capture. No production change or physical qualification.
