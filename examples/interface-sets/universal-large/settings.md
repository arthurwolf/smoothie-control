# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `universal-large-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3ad73a065d43b707a19bf0f87cdbe3275980fe9ebbbdce8ec4675e1db42bde63` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (54), `button` (51), `container` (35), `text` (23), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Connection and health`, `Health`, `Machine health`, `Connection`, `Panel and network`, `Interface`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information
- Universal workspace > [Job] Job > [Settings] Settings and information
- Universal workspace > [Coordinates] Axis positions > [Settings] Settings and information

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `health-center.yaml`, `connection.yaml`, `shared/device-v1/responsive/interfaces.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`, `shared/gestures-v1/settings.yaml`, `workspace-guide.yaml`, `discovery.yaml`, `preferences.yaml`, `machine-settings.yaml`, `console.yaml`, `diagnostics.yaml`, `stop.yaml`.

Direct incoming source references (83, not a reachability claim): [alarms.md](alarms.md), [axis-info.md](axis-info.md), [babystep.md](babystep.md), [connection-review.md](connection-review.md), [connection.md](connection.md), [console.md](console.md), [coordinate-center.md](coordinate-center.md), [coordinate-g59-1.md](coordinate-g59-1.md), [coordinate-g59-2.md](coordinate-g59-2.md), [coordinate-g59-3.md](coordinate-g59-3.md), [coordinate-system.md](coordinate-system.md), [coordinate-systems.md](coordinate-systems.md), [diagnostics.md](diagnostics.md), [discovery.md](discovery.md), [drawing-preflight.md](drawing-preflight.md), [extensions.md](extensions.md), [fan.md](fan.md), [fans.md](fans.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1551/−0).
- 2026-10-19 · `5528d2f5` · Add shared SD device-screen library and fix ESP32 startup, storage and debug issues (+212/−52).
- 2026-11-07 · `8230f207` · Examples and documentation: interface sets, shared screens, UI manual, research, plans (+80/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+56/−56).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+168/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4089/−773).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+125/−3362).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+105/−55).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+83/−28).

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

Catalogue case 355. The 800×480 Settings view already groups Health/Connection and Interface/Wi-Fi effectively, then gives longer destinations full-width rows. All tasks is partly visible at the lower edge of an existing scroll region. The 360 circle shows the same useful opening choices with different group names. At 640×172 the group heading consumes enough height to cut the first pair; at 256×144 only the workspace preamble is apparent. This is a navigation hub, not a settings form or sequence. Proposal 1: scroll_area · revise | n21 | Reuse the existing viewport where present, with a stable ID, a11y label and vertical fill sizing. Keep fade false where the existing continuation cue is adequate; otherwise verify a real overflow affordance. Retain exits outside and move task links before optional shell facts only in applicable fallback roots. | n21 is already a scroll_area with fade false in at least one root. The expansion's fade is a permanent 20-pixel bottom overlay, not an overflow-sensitive scrollbar. Proposal 2: section · accept | panel_links.title / machine_links.title / n22 / n26 / n33 | Use noncollapsible small-gap sections with consistent task names and no duplicate introductory heading. Preserve ordered targets and Pi-specific guards. Clarify Interface as interface selection versus Interface preferences after confirming arrival labels. On the short bar suppress redundant section introduction before the first Health/Connection pair. | Improves scanability without hiding choices behind accordion headers. Proposal 3: panel · revise | n24–n32 / ethernet-settings / raspberry-login-settings | Keep successful rows. Use explicit row stacks for Health/Connection and Interface/Wi-Fi with equal child growth, basis 0 and measured minima; allow full-width long links. If a panel is used for a bounded wide workspace, use plain padding none and no nested scrolling. Apply borders to the actual buttons, not just their parent. | A wrapping panel defaults to clipping, fills its parent and adds an inner growing container. Nesting that inside the settings viewport can collapse content or introduce a second scrolling owner. The large opening pairs already work. Proposal 4: heading · additional | panel_links.title and machine_links.title | Where section wrappers would disturb existing row sizing, substitute h3 foreground headings without a rule or subtitle, preserving each root's actual grouping and suppressing empty groups after Pi filtering. | Provides a low-overhead structural alternative to collapsible sections without hiding destinations. Checks/uncertainties: Compare every ordered target and push from Home, Job and Coordinates, including the current Settings entry with no activation. Check interface selection still invokes the host workflow at its destination. | Verify Pi-only Ethernet and Raspberry Pi Login, input capabilities and Special presses, then physical traversal to Diagnostics and return with scroll retained. Check swipe cancellation and wheel focus reveal. | Compare rail geometry across Settings, Motion and Job at identical sizes, translated captions, mirrored layout and actual Universal Large boundaries. | Pi rendering, loaded configuration, alternate root selection and package eligibility are unseen. Neither historical accordion proposal justifies extra disclosure stops here; date, PIN and radio controls belong only on actual editors.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: 800×480 side navigation consumes one-third of space and All tasks is clipped at bottom of scrolling column. recommendation: Compact side rail and preserve a stronger scroll indicator; validate at native large and at narrower breakpoints.

