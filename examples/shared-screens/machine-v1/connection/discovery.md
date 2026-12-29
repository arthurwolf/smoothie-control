# Detected hardware — screen design history

**Source:** [discovery.yaml](discovery.yaml) · ID `machine-v1-connection-discovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `25cdd38d411f64c3a98cc584269e80958a496a67b678a38d31254777f90106f9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Reads the controller's configuration and shows which machine types and peripherals were detected. The rest of the interface adapts to this.

- Root kind: `container`.
- Component/node kinds in current source: `text` (120), `container` (40), `button` (24), `back` (8), `machine_request` (8), `navigate` (8), `query` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Detected hardware`, `Reading machine profile`, `Read machine configuration`, `Printer detected`, `CNC detected`, `Laser detected`, `Plotter detected`, `Lathe detected`, `Extruder detected`, `Heated bed detected`, `Spindle detected`, `Probe detected`, `Fan detected`, `Not detected`, `Configuration source`, `text(machine.interface_profile.source ?? "No reading")`.
- Addressable binding references (sample): `text(machine.interface_profile.source ?? "No reading")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 240}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Detect machine] Detected hardware
- CNC: CNC operating modes > [Setup] Milling preparation > [Detect machine] Detected hardware
- Laser: Laser workflow > [Prepare] Laser preparation > [Detect machine] Detected hardware

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (31, not a reachability claim): [settings.md](../../../interface-sets/cnc/settings.md), [override-adjust.md](../../../interface-sets/laser/override-adjust.md), [override-overview.md](../../../interface-sets/laser/override-overview.md), [override-presets.md](../../../interface-sets/laser/override-presets.md), [settings.md](../../../interface-sets/laser/settings.md), [settings.md](../../../interface-sets/lathe/settings.md), [configuration.md](../../../interface-sets/marlin/configuration.md), [settings.md](../../../interface-sets/marlin/settings.md), [settings.md](../../../interface-sets/plotter/settings.md), [settings.md](../../../interface-sets/printer/settings.md), [info.md](../../../interface-sets/prusa/info.md), [settings.md](../../../interface-sets/prusa/settings.md), [settings.md](../../../interface-sets/smoothie-glcd/settings.md), [override-adjust.md](../../../interface-sets/universal/override-adjust.md), [override-overview.md](../../../interface-sets/universal/override-overview.md), [override-presets.md](../../../interface-sets/universal/override-presets.md), [settings.md](../../../interface-sets/universal/settings.md), [connection-alt.md](../common/connection-alt.md). Additional callers use the same source route.

