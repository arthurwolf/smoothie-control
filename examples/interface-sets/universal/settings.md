# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `universal-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e6917b40f8692182d89337e5e69421024fdd8214c157f70ccccd755ea779d6f9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `navigate` (112), `container` (51), `text` (27), `back` (7), `icon` (7), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Connection and health`, `Health`, `Machine health`, `Connection`, `Panel and network`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `Service and reference`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Settings] Settings and information

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/connection-alt.yaml`, `shared/device-v1/responsive/interfaces.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`, `shared/gestures-v1/settings.yaml`, `workspace-guide.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/machine-settings.yaml`, `shared/machine-v1/connection/console.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+978/−0).
- 2026-10-19 · `5528d2f5` · Add shared SD device-screen library and fix ESP32 startup, storage and debug issues (+159/−39).
- 2026-11-07 · `8230f207` · Examples and documentation: interface sets, shared screens, UI manual, research, plans (+60/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+42/−42).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+126/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3470/−457).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+136/−376).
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

Catalogue case 504. The 800×480 Settings and information view already has a useful two-column structure: Panel and connection contains two paired rows then three full links, while Machine and tools contains six full links. The slight empty space under the left column is preferable to misaligning rows. On the 360 circle Service and reference starts near the scroll boundary; 256×144 exposes Display and sound, and 640×172 exposes part of the following row. These are plausible continuous-scroll boundaries, not proof that later destinations are clipped. The title and exit shell fit. This is navigation, not an editable settings form; radio controls, fieldsets and a wizard would be misplaced. Proposal 1: section · revise | n6 / n10 / n17 / panel_links.title / machine_links.title | Keep the existing wide headings where already legible. Trial noncollapsible sections with gap:small, rule:false and literal titles only on roots that retain complete first rows. Preserve the compact three-group hierarchy and explicit Pi visibility. Coordinate Choose interface with the shared chooser title and all callers before renaming. Check heading/first-row reveal through layout rather than an unsupported section property. | section adds a fixed section-role title and a content wrapper even with rule:false. It does not implement keep-with-next or focus reveal of its header. Changing Interface alone would not establish a consistent shared arrival name. Proposal 2: stack · accept | Health / Connection / Interface / Wi-Fi | Use stretch rows with equal child grow:1, basis:0 and measured minima. Give equivalent links the same themed button surface and edge inset. On 800 distribute residual height among the visible panel rows only where that preserves alignment with machine rows; do not reserve an empty Pi row. | Preserves the useful two-column layout and improves hit-area consistency without arbitrarily enlarging the final shortcut. Proposal 3: scroll_area · accept | n5 | Use one vertical fill viewport per resolved menu body, with a visible overflow affordance and no paging. Keep the fixed exits outside; lay out the wide columns inside the same viewport. Retain each destination's scroll and focused link on return and resize. | Makes currently offscreen service and input links reachable even with additional platform settings. Proposal 4: heading · additional | n6 / n10 / n17 on compact variants | If section-role headings reduce visible links, use h3 foreground headings with no rule and the existing button rows in the same scroll_area; keep the short Settings title and actual route-specific IDs. | Provides a lighter grouping alternative without collapse affordances, triangle-glyph dependencies or extra navigation. Checks/uncertainties: Compare both entry paths and every push, including connection-alt, shared interfaces, Wi-Fi, display, input capabilities, gestures, workspace-guide and diagnostics. | At all four sizes test target_pi false, true and changing. Ensure Ethernet and Raspberry Pi Login leave no spacing or focus stops when hidden. | Reach Diagnostics and Manual console through swipe, wheel, keyboard, encoder, joystick and two-button traversal. Return and resize with correct logical focus and scroll; keep Back/Home/Stop fixed. | Measure pinned 11 px peers with long translations, mirrored layout and focus hints; compare usable hit rectangles and themes. | Offscreen contents, Pi insertion, full variant selectors and interactive focus behavior have not been shown. Historical accordion proposals for settings do not establish a benefit here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/settings.yaml 15 15.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/settings.yaml 15 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #settings-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#settings-0-2). Historic evidence; reconcile actual current revision before acting.

Give narrow settings menus a single reading edge: Wi-Fi · 80 × 44 → 166 × 40 px On the 172-pixel portrait display, Health and Connection compete for space with their icons and the physical key hint. Give each destination a full-width row, using the available height to accommodate both pairs. Tighten the oversized gaps on standard and wide rectangular menus so related destinations stay together without shrinking touch targets. Remove the extra inset around Workspace guide across all layouts so its icon and label align with the surrounding service actions. In Universal Large, center the state and place the progress percentage beside its label, keeping the job filename on its own line. Preserve the circular margins, short-panel action rails, scrolling, Back and Stop. The portrait changes may require additional scrolling when conditional destinations appear. The unpictured short-height and Universal Large fallback roots require render verification, as do the largest displays and conditional network entries. Check Universal Large eligibility against the requested threshold above 800 × 600 rather than the current 600 × 400 generator minimum. Companion destination frames are needed to assess rail movement.

### Historical comparison or proposal — astra-screen-design.html #settings-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#settings-0-0). Historic evidence; reconcile actual current revision before acting.

Give narrow settings menus a single reading edge: Layout changes · gap, padding On the 172-pixel portrait display, Health and Connection compete for space with their icons and the physical key hint. Give each destination a full-width row, using the available height to accommodate both pairs. Tighten the oversized gaps on standard and wide rectangular menus so related destinations stay together without shrinking touch targets. Remove the extra inset around Workspace guide across all layouts so its icon and label align with the surrounding service actions. In Universal Large, center the state and place the progress percentage beside its label, keeping the job filename on its own line. Preserve the circular margins, short-panel action rails, scrolling, Back and Stop. The portrait changes may require additional scrolling when conditional destinations appear. The unpictured short-height and Universal Large fallback roots require render verification, as do the largest displays and conditional network entries. Check Universal Large eligibility against the requested threshold above 800 × 600 rather than the current 600 × 400 generator minimum. Companion destination frames are needed to assess rail movement.

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/universal/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings Source is `examples/interface-sets/universal/settings.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `f3e0fc8ec9617af0ecd150519a46a0a1254b18bcd830b8cbd007cf88196ee7e1`). Machine health, Wi-Fi setup and Choose interface fit. Further entries need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `7bc8710a3c84ea41fd43d1a0d0ca582ba18677aa104853d05064e2246e66c080`. Four Settings links fit. Historical desktop Universal browser replay JPEG SHA-256 `0c8dc10bb055212e6d11cc4411a659b2acf05e0003a4a6c7a57eaffbe0fe071c`. Settings links fit through Machine configuration; next entry begins at the scroll edge.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S8 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 e6917b40f8692182d89337e5e69421024fdd8214c157f70ccccd755ea779d6f9. R13-S8-F3: Settings groups connection/health and panel/network controls; further controls are below.; R13-S8-F7: Back highlights Connection within Settings.. See docs/research/shift-notes.html#ref-R13-S8, exact trace and actual capture. No production change or physical qualification.
