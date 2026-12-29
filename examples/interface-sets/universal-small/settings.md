# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `universal-small-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bb24fac42e7ef2ad395059f6298e4f5531aab3a705a0215fd30e25315a6dd121` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (102), `navigate` (96), `container` (42), `text` (24), `back` (6), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Connection and health`, `Health`, `Machine health`, `Connection`, `Panel and network`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `Service and reference`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Settings] Settings and information

Outgoing authored navigation targets (sample): `health-center.yaml`, `connection.yaml`, `shared/device-v1/responsive/interfaces.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`, `shared/gestures-v1/settings.yaml`, `workspace-guide.yaml`, `discovery.yaml`, `preferences.yaml`, `machine-settings.yaml`, `console.yaml`, `diagnostics.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [extensions.md](extensions.md), [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+978/−0).
- 2026-10-19 · `5528d2f5` · Add shared SD device-screen library and fix ESP32 startup, storage and debug issues (+159/−39).
- 2026-11-07 · `8230f207` · Examples and documentation: interface sets, shared screens, UI manual, research, plans (+60/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+42/−42).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+126/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3464/−451).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+242/−1026).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+23/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+79/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+22/−38).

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

Catalogue case 445. The 800×480 settings menu already fits all thirteen visible non-Pi links, but after the first two paired rows much of the horizontal width is unused. The 360 view reaches All tasks before scrolling; 256×144 and 640×172 reach Display and sound and part of the next row. These are legitimate continuous-list boundaries if all later options reveal. The three categories are meaningful, but Interface and Interface preferences are easy to confuse. The historical accordion, fieldset and section proposals would introduce header/toggle overhead, hide direct routes or imply a form. The original scroll_area and panel ideas are useful only if they preserve dynamic Pi restrictions and the existing navigation stack. Proposal 1: heading · accept | n6/n10/n17 | Use compact h3 group headings without extra rules, modest foreground emphasis and measured gaps. Use concise equivalent category names on the shortest roots while keeping machine connection distinct from panel networking. Clarify Interface as interface selection and retain Interface preferences as the jog/tone route. | Improves grouping and distinguishes the two interface links without adding a collapsible hierarchy. Proposal 2: panel · revise | n8–n25 and Pi-only links | Use natural-height non-scrolling row stacks or explicit measured panel bounds for each group inside one vertical viewport. At 800 pair longer links within the existing categories and use the recovered height for larger targets; at 640 compare two columns, retaining full-width long captions. On 360 and 256 preserve full rows when necessary. Keep both Pi-only buttons under capabilities.target_pi ?? false, retaining their original order and no residual gaps. Recheck pinned font/icon overrides against all page peers. | Multiple filling panels inside an unshrinking scroll_area content column can acquire zero basis or clip their contents. A wrapping panel has no automatic two-column policy and does not itself maintain the original reading order. Proposal 3: scroll_area · accept | Settings and information | Use one vertical labeled viewport containing the three non-scrolling group panels. Retain a visible overflow cue, fixed exits, focus reveal and position keyed to the same destination across rerenders or resizing. | Makes the deeper service choices reachable without page controls or nested scroll ambiguity. Checks/uncertainties: Trace Health and Connection as local pushes, Interface and Wi-Fi through shared/device-v1/responsive, the original display, input, Ethernet and Raspberry Pi login targets, shared/gestures-v1/settings.yaml, and local service routes through Diagnostics. No host setting or credential should be changed from this hub. | Compare target_pi true and false, changing capabilities, longer translations, mirrored layout, dark/light contrast and header clearance. Keep Interface selection distinct from the jog/tone preferences route while preserving all arguments and shared-screen Back behavior. | Swipe or wheel to Diagnostics and conditionally Login, and use encoder, keyboard, joystick and two-button focus reveal in both directions. Check returning through both entry paths, offset restoration on resize and no duplicate vertical scroll owner. Preserve fixed Stop and Back. | Only non-Pi simulated content is visible. The actual existing viewport, per-group parent sizing and handling of navigation after transactional interface activation require runtime evidence. Static screenshots cannot demonstrate access to offscreen routes.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/settings.yaml 15 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/settings.yaml 15 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/settings.yaml 15 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/settings.yaml 15 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/universal-small/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings and machine health Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d244cbf7ac36380d2e8615cf6506a76486a81eef677ab35388b69f405993f9b5`). The header ellipsizes. Machine health, Wi-Fi setup, Choose interface, Special presses, the Workspace guide card, and Connection fit, with more below the indicator. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop All twelve links, the Workspace guide subtitle, and fixed footer are visible. The family continues to use compact typography at this desktop preset. This is a historical browser frame. No action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `49a2203e07d29358833dcd5a3b56fc61f91484a12f2e5dbec13a6c5475ffb93a`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `30e1d36c1c369f6d9edc7878f80bfeff7ad2085e80757bb5c5846ff58e812cdb` for universal-small. Four settings destinations fit above the scroll cue. Back and Stop remain visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R15 R15-S9 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 bb24fac42e7ef2ad395059f6298e4f5531aab3a705a0215fd30e25315a6dd121. R15-S9-F2: Settings separates connection/health and panel/network.. See docs/research/shift-notes.html#ref-R15-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S22 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 bb24fac42e7ef2ad395059f6298e4f5531aab3a705a0215fd30e25315a6dd121. R15-S22-F2: Settings exposes Health.; R15-S22-F8: Back highlights Health.. See docs/research/shift-notes.html#ref-R15-S22, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S16 actual operator navigation
Synthetic read-only browser preview cnc, 144p; staged YAML SHA-256 bb24fac42e7ef2ad395059f6298e4f5531aab3a705a0215fd30e25315a6dd121. R17-S16-F2: Settings shows local panel preferences.; R17-S16-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S20 actual operator navigation
Synthetic read-only browser preview cnc, esp-round; staged YAML SHA-256 bb24fac42e7ef2ad395059f6298e4f5531aab3a705a0215fd30e25315a6dd121. R17-S20-F2: Actual Settings opens using exact CNC profile button.; R17-S20-F9: Settings restored.. See docs/research/shift-notes.html#ref-R17-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R20 astra-444-2: paired settings links
Trial a transparent, equal-width row for Display and sound / Input capabilities on bar and applicable wide layouts. Actual read-only fixture: both routes open, Back restores origin focus, Home return verified. CNC wide deliberately unchanged. Plotter wide labels tight; no overall page height reduction. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline bb24fac42e7ef2ad395059f6298e4f5531aab3a705a0215fd30e25315a6dd121; draft 8a54233531f82e77fe43b8b98eedc355c0c086156052a40d2eb9a8a601083bfa. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r20-astra-444-2).