Shared body for 9 explicit aliases: [cnc/discovery.yaml](../../../interface-sets/cnc/discovery.md), [laser/discovery.yaml](../../../interface-sets/laser/discovery.md), [lathe/discovery.yaml](../../../interface-sets/lathe/discovery.md), [marlin/discovery.yaml](../../../interface-sets/marlin/discovery.md), [plotter/discovery.yaml](../../../interface-sets/plotter/discovery.md), [printer/discovery.yaml](../../../interface-sets/printer/discovery.md), [prusa/discovery.yaml](../../../interface-sets/prusa/discovery.md), [smoothie-glcd/discovery.yaml](../../../interface-sets/smoothie-glcd/discovery.md), [universal/discovery.yaml](../../../interface-sets/universal/discovery.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4849/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+50/−204).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+603/−267).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+5/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1647/−3413).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 'events': {'activate': [{'kind': 'navigate', 'target': 'shared/machine-v1/connection/discovery.yaml', 'mode': 'push'}]}}]
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type": "error", "family": "universal-small", "operation": "manifest", "error": "required_content omits machine task dependencies", "missing": ["connection.yaml", "shared/icons/alert-triangle.png", "shared/icons/arrow-left.png", "shared/icons/player-stop.png", "shared/icons/plug-connected.png", "shared/icons/refresh.png", "shared/icons/search.png", "shared/machine-v1/common/stop.yaml", "shared/machine-v1/connection/discovery.yaml", "shared/machine-v1/diagnostics/alarms.yaml"]}
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: sub('examples/interface-sets/final_pages.py',"'target': 'shared/machine-v1/connection/discovery.yaml'","'target': 'discovery.yaml'")

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 59. The simulated profile lists detected devices while Configuration support not reported disables Read machine configuration. Those facts can coexist: an available profile is not proof that a new query is supported. At 800×480 only six findings fit under the large button, while 360 shows all ten but not the source. At 256×144 and 640×172 only the first few results fit. The source currently collapses false and absent flags into one Not detected paragraph, which can misclassify incomplete reports. Proposal 1: label · accept | n8–n18 | Use ten stable, directly bound result labels while profile status is ready. Test each flag explicitly for true, false and null; show Detected, Not detected or Not reported. Replace the concatenated negative paragraph. Keep n6 as a separate read-capability/status statement and retain n7's exact query and gate; give its disabled face a visible border. | Distinguishes incomplete configuration evidence from actual negative findings without a separate legend. Proposal 2: panel · revise | n8–n17 | Use a plain row panel only where both columns fit, with padding:none or small, gap:small, and two equal-width growing child columns holding the five roles and five peripherals. Arrange the group at natural height inside the single vertical results viewport. Use one column on round/micro, with visible category labels only if they improve scanning. | A row panel scrolls along its main axis when overflow is scroll; that would create horizontal rather than vertical access to long findings. Its default overflow clips. Proposal 3: key_value · accept | n20/n21 | Bind Configuration source directly to the reported source, with No reading for empty or missing data. Place above results on wide panels and stacked within the compact result region; retain a wrapping text fallback for values exceeding the component limit. | Makes provenance easier to find than a detached bottom caption. Proposal 4: scroll_area · revise | Detected hardware | Use one labeled vertical fill viewport with full-height children, an unobscured final row and an appropriate runtime cue. Keep Read and state outside when they leave usable room. Require demonstrated physical scrolling and restoration, or identify the missing runtime behavior before adopting the change. | The results are passive. A scroll_area's role and documented keyboard description do not prove that every input scheme can enter a reading-only viewport; default fade can cover the source. Proposal 5: alert · accept | n6 | For profile error replace ordinary read-status text with a small nonclosable error alert. State retry only when the existing Read action is available; preserve any independent capability explanation. | A failure cannot be mistaken for a successful empty inventory. Checks/uncertainties: Use supported, unsupported and absent query.machine_config combined with unknown, loading, ready and error profiles. Preserve the independent ready-data display and show retry only when n7 is eligible. | Test ten true, ten false, mixed and omitted flags, long sources, missing source and RTL. Verify no result claims hardware was newly read solely from an old ready profile. | Confirm only n7 requests query machine_config once when eligible; no auto-query, navigation-triggered read or repeated loading request. Check discovery entry and Back across nine host aliases. | Inspect error alert expansion, disabled border, title chords and continuation at all four sizes using touch, wheel and physical reading controls. | The profile schema may normalize omitted booleans to false before bindings receive them. If so, Not reported requires upstream support. No error or source render is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/discovery.yaml: 3.49-inch bar, landscape cnc/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/discovery.yaml: 3.49-inch bar, landscape laser/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/discovery.yaml: 3.49-inch bar, landscape lathe/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/discovery.yaml: 3.49-inch bar, landscape marlin/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/discovery.yaml: 3.49-inch bar, landscape plotter/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/discovery.yaml: 3.49-inch bar, landscape printer/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/discovery.yaml: 3.49-inch bar, landscape prusa/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/discovery.yaml: 3.49-inch bar, landscape smoothie-glcd/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/discovery.yaml: 3.49-inch bar, landscape universal/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/discovery.yaml: 2.41-inch cnc/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/discovery.yaml: 2.41-inch laser/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/discovery.yaml: 2.41-inch lathe/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/discovery.yaml: 2.41-inch marlin/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/discovery.yaml: 2.41-inch plotter/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/discovery.yaml: 2.41-inch printer/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/discovery.yaml: 2.41-inch prusa/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/discovery.yaml: 2.41-inch smoothie-glcd/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/discovery.yaml: 2.41-inch universal/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/discovery.yaml: 1.85-inch round cnc/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/discovery.yaml: 1.85-inch round laser/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/discovery.yaml: 1.85-inch round lathe/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/discovery.yaml: 1.85-inch round marlin/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/discovery.yaml: 1.85-inch round plotter/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/discovery.yaml: 1.85-inch round printer/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/discovery.yaml: 1.85-inch round prusa/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/discovery.yaml: 1.85-inch round smoothie-glcd/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/discovery.yaml: 1.85-inch round universal/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/discovery.yaml: 3.49-inch bar, portrait cnc/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/discovery.yaml: 3.49-inch bar, portrait laser/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/discovery.yaml: 3.49-inch bar, portrait lathe/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/discovery.yaml: 3.49-inch bar, portrait marlin/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/discovery.yaml: 3.49-inch bar, portrait plotter/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/discovery.yaml: 3.49-inch bar, portrait printer/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/discovery.yaml: 3.49-inch bar, portrait prusa/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/discovery.yaml: 3.49-inch bar, portrait smoothie-glcd/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/discovery.yaml: 3.49-inch bar, portrait universal/discovery.yaml 3 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-14
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-14). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/discovery.yaml: Machine and peripherals: Machine and peripherals explains when a read is unavailable or still in progress and puts Connection next to the read action. Session transcript line 48722. Machine and peripherals explains when configuration reads are unavailable or in progress and puts the Connection link next to the read action. Before route examples/interface-sets/universal/discovery.yaml · source SHA-256 c900c60a5b0db0b8222d36712eb8241e48313329c7a03cb9bcc389fd8c59bc26 After route examples/interface-sets/universal/discovery.yaml · source SHA-256 5172f504a13396186ee2122d2769b1b91cf95b5fa9190eebd4acb6e139e0c7ca

