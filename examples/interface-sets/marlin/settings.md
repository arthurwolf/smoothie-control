# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `marlin-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `37bb87bdcb33fcb1f6e4e26e1d556ff2228cf13892018c27e481ecfb193e1563` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `navigate` (112), `container` (51), `text` (9), `back` (7), `icon` (7), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Health`, `Machine health`, `Connection`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `All tasks`, `Detect machine`, `Interface preferences`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Info screen > [Settings] Settings and information
- Info screen > [Menu] Main > [Configuration] Configuration > [More controls] More controls > [Settings] Settings and information

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/connection-alt.yaml`, `shared/device-v1/responsive/interfaces.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`, `shared/gestures-v1/settings.yaml`, `shared/machine-v1/common/workspace-guide.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/machine-settings.yaml`, `shared/machine-v1/connection/console.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+978/−0).
- 2026-10-19 · `5528d2f5` · Add shared SD device-screen library and fix ESP32 startup, storage and debug issues (+159/−39).
- 2026-11-07 · `8230f207` · Examples and documentation: interface sets, shared screens, UI manual, research, plans (+60/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+42/−42).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+126/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3228/−467).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+144/−384).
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

Catalogue case 204. The 800×480 Settings and information hub already has meaningful Panel and connection and Machine and tools columns, all visible in this non-Pi sample. The round view reaches Detect machine, whereas 256×144 and 640×172 show only the top of Special presses after the first pairs and two full-width rows. Those partial rows are consistent with continuous scrolling, not necessarily damage. The bar has width available for additional pairs. Proposal 1: scroll_area · revise | n5 | Retain one vertical sizing:fill viewport with an explicit accessible region name and fade:false unless the overlay is proven harmless at both ends. Verify or improve the actual runtime overflow affordance. On the bar pair further short destinations within that single list, retaining logical order, full-width long captions and fixed rails. Do not create separate scrolling columns. | n5 already uses scroll_area with fade:false. Enabling fade adds an unconditional 20 px bottom canvas which can obscure focused labels, particularly on 144p, and does not create a scrollbar. Proposal 2: section · accept | panel_links.title / machine_links.title | Use two noncollapsible sections with gap small and rule false on 800×480, retaining the current columns. On compact roots add the machine-group boundary at the first machine link without repeating the page heading. Keep both Pi-only entries in their current capability branch. Distinguish the interface chooser from Interface preferences with verified destination-matching labels and symbols. | Makes the difference between panel configuration and machine work explicit without hiding links; compact group headers cost a little scroll space. Proposal 3: divider · additional | compact boundary before n16 All tasks | If a full section heading costs a useful row, trial a small labeled horizontal divider naming Machine and tools at the first machine destination, without introducing a second page title or focus stop. | Provides a compact scan landmark between panel settings and machine operations. Checks/uncertainties: Test capabilities.target_pi true, false and absent. Ethernet and Raspberry Pi Login must appear and disappear together without orphan gaps or residual focus. | Check both entry histories, keyboard/encoder/button traversal through Diagnostics, swipe and wheel scrolling, activation, return and resizing. Keep Stop and Back outside the body. | Verify Interface opens the shared chooser rather than activating an interface; Interface preferences, Input capabilities and Special presses retain separate targets. Manual console and Detect machine only navigate. | Inspect 11 px pins, physical key gutters, long translated Tools and coordinates and light/dark boundaries. | Pi-specific rows and their native destinations are not shown. Historical settings accordion would hide frequently used routes and risks unsupported triangle glyphs; fieldset, radio, PIN, date and time controls have no corresponding editable value on this hub.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Readable settings list but small scroll indicator rests directly above footer after Special presses. recommendation: Reserve separate scroll affordance and consider grouping for short square panels.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/settings.yaml 15 15.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/settings.yaml 15 10.7 x 3.7

### Historical comparison or proposal — panel-random-check.html #s14
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s14). Historic evidence; reconcile actual current revision before acting.

Settings and information: Identical · 0 pixels changed (0.00%) The visible settings rows match. Changes farther down the list would require scrolling to see.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-814494bec416d1a9a42a8a96
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-814494bec416d1a9a42a8a96). Historic evidence; reconcile actual current revision before acting.

marlin/settings.yaml: settings.yaml · synthetic-connected-idle-v1 Observed: Readable settings list but small scroll indicator rests directly above footer after Special presses. Recommendation: Reserve separate scroll affordance and consider grouping for short square panels.

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/marlin/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings and machine health Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3f04d70ef5c1f411ebcbd26c897fb183a4e2fe0499e4067fb5374b22869e8898`). The header truncates. Machine health, Wi-Fi setup and Choose interface fit. Additional settings are below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `7c29d91a82dd31efa14ce692ae89850eb8c416d1d08db0ecb1d7eec807f0f08d` for marlin. The settings links through Machine configuration fit. Manual console begins at the lower scroll edge, with Back and Stop visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `2ca0e28548ccb2243fd2980d791525d5c9ccf4c91682e02e4817a3774b5de19b` for marlin. Four settings destinations fit above the scroll cue. Back and Stop remain visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R21 astra-203-1: paired settings links
Trial a transparent, equal-width row for Display and sound / Input capabilities on bar and applicable wide layouts. Actual read-only fixture: both routes open, Back restores origin focus, Home return verified. Wide roots deliberately unchanged as negative controls. No Pi-specific, locale or all-input tests. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline 37bb87bdcb33fcb1f6e4e26e1d556ff2228cf13892018c27e481ecfb193e1563; draft ebd0a6eba67f33aad4f9fab9f52c994de5c1e26600d31e9a5676d7465db818a6. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r21-astra-203-1).