### Historical comparison or proposal — component-adoption-gallery.html #settings-rail
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#settings-rail). Historic evidence; reconcile actual current revision before acting.

Keep the navigation rail beside a scrolling settings list: Earlier version. The screen source has changed since this capture. The separate scrolling region keeps panel links together. Smaller rows expose Display and sound and Input capabilities without moving the rail. Settings test 250 checks physical focus reveal, resize and touch navigation in simulation across ten layouts. All action definitions and accessibility labels match the original.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/settings.yaml 15 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/settings.yaml 15 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/settings.yaml 19 0.0 x 6.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/settings.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-28
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-28). Historic evidence; reconcile actual current revision before acting.

Settings and information: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #settings-10-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#settings-10-1). Historic evidence; reconcile actual current revision before acting.

Give narrow settings menus a single reading edge: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail On the 172-pixel portrait display, Health and Connection compete for space with their icons and the physical key hint. Give each destination a full-width row, using the available height to accommodate both pairs. Tighten the oversized gaps on standard and wide rectangular menus so related destinations stay together without shrinking touch targets. Remove the extra inset around Workspace guide across all layouts so its icon and label align with the surrounding service actions. In Universal Large, center the state and place the progress percentage beside its label, keeping the job filename on its own line. Preserve the circular margins, short-panel action rails, scrolling, Back and Stop. The portrait changes may require additional scrolling when conditional destinations appear. The unpictured short-height and Universal Large fallback roots require render verification, as do the largest displays and conditional network entries. Check Universal Large eligibility against the requested threshold above 800 × 600 rather than the current 600 × 400 generator minimum. Companion destination frames are needed to assess rail movement.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-2cf7fbbebb9ace661922a048
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-2cf7fbbebb9ace661922a048). Historic evidence; reconcile actual current revision before acting.

universal-large/settings.yaml: settings.yaml · synthetic-connected-idle-v1 Observed: 800×480 side navigation consumes one-third of space and All tasks is clipped at bottom of scrolling column. Recommendation: Compact side rail and preserve a stronger scroll indicator; validate at native large and at narrower breakpoints.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Settings and information: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/universal-large/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings and machine health Historical round browser first frame at 360×360 with the synthetic profile (JPEG `6d5cc2cd04ae348beeb9ac995d1c3af9c82975551fcb417ecc22310809691c15`). The header truncates. Machine health, Wi-Fi setup and Choose interface fit. Additional settings are below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The heading and ten initial destinations fit beside the sidebar. The bottom cue indicates more, with clear separation from the fixed footer. This is a historical browser frame. No action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `016d4e86f4e3518b2ce2ff11c68dc0ab4ff3c33ade1c5357a1f6520a713cc093`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `2eac5bf065c5034c547b1fc993749b81622201e1d10f86649aa48984a4726a09` for universal-large. Four settings destinations fit above the scroll cue. Back and Stop remain visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R15 R15-S10 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 3ad73a065d43b707a19bf0f87cdbe3275980fe9ebbbdce8ec4675e1db42bde63. R15-S10-F2: Sidebar Settings opens grouped options.. See docs/research/shift-notes.html#ref-R15-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S23 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 3ad73a065d43b707a19bf0f87cdbe3275980fe9ebbbdce8ec4675e1db42bde63. R15-S23-F2: Settings sidebar generated destination highlighted.; R15-S23-F6: Back highlights Diagnostics within Settings.. See docs/research/shift-notes.html#ref-R15-S23, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S19 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 3ad73a065d43b707a19bf0f87cdbe3275980fe9ebbbdce8ec4675e1db42bde63. R17-S19-F2: Settings opens through visible side rail.; R17-S19-F8: Settings restored.. See docs/research/shift-notes.html#ref-R17-S19, exact trace and actual capture. No production change or physical qualification.