### Historical comparison or proposal — panel-design-study.html #s28
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s28). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/discovery.yaml: Machine and peripherals: A search symbol identifies discovery. The machine type now reads CNC, preserving the familiar acronym among the detected capabilities.

### Historical comparison or proposal — astra-screen-design.html #discovery-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#discovery-0-3). Historic evidence; reconcile actual current revision before acting.

Turn peripheral cards into a scan list: Now fully in view — Laser, true, Plotter, true Keep discovery status, the read action and synthetic configuration source prominent. Pair each peripheral name with its value horizontally, using a consistent label column so repeated true values no longer dominate a tower of cards. Retain stacked source details for potentially long values and stacked peripheral details on the narrowest portrait and miniature round roots. Reduce excessive card padding there and on short displays. Center discovery status above the action and tighten the landscape bar's oversized gaps. Preserve scrolling, disabled actions, Back and Stop. Verify actual value widths, focus reveal, round edges and unpictured roots after rendering. The narrow portrait read label already truncates, and the miniature round title is generic and lacks a symbol. These need separate review. Check observation refresh and populated device coverage, request companion frames for rail movement, and review Universal Large eligibility above 800 × 600 independently of the current generator minimum.

### Historical comparison or proposal — astra-screen-design.html #discovery-0-5
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#discovery-0-5). Historic evidence; reconcile actual current revision before acting.

