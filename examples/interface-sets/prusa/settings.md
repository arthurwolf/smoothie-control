# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `prusa-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b85eaa3da46e93857cecac5bce16132bc64b8a8b8ea6d33eb22f9352d277601f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `navigate` (112), `container` (51), `text` (9), `back` (7), `icon` (7), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Health`, `Machine health`, `Connection`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `All tasks`, `Detect machine`, `Interface preferences`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Home > [Settings] Settings and information
- Home > [More controls] More controls > [Settings] Settings and information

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
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+143/−383).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−27).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+131/−13).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+28/−52).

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

Catalogue case 264. Prusa Settings uses the same readable landscape division into Panel and connection and Machine and tools, but its Connection link goes to connection-alt.yaml. At 800×480 the left side ends one row before Diagnostics on the right. At 360 round, Detect machine is the last complete visible entry; at 256×144 and 640×172 Special presses straddles the scroll boundary. This is a real long-menu task, not a reason to paginate or hide links under selectors. Proposal 1: scroll_area · revise | n5 | Keep one labeled vertical viewport, nonshrinking ordered content and the existing overflow cue. Leave fade disabled unless measured safe at the last row and on focus. Retain external title and exits, and verify independent history restoration. | The source already has a fade:false scroll_area; the component exposes no scrollbar flag, and its optional fade is a permanent bottom overlay. Proposal 2: section · accept | panel_links.title | Use plain noncollapsible sections for Panel and connection and Machine and tools on the wide root, with small gaps, no redundant rules and accurate accessible titles. Retain compact grouping without a repeated introductory line if it hides the first link. Check the naming distinction between Interface and Interface preferences against their destinations. | Clarifies which settings affect the panel versus the machine without requiring a tab switch. Proposal 3: stack · revise | Special presses | Trial an equal-width bar pair for Display and sound/Input capabilities and other adjacent fitting peers, retaining full-width fallbacks and order. At 800 first preserve aligned baselines across columns; distribute spare height only in a measured fitting layout with explicit child minima. Keep Pi overflow continuous, refit the pinned 11/14 peers with offscreen entries and add themed edges where necessary. | Growing rows inside section.content or scroll_area.content does not guarantee distribution of the outer spare height. Independent growth can also misalign the two columns. Checks/uncertainties: Check the exact 13 ordinary pushes plus Ethernet and Raspberry Pi Login only when capabilities.target_pi is true. Verify connection-alt.yaml, Interface chooser versus Interface preferences, Special presses, All tasks, console and Diagnostics separately. | Verify that the wide sections have collapsible:false, rule:false and gap:small if adopted. Compare with the already adequate titles; compact roots must not lose their first choices. | Use swipe, wheel, keyboard, encoder, joystick and two buttons to reach and open Diagnostics; return from both Home and More controls histories. Test Pi eligibility changing while focused, resize and dark/light, mirrored and translated captions. | Preserve the 640 rail, round chord insets and shell navigation. No menu choice should dispatch a machine request. | Populated Pi roles, scroll restoration and actual final-page geometry are unseen. No editable settings state supports the historical radios, dates, time or PIN controls on this hub.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: All visible categories, tools/coordinates, console and diagnostics fit on tall portrait with anchored footer. recommendation: Preserve consistent full-width action list and short health/connection rows.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/settings.yaml 15 15.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/settings.yaml 15 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-61b3eab904d21bef028ff3a1
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-61b3eab904d21bef028ff3a1). Historic evidence; reconcile actual current revision before acting.

prusa/settings.yaml: settings.yaml · synthetic-connected-idle-v1 Observed: All visible categories, tools/coordinates, console and diagnostics fit on tall portrait with anchored footer. Recommendation: Preserve consistent full-width action list and short health/connection rows.

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/prusa/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings and machine health Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4b5042f94c1d82dfaa1cf1a6c27011ea53e7a19dfc52f64379c1f5d97ddc15af`). The header truncates. Machine health, Wi-Fi setup and Choose interface fit. Additional settings are below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `786f42309e3826dcaded1cf4f054012e66c2da6b9af8d69365c3c42a9bcc4d55` for prusa. The settings links through Machine configuration fit. Manual console begins at the lower scroll edge, with Back and Stop visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `d313c309102aa8e7037137bb83ccbff320ddf2dc57c399514adbcebe98206c71` for prusa. Four settings destinations fit above the scroll cue. Back and Stop remain visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S16 actual operator navigation
Read-only synthetic printer, square-720; staged YAML SHA-256 b85eaa3da46e93857cecac5bce16132bc64b8a8b8ea6d33eb22f9352d277601f. R14-S16-F2: Settings uses grouped columns with empty lower area.; R14-S16-F4: Back highlights Interface.. See docs/research/shift-notes.html#ref-R14-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R21 astra-263-3: paired settings links
Trial a transparent, equal-width row for Display and sound / Input capabilities on bar and applicable wide layouts. Actual read-only fixture: both routes open, Back restores origin focus, Home return verified. Wide roots deliberately unchanged as negative controls. No Pi-specific, locale or all-input tests. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline b85eaa3da46e93857cecac5bce16132bc64b8a8b8ea6d33eb22f9352d277601f; draft 9228a8acfebab94a0c1c694c5d94ee6a1ad1ce99dd47f37ccf68cf5e8349963a. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r21-astra-263-3).