Turn peripheral cards into a scan list: Now fully in view — Printer, true Keep discovery status, the read action and synthetic configuration source prominent. Pair each peripheral name with its value horizontally, using a consistent label column so repeated true values no longer dominate a tower of cards. Retain stacked source details for potentially long values and stacked peripheral details on the narrowest portrait and miniature round roots. Reduce excessive card padding there and on short displays. Center discovery status above the action and tighten the landscape bar's oversized gaps. Preserve scrolling, disabled actions, Back and Stop. Verify actual value widths, focus reveal, round edges and unpictured roots after rendering. The narrow portrait read label already truncates, and the miniature round title is generic and lacks a symbol. These need separate review. Check observation refresh and populated device coverage, request companion frames for rail movement, and review Universal Large eligibility above 800 × 600 independently of the current generator minimum.

### Historical comparison or proposal — astra-screen-design.html #discovery-0-7
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#discovery-0-7). Historic evidence; reconcile actual current revision before acting.

Turn peripheral cards into a scan list: Layout changes · align, basis, direction, gap, grow, padding, text align Keep discovery status, the read action and synthetic configuration source prominent. Pair each peripheral name with its value horizontally, using a consistent label column so repeated true values no longer dominate a tower of cards. Retain stacked source details for potentially long values and stacked peripheral details on the narrowest portrait and miniature round roots. Reduce excessive card padding there and on short displays. Center discovery status above the action and tighten the landscape bar's oversized gaps. Preserve scrolling, disabled actions, Back and Stop. Verify actual value widths, focus reveal, round edges and unpictured roots after rendering. The narrow portrait read label already truncates, and the miniature round title is generic and lacks a symbol. These need separate review. Check observation refresh and populated device coverage, request companion frames for rail movement, and review Universal Large eligibility above 800 × 600 independently of the current generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved4
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved4). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/discovery.yaml: Machine profile: Loose padding hid the next capability. Tighter passive cards reveal Plotter without reducing the read button.

### Historical comparison or proposal — screen-layout-trials.html #saved4
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved4). Historic evidence; reconcile actual current revision before acting.

Machine profile: Loose padding hid the next capability. Tighter passive cards reveal Plotter without reducing the read button.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../../docs/research/screen-reviews/cnc/discovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/discovery.yaml: # CNC Discovery Reviewed the default-theme initial browser renders at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized from the harness JPEG to target dimensions, and the two larger geometries were checked in scaled previews. Exact hashes and reproduction are in the [capture matrix](browser-capture-matrix.md). Round hides the distinguishing words in Machine and peripherals, but the machine configuration action wraps visibly. The compact configuration status fits above the marker. The landscape layout shows multiple capability groups. See the [shared cause ledger](../shared-causes.md) for the scroll marker and round title. Alternate themes, focus, scrolling and native behavior remain open where applicable. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../../docs/research/screen-reviews/laser/discovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/discovery.yaml: # Laser discovery ## Browser initial 256×144 The capability caution, Read machine configuration and ready status fit. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `bb49b8a8c634fb62014e885e6d70fdec7519f176af839752fa24100aba2562e0`. Historical esp-round browser replay JPEG SHA-256 `9227044595e233e3e5485b4036baf94c6f3d510fa6a599e6f0c48179f975d3e6` for laser. The initial viewport is byte-identical to the frame documented in the [plotter discovery review](../plotter/discovery.md). Interaction is tracked separately. Historical desktop Laser browser replay JPEG SHA-256 `f88ea2a93b0fd3e64b24206db252c64dd631932a99624df5bc7688e14abed1fa`. The configuration source and five synthetic capability rows fit above the footer. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../../docs/research/screen-reviews/lathe/discovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/discovery.yaml: # Lathe discovery ## Browser initial 256×144 The capability caution, Read machine configuration and ready status fit. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `5e67e91d9edbbbc70a27753817e6f10c1eb8c3979ab3a0d61c24aeae6826b056`. Historical round Lathe browser replay JPEG SHA-256 `6f720b1649657b954b9577117a13c163d24917a67d5bfcc88d036b35a033f060`. The title ellipsizes. The discovery instructions and read action fit. Historical desktop Lathe browser replay JPEG SHA-256 `12b3b315ea195aadd680c52468e194c04e7c3c195b89beece7360a24bcaf76c0`. Configuration source and all displayed capability rows fit. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../../docs/research/screen-reviews/marlin/discovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/discovery.yaml: # Machine and peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d771ef3edc9e8c21e21b1b0da600835f5c8c5fc30e430afa16790536382c2aed`). The heading ellipsizes to “Machine an…”. The explanation and full Read machine configuration action fit. The first configuration status card is partly below the fold. Back and Stop are separately visible. No request was sent. Current runtime, other geometries and interaction remain open. ## Historical initial 256×144 compact image match The retained JPEG is byte-identical to the [reviewed initial frame](../universal-large/discovery.md). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `dc02ddca74bbefcc54d5be110324562fa6cce4a3bb0dfe54278374b9c2ca533c`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `ff42a5d238791cc1a9cb7903000e0b2390c1a362d60931d8579d9fb326af4f6c` for marlin. The advisory, configuration action and simulated ready source fit. All five detected machine-family flags through Lathe are visible. More content follows the scroll cue. No control was activated. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../../docs/research/screen-reviews/plotter/discovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/discovery.yaml: # Plotter discovery ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/discovery.md). SHA-256 `5e67e91d9edbbbc70a27753817e6f10c1eb8c3979ab3a0d61c24aeae6826b056`. Alternate states and interactions need separate evidence. ### Historical Plotter round initial view 360×360 browser viewport, scaled overview. The title truncates. Configuration discovery and command authority guidance fit above Read machine configuration. Exact JPEG SHA-256 `9227044595e233e3e5485b4036baf94c6f3d510fa6a599e6f0c48179f975d3e6` for plotter. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `94430f80cbf60fa872dfdef8ab74e16e8dc8f2fbe023867802e31b7870a782b7` for plotter. The advisory, configuration action and simulated ready source fit. All five detected machine-family flags through Lathe are visible. More content follows the scroll cue. No control was activated. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../../docs/research/screen-reviews/printer/discovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/discovery.yaml: # Discovery Source is `examples/interface-sets/printer/discovery.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `c647262b07cdb848b9c5b66937344a5c18b4e34335fe9de5308d581af43f5174`). The configuration explanation and wrapped Read machine configuration control fit above the footer. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `94b1573c22d42d25c23d4c2314983e2d27ccf61d8548153d981140334ee2c2fd`. The discovery guidance, read action and ready status fit. Historical desktop Printer browser replay JPEG SHA-256 `58ea97dcf919f2a6f2ab5ebddfa93085a7081d5b80ce03012d97da532715601b`. The configuration source and capability list are visible, with the last row at the scroll edge. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../../docs/research/screen-reviews/prusa/discovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/discovery.yaml: # Machine and peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `1f7e899a06002367bf80c39fe14b37cfb9a9dc0bf0d53563c057c284a6398922`). The heading ellipsizes to “Machine an…”. The explanation and full Read machine configuration action fit. The first configuration status card is partly below the fold. Back and Stop are separately visible. No request was sent. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `5eb85aa6f59443e21227d44975eb34042b1d3506ba59e8bf81e4ec7bc7669c7b` for prusa. The configuration advisory, Read machine configuration and ready status fit above the footer. Further observations are below the scroll cue. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4436b8c2051f18f8f381c7180c8ed23e1a6a34faa67252f271bf6314cbacf4f2` for prusa. The advisory, configuration action and simulated ready source fit. All five detected machine-family flags through Lathe are visible. More content follows the scroll cue. No control was activated. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../../docs/research/screen-reviews/smoothie-glcd/discovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/discovery.yaml: # Machine and peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `87ba5b3e89d4b50c2bbd81e103fbef08878e56c6096bad0d4670d5acd38205ec`). The heading ellipsizes to “Machine an…”. The explanation and full Read machine configuration action fit. The first configuration status card is partly below the fold. Back and Stop are separately visible. No request was sent. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `983c6df040671794c8adf17f27374cac8f181bfe543eadf9002d613b5686633c` for smoothie-glcd. The configuration advisory, Read machine configuration and ready status fit above the footer. Further observations are below the scroll cue. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `d1b6a1420d5d3f8c9c4092b966e8eb47ad4da1192b8ae5cfcf838f96749ba642` for smoothie-glcd. The advisory, configuration action and simulated ready source fit. All five detected machine-family flags through Lathe are visible. More content follows the scroll cue. No control was activated. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../../docs/research/screen-reviews/universal/discovery.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/discovery.yaml: # Machine and peripherals Historical compact browser first frame at 256×144 (JPEG `5c494bb849b2a5e04271bf905ad1a073e193d6f55e88514c62f0e84ae77f0656`). The machine capability explanation, Read machine configuration and ready status are legible. The action was not invoked. Historical round browser first frame at 360×360 (JPEG `9563c122ba7ee95efe9bcffd935613bc8fb33634908615a2b38f4ad8a5343fcc`). The two-line heading, explanation and query fit. The query label uses two lines and ends above the footer. Result rows require scrolling. Back and Stop remain separately visible. Interaction was not invoked in this capture. Historical desktop Universal browser replay JPEG SHA-256 `4c67744dd8a782cf2f190c3b4ff4b9c2231513e396f9ec19d457c36e992e60ec`. Configuration source and detection results fit down to the last partially visible card; scroll cue marks more. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R21 R21-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 25cdd38d411f64c3a98cc584269e80958a496a67b678a38d31254777f90106f9. R21-S1-F3: Detected hardware: CNC, spindle, probe; configuration read.; R21-S1-F4: Confirmed detected flags; unrelated types Not detected.. See docs/research/shift-notes.html#ref-R21-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S5 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 25cdd38d411f64c3a98cc584269e80958a496a67b678a38d31254777f90106f9. R21-S5-F3: Detected lathe and spindle, other types and probe absent.; R21-S5-F4: Verified profile flags and source.. See docs/research/shift-notes.html#ref-R21-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S6 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 25cdd38d411f64c3a98cc584269e80958a496a67b678a38d31254777f90106f9. R21-S6-F4: Detected plotter; spindle/probe not detected.; R21-S6-F5: Readback verified.. See docs/research/shift-notes.html#ref-R21-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S7 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 25cdd38d411f64c3a98cc584269e80958a496a67b678a38d31254777f90106f9. R21-S7-F3: Detected laser and configuration path.; R21-S7-F4: Flags verified, other types not detected.. See docs/research/shift-notes.html#ref-R21-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R27 astra-58-3: isolated comparison
Passive facts only: contrast/surface separation for connection facts, measured wrapping and mono IP, stacked/inline existing key_value layout. Original complete binding expressions, visibility guards, node IDs, controls and actions retained; no change to data validity or machine behavior. 3/3 matching static pairs. The intended source fact is below the initial scroll viewport; pixel-identical. No visible qualifying evidence. Pixel-identical; source is below the scroll viewport. Only three detected roles fit at entry. Pixel-identical; source below the first visible list. A separate scrolled pairing or layout change is required. No production change or workflow approval. Baseline `25cdd38d411f64c3a98cc584269e80958a496a67b678a38d31254777f90106f9`; draft `529b5cda507785d9739c69d263f51e4dab9e8c68cce17ea8b203c2f71f6db17b`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r27-astra-58-3).

### 2026-12-25 · R25 R25-S15 actual operator navigation
Synthetic read-only browser preview printer, 1080p; staged YAML SHA-256 25cdd38d411f64c3a98cc584269e80958a496a67b678a38d31254777f90106f9. R25-S15-F3: Detected hardware shows configured printer, extruder, bed and /sd/config.ini source.; R25-S15-F4: Verified detected flags; tiny text for large canvas.. See docs/research/shift-notes.html#ref-R25-S15, exact trace and actual capture. No production change or physical qualification.
