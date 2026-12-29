# Machine diagnostics — screen design history

**Source:** [overview.yaml](overview.yaml) · ID `machine-v1-diagnostics-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Machine health readings in one place, with links to alarms, inputs, power, network and detection.

- Root kind: `container`.
- Component/node kinds in current source: `button` (80), `container` (71), `navigate` (64), `text` (46), `key_value` (9), `back` (8), `machine_request` (8), `refresh_status` (8), `sd_status` (8), `icon` (6), `stack` (5).
- Current visible labels from authored roots (sample, not a render): `Machine diagnostics`, `Waiting for status`, `Refresh`, `Refresh status`, `Connection`, `Alarms`, `Inputs`, `Power`, `Network`, `Host SD card`, `Network address`, `Probe`, `Voltage (V)`, `Axis observations`, `Detect machine`, `Back`.
- Addressable binding references (sample): `(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for status" : text(machine.machine_state)`, `text(machine.network.ip ?? "No reading")`, `text(machine.probe ?? "No reading")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics
- Prusa: Home > [Info] Info > [Sensor info] Machine diagnostics
- CNC: CNC operating modes > [Settings] Settings and information > [Health] Machine health > [Diagnostics] Machine diagnostics

Outgoing authored navigation targets (sample): `connection.yaml`, `shared/machine-v1/diagnostics/alarms.yaml`, `shared/machine-v1/information/live-inputs.yaml`, `shared/machine-v1/information/live-power.yaml`, `shared/machine-v1/information/live-network.yaml`, `axis-info.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (13, not a reachability claim): [settings.md](../../../interface-sets/cnc/settings.md), [settings.md](../../../interface-sets/laser/settings.md), [settings.md](../../../interface-sets/lathe/settings.md), [advanced.md](../../../interface-sets/marlin/advanced.md), [settings.md](../../../interface-sets/marlin/settings.md), [settings.md](../../../interface-sets/plotter/settings.md), [settings.md](../../../interface-sets/printer/settings.md), [info.md](../../../interface-sets/prusa/info.md), [settings.md](../../../interface-sets/prusa/settings.md), [settings.md](../../../interface-sets/smoothie-glcd/settings.md), [settings.md](../../../interface-sets/universal/settings.md), [console.md](../connection/console.md), [health.md](health.md).

Shared body for 9 explicit aliases: [cnc/diagnostics.yaml](../../../interface-sets/cnc/diagnostics.md), [laser/diagnostics.yaml](../../../interface-sets/laser/diagnostics.md), [lathe/diagnostics.yaml](../../../interface-sets/lathe/diagnostics.md), [marlin/diagnostics.yaml](../../../interface-sets/marlin/diagnostics.md), [plotter/diagnostics.yaml](../../../interface-sets/plotter/diagnostics.md), [printer/diagnostics.yaml](../../../interface-sets/printer/diagnostics.md), [prusa/diagnostics.yaml](../../../interface-sets/prusa/diagnostics.md), [smoothie-glcd/diagnostics.yaml](../../../interface-sets/smoothie-glcd/diagnostics.md), [universal/diagnostics.yaml](../../../interface-sets/universal/diagnostics.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4265/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+89/−307).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+157/−108).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+22/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+181/−90).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/diagnostics/overview.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 58. At 800×480 the six primary controls and two lower routes are visible, but Idle is isolated at the left and the small SD/fact rows are visually subordinate to large navigation buttons. At 360 the SD row begins at the scroll edge; at 256×144 it is visible but subsequent facts are offscreen. The 640×172 stack of three full-width Inputs, Power and Network strips costs most of the first view. Existing sd_status and key_value instances have useful independent sources; a combined green health indicator would overstate the evidence. Proposal 1: key_value · accept | n25 | Unify the text-only compact facts with direct-bound key_value nodes for address, probe and voltage. Use inline pairs when complete text fits; stack long addresses or retain wrapped text beyond the 80-character limit. Preserve known/volt/non-null validation, zero, stale age and No reading. Use Voltage as the term when the value already includes V. | Improves consistent scanning without the unverified green thresholds of power_status or a duplicate state-array pipeline. Proposal 2: stack · accept | diagnostic_links | On 640×172 put Inputs, Power and Network in one equal-width small-gap row beneath Refresh/Connection/Alarms; try two columns of paired health facts below. On round test a two-column secondary link arrangement within the safe chord. Keep the successful 800 grid and align its icon-caption groups consistently. Keep Axis observations and Detect machine as separate labeled pushes. | Exposes measurements earlier than the current three wide strips without changing the destinations or restored Live inputs appearance. Proposal 3: scroll_area · revise | n16 | Retain a functioning parent viewport or use one vertical fill scroll_area with a11y.label: Machine diagnostics, fade:false where a runtime cue exists, and naturally sized children. Keep Back/Home/Stop outside. Verify physical scrolling through passive rows independently of focus jumps to Axis observations and Detect machine. | The existing continuation markers already suggest scrolling. A second viewport or default fade would risk covering the last reading. Passive facts also need physical reading access, not only focus on links. Proposal 4: label · revise | n6 | Use the existing centered text primitive or a measured centered group. Map absent, empty and unknown spellings to Waiting for status, preserve real mode text and show stale only from a supported indication. Keep the Refresh label identifiable during its delivery states and gate duplicate pending activation without changing the refresh_status intent. | label has no direct text-centering prop; missing or empty machine_state is not by itself a stale report. Proposal 5: tag · additional | Alarms navigation button | Where room permits, place a passive error tag beside the button only for a positive machine.alarm_messages count or an alarm-prefixed machine state, using concise bound text and the health screen's predicate. Keep the button's push unchanged. | Highlights reported alarms without implying that Idle or an unavailable count means clear. Checks/uncertainties: Check all nine hosts, IPv6 and empty address, Probe false/zero, SD present/absent/unknown, voltage zero, wrong unit, stale age and future timestamps. | Test Refresh once per activation, pending, not sent and uncertain; no automatic poll inferred. Check local connection.yaml and axis-info.yaml resolution, restoration after Inputs and all other pushes. | Compare first-fold facts, fit, theme and focus on all four sizes. Preserve the restored Live inputs screen itself. | No positive alarm, real SD, healthy power or populated network fixture is shown. Alarm availability across every caller and automatic observation support need verification.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/diagnostics.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: The dense diagnostic value table is legible at native resolution and unknowns explicit, but the standalone Idle headline has no label identifying what is idle. recommendation: Label motion state explicitly; keep unavailable sensor/data values independent.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/diagnostics.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Portrait diagnostic list shows all key categories and four data states, then axis observations/detect machine. recommendation: Good structured stacking; label Idle as motion status and keep unknown telemetry.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/diagnostics.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Portrait light theme exposes all diagnostics categories and unknown values; no apparent clipping. recommendation: Preserve visual order, test contrast under real panel lighting.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/diagnostics.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Round diagnostic footer buttons visually overlap text/glyphs and bottom data card is clipped. recommendation: Use shorter responsive footer labels or simpler composition; keep Back/Home/Stop visually distinct and verify hit targets.

### Historical comparison or proposal — component-adoption-gallery.html #diagnostics-micro
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#diagnostics-micro). Historic evidence; reconcile actual current revision before acting.

Open Network on a short panel: Earlier version. The screen source has changed since this capture. All three links fit in one row. The host card reading now fits directly below them. Test 248 checks the visible bounds of all three links after resizing.

### Historical comparison or proposal — component-adoption-gallery.html #diagnostics-overview
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#diagnostics-overview). Historic evidence; reconcile actual current revision before acting.

Read the host and machine observations without scrolling: Earlier version. The screen source has changed since this capture. Inputs, Power and Network share a row. All four readings fit below them, followed by Axis observations and Detect machine. Without a configured probe, voltage takes the full row. Simulation test 248 checks the links after resize and verifies card presence and absence. An additional render omits the probe.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/diagnostics.yaml: 3.49-inch bar, landscape cnc/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/diagnostics.yaml: 3.49-inch bar, landscape laser/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/diagnostics.yaml: 3.49-inch bar, landscape lathe/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/diagnostics.yaml: 3.49-inch bar, landscape marlin/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/diagnostics.yaml: 3.49-inch bar, landscape plotter/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/diagnostics.yaml: 3.49-inch bar, landscape printer/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/diagnostics.yaml: 3.49-inch bar, landscape prusa/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/diagnostics.yaml: 3.49-inch bar, landscape smoothie-glcd/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/diagnostics.yaml: 3.49-inch bar, landscape universal/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/diagnostics.yaml: 2.41-inch cnc/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/diagnostics.yaml: 2.41-inch laser/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/diagnostics.yaml: 2.41-inch lathe/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/diagnostics.yaml: 2.41-inch marlin/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/diagnostics.yaml: 2.41-inch plotter/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/diagnostics.yaml: 2.41-inch printer/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/diagnostics.yaml: 2.41-inch prusa/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/diagnostics.yaml: 2.41-inch smoothie-glcd/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/diagnostics.yaml: 2.41-inch universal/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/diagnostics.yaml: 1.85-inch round cnc/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/diagnostics.yaml: 1.85-inch round laser/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/diagnostics.yaml: 1.85-inch round lathe/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/diagnostics.yaml: 1.85-inch round marlin/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/diagnostics.yaml: 1.85-inch round plotter/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/diagnostics.yaml: 1.85-inch round printer/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/diagnostics.yaml: 1.85-inch round prusa/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/diagnostics.yaml: 1.85-inch round smoothie-glcd/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/diagnostics.yaml: 1.85-inch round universal/diagnostics.yaml 10 10.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/diagnostics.yaml: 3.49-inch bar, portrait cnc/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/diagnostics.yaml: 3.49-inch bar, portrait laser/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/diagnostics.yaml: 3.49-inch bar, portrait lathe/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/diagnostics.yaml: 3.49-inch bar, portrait marlin/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/diagnostics.yaml: 3.49-inch bar, portrait plotter/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/diagnostics.yaml: 3.49-inch bar, portrait printer/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/diagnostics.yaml: 3.49-inch bar, portrait prusa/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/diagnostics.yaml: 3.49-inch bar, portrait smoothie-glcd/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/diagnostics.yaml: 3.49-inch bar, portrait universal/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s23
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s23). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/diagnostics.yaml: Machine diagnostics: A stethoscope separates diagnosis from configuration. Missing storage data is named in the readout instead of leaving a dash.

### Historical comparison or proposal — astra-screen-design.html #diagnostics-0-6
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#diagnostics-0-6). Historic evidence; reconcile actual current revision before acting.

A centered machine state and a readable diagnostic action cluster: Now fully in view — SD present Center the live machine state beneath the title so it anchors the choice between refreshing, checking connectivity and investigating alarms. On the narrow portrait bar, give each action a full-width row to recover the truncated Connection label, reclaiming space from oversized reading cards. On round displays, give Connection more width and use compact inline labels to protect the circular edges. On the shortest panels, reduce reading-card padding to make scrolling through observations more efficient. Preserve the existing landscape action rail, wide-panel navigation, reading bindings, Back and Stop. The narrow portrait and small-round roots lack a title symbol, which requires a structural edit outside this patch. Verify populated alarms, long network addresses, device coverage, observation refresh, focus reveal, round-edge clearance and companion navigation frames. Unpictured sizes and conditional states remain unverified. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #diagnostics-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#diagnostics-0-2). Historic evidence; reconcile actual current revision before acting.

A centered machine state and a readable diagnostic action cluster: Refresh · 51 × 53 → 166 × 32 px Center the live machine state beneath the title so it anchors the choice between refreshing, checking connectivity and investigating alarms. On the narrow portrait bar, give each action a full-width row to recover the truncated Connection label, reclaiming space from oversized reading cards. On round displays, give Connection more width and use compact inline labels to protect the circular edges. On the shortest panels, reduce reading-card padding to make scrolling through observations more efficient. Preserve the existing landscape action rail, wide-panel navigation, reading bindings, Back and Stop. The narrow portrait and small-round roots lack a title symbol, which requires a structural edit outside this patch. Verify populated alarms, long network addresses, device coverage, observation refresh, focus reveal, round-edge clearance and companion navigation frames. Unpictured sizes and conditional states remain unverified. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #diagnostics-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#diagnostics-0-3). Historic evidence; reconcile actual current revision before acting.

A centered machine state and a readable diagnostic action cluster: Connection · 81 × 18 → 93 × 18 px Center the live machine state beneath the title so it anchors the choice between refreshing, checking connectivity and investigating alarms. On the narrow portrait bar, give each action a full-width row to recover the truncated Connection label, reclaiming space from oversized reading cards. On round displays, give Connection more width and use compact inline labels to protect the circular edges. On the shortest panels, reduce reading-card padding to make scrolling through observations more efficient. Preserve the existing landscape action rail, wide-panel navigation, reading bindings, Back and Stop. The narrow portrait and small-round roots lack a title symbol, which requires a structural edit outside this patch. Verify populated alarms, long network addresses, device coverage, observation refresh, focus reveal, round-edge clearance and companion navigation frames. Unpictured sizes and conditional states remain unverified. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved43
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved43). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/diagnostics.yaml: Machine diagnostics: Reduce padding in the passive readings. The network address value now fits with its label.

### Historical comparison or proposal — screen-layout-trials.html #saved43
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved43). Historic evidence; reconcile actual current revision before acting.

Machine diagnostics: Reduce padding in the passive readings. The network address value now fits with its label.

### Historical comparison or proposal — shift-notes.html #iris-r7-screen-ff35faf3fed39d8350d6098b
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r7-screen-ff35faf3fed39d8350d6098b). Historic evidence; reconcile actual current revision before acting.

laser · diagnostics.yaml: shared/machine-v1/diagnostics/overview.yaml · synthetic-connected-idle-v1 Observed: The dense diagnostic value table is legible at native resolution and unknowns explicit, but the standalone Idle headline has no label identifying what is idle. Recommendation: Label motion state explicitly; keep unavailable sensor/data values independent.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-c3da2211309d480784f39ddd
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-c3da2211309d480784f39ddd). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/diagnostics.yaml: cnc/diagnostics.yaml: shared/machine-v1/diagnostics/overview.yaml · synthetic-connected-idle-v1 Observed: Portrait diagnostic list shows all key categories and four data states, then axis observations/detect machine. Recommendation: Good structured stacking; label Idle as motion status and keep unknown telemetry.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-c3da2211309d480784f39ddd
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-c3da2211309d480784f39ddd). Historic evidence; reconcile actual current revision before acting.

cnc/diagnostics.yaml: shared/machine-v1/diagnostics/overview.yaml · synthetic-connected-idle-v1 Observed: Portrait diagnostic list shows all key categories and four data states, then axis observations/detect machine. Recommendation: Good structured stacking; label Idle as motion status and keep unknown telemetry.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-d2af1c096a45c4c2eb9ea791
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-d2af1c096a45c4c2eb9ea791). Historic evidence; reconcile actual current revision before acting.

plotter/diagnostics.yaml: shared/machine-v1/diagnostics/overview.yaml · synthetic-connected-idle-v1 Observed: Portrait light theme exposes all diagnostics categories and unknown values; no apparent clipping. Recommendation: Preserve visual order, test contrast under real panel lighting.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-d2af1c096a45c4c2eb9ea791
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-d2af1c096a45c4c2eb9ea791). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/diagnostics.yaml: plotter/diagnostics.yaml: shared/machine-v1/diagnostics/overview.yaml · synthetic-connected-idle-v1 Observed: Portrait light theme exposes all diagnostics categories and unknown values; no apparent clipping. Recommendation: Preserve visual order, test contrast under real panel lighting.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-7711be40ceddb09850835c3e
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-7711be40ceddb09850835c3e). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/diagnostics.yaml: shared/machine-v1/diagnostics/overview.yaml · synthetic-connected-idle-v1 Observed: Round diagnostic footer buttons visually overlap text/glyphs and bottom data card is clipped. Recommendation: Use shorter responsive footer labels or simpler composition; keep Back/Home/Stop visually distinct and verify hit targets.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-7711be40ceddb09850835c3e
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-7711be40ceddb09850835c3e). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/diagnostics.yaml: smoothie-glcd/diagnostics.yaml: shared/machine-v1/diagnostics/overview.yaml · synthetic-connected-idle-v1 Observed: Round diagnostic footer buttons visually overlap text/glyphs and bottom data card is clipped. Recommendation: Use shorter responsive footer labels or simpler composition; keep Back/Home/Stop visually distinct and verify hit targets.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../../docs/research/screen-reviews/cnc/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/diagnostics.yaml: # CNC Diagnostics Reviewed the default-theme initial browser renders at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized from the harness JPEG to target dimensions, and the two larger geometries were checked in scaled previews. Exact hashes and reproduction are in the [capture matrix](browser-capture-matrix.md). Round hides the distinguishing word of Machine diagnostics. The menu controls are visible and footer remains separate. The landscape overview shows several status groups. See the [shared cause ledger](../shared-causes.md) for the scroll marker and round title. Alternate themes, focus, scrolling and native behavior remain open where applicable. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../../docs/research/screen-reviews/laser/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/diagnostics.yaml: # Laser diagnostics ## Browser initial 256×144 Inputs, Power and Network fit. The SD status card reaches the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `20e51bb2c96fac52a7e8c186f6b22dcb3266f5bdb95d18bdd7fe97ca03dea8f7`. Historical round Laser browser replay JPEG SHA-256 `8398d9fd2cbf059afeb388604100d3ccc966ca9123bc2be70f63a89fa2b0545d`. The heading ellipsizes. Inputs, Power and Network fit; the SD card begins at the scroll edge. Historical desktop Laser browser replay JPEG SHA-256 `334cf4a8f864a16ac847e59915d6b6fba2edcdfce4e68b34f7cdbbfface71e6e`. Three diagnostic destinations and four reading cards fit, with Alarms and Axis observations above the footer. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../../docs/research/screen-reviews/lathe/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/diagnostics.yaml: # Lathe diagnostics ## Browser initial 256×144 Inputs, Power and Network fit. The SD status card reaches the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `3b5c9360011a147a37492519d37570a2665973313e09df379e42b9aa33c23517`. Historical round Lathe browser replay JPEG SHA-256 `d629ed3cd6cc5d80c0342ac23c03a4bb949a7dff0c58145d7ecb653a0a06edf5`. Three diagnostic links fit. The next card starts near the scroll cue. Historical desktop Lathe browser replay JPEG SHA-256 `c568eb513c9932bfc67f5c603c4aa3c3019ac312e12453478279e99cc403ee4e`. Diagnostic destinations and readings fit above the footer. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../../docs/research/screen-reviews/marlin/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/diagnostics.yaml: # Machine diagnostics Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact initial browser screen at 256×144 (JPEG `245308f829733627d5fac3df96522fa16c7e3083333fb6f60bf87adb2319cde9`). Inputs, Power, Network and the unavailable SD reading are legible. Back and Stop stay visible. Lower readings are outside the initial scroll window. ## Historical round fixture overview 360×360 engine viewport, scaled preview, synthetic fixture. The heading truncates at “Machine…”. Inputs, Power and Network fit, with SD present at the lower crop. See the [shared round title work](../host/round-header-fit.md). No control was activated. JPEG SHA-256 `5201b930abfc67a0ad22b03a579f5d3d3f85d03268bd9a3396e5e858ece6c1d7`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `598ee125ff12562664d3db9684262704d933e3303411647f4ca980d875a41e0d` for marlin. Inputs, Power and Network fit, along with four unset observations and the Alarms and Axis observations links. More content follows the scroll cue. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../../docs/research/screen-reviews/plotter/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/diagnostics.yaml: # Machine diagnostics Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact initial browser screen at 256×144 (JPEG `71fd14d6c5527026324a61807aa1161f91685f22ebd0528b38c7723e5cabdd11`). Inputs, Power, Network and the unavailable SD reading are legible. Back and Stop stay visible. Lower readings are outside the initial scroll window. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../prusa/diagnostics.md#historical-round-browser-overview). No control was activated. JPEG SHA-256 `629987fc5cabe7dd7e2d51504681fb3254af94d29fa5e773fe7e862db3225942`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2fee203cf4f9bdd4902d143cbe1627c0ba1523e36454219c6dc0fe6d27ecfd40` for plotter. Inputs, Power and Network fit, along with four unset observations and the Alarms and Axis observations links. More content follows the scroll cue. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../../docs/research/screen-reviews/printer/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/diagnostics.yaml: # Diagnostics Source is `examples/interface-sets/printer/diagnostics.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `87d26f3b5caf91d8b727bde4036d9a25a5ddb97f475fee21cfd3042586ea80ec`). Inputs, Power and Network fit under the two-line title. Subsequent content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `e03eabff3e9973e05feb3bfd28bbd07606003d5ee4ff98f0f7522adaa90fcc19`. Three diagnostic destinations fit. The SD reading starts near the footer. Historical desktop Printer browser replay JPEG SHA-256 `a6bd4ee82300796bfdff2c583ddb8a434b15c9d2ae1bc0630dace5de3761b2e9`. The diagnostic destinations and readings fit. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../../docs/research/screen-reviews/prusa/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/diagnostics.yaml: # Machine diagnostics Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact initial browser screen at 256×144 (JPEG `dc33f04631856aa552b680b3a3962bf632d89f3931b2e0a1747d2a586055fdb3`). Inputs, Power, Network and the unavailable SD reading are legible. Back and Stop stay visible. Lower readings are outside the initial scroll window. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The header truncates at “Machine…”. Inputs, Power and Network fit. SD present reaches the lower body clip. See the [shared round title work](../host/round-header-fit.md). No control was activated. JPEG SHA-256 `629987fc5cabe7dd7e2d51504681fb3254af94d29fa5e773fe7e862db3225942`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `87136474516d9f450b200ef963b8defe0cf69d209344359e31efe234f3d34490` for prusa. Inputs, Power and Network and the four unset observations fit. Alarms and Axis observations fit, with further destinations below the scroll cue. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../../docs/research/screen-reviews/smoothie-glcd/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/diagnostics.yaml: # Smoothie Glcd diagnostics ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/diagnostics.md). SHA-256 `3b5c9360011a147a37492519d37570a2665973313e09df379e42b9aa33c23517`. Alternate states and interactions need separate evidence. ### Historical Smoothieware GLCD round initial view 360×360 browser viewport. The historical title truncates. Inputs, Power and Network fit, with SD status below the scroll edge. Exact JPEG SHA-256 `81537da927d6281f767babbee56758b46d2d9f541d6b1f6eda80e3d6a8695587` for smoothie-glcd. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `076545b2dc06d1326beb54d139a59e6e651bbd77a68f94d166162ba3ccc4dcdd` for smoothie-glcd. Inputs, Power and Network and the four unset observations fit. Alarms and Axis observations fit, with further destinations below the scroll cue. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../../docs/research/screen-reviews/universal/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/diagnostics.yaml: # Diagnostics Source is `examples/interface-sets/universal/diagnostics.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `3d547383bde5e33e7813c2597a73e6508341d1599c4c71171db612d9bcbe2878`). Inputs, Power and Network fit under the two-line title. Subsequent content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `e30d4019c0e4c1630c05e26e260c225386d561b3d138e5976c1c91616dd670a1`. Three links and the missing SD reading fit. Historical desktop Universal browser replay JPEG SHA-256 `4d7f02ff9555bf4356d823516e4e31beb93c0ad48cb5ed2c5cb04193362ca1f9`. Diagnostic navigation and status cards fit above the fixed footer. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S2 actual operator navigation
Read-only synthetic cnc, esp-round; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R13-S2-F4: Diagnostics exposes Inputs, Power and Network; the next row is partially visible below.; R13-S2-F6: Back restores Inputs highlight; the partial next row remains at the scroll edge.. See docs/research/shift-notes.html#ref-R13-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S2 actual operator navigation
Read-only synthetic cnc, 1440p; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R14-S2-F3: Diagnostics exposes all principal buttons and the power observation route.; R14-S2-F5: Back restores Power selection.. See docs/research/shift-notes.html#ref-R14-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S4 actual operator navigation
Read-only synthetic lathe, esp-square; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R14-S4-F5: Machine diagnostics shows Inputs, Power, Network and the lower scroll edge.; R14-S4-F7: Back restores Network focus.. See docs/research/shift-notes.html#ref-R14-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S14 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R14-S14-F5: Diagnostic overview shows Idle and core observation controls; lower entries scroll.. See docs/research/shift-notes.html#ref-R14-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S15 actual operator navigation
Read-only synthetic printer, esp-round; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R14-S15-F3: Sensor info opens shared Diagnostics, where the next row is partially visible below.. See docs/research/shift-notes.html#ref-R14-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S19 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R14-S19-F5: Diagnostics displays Idle and visible categories; lower rows scroll.. See docs/research/shift-notes.html#ref-R14-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S1 actual operator navigation
Read-only synthetic cnc, panel-portrait; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S1-F3: Diagnostic overview shows the power observation entry.. See docs/research/shift-notes.html#ref-R15-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S2 actual operator navigation
Read-only synthetic cnc, esp-square; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S2-F5: Diagnostics exposes Inputs.. See docs/research/shift-notes.html#ref-R15-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S5 actual operator navigation
Read-only synthetic laser, 144p; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S5-F5: Tiny diagnostics fits Refresh, Connection and Alarms; SD state unknown.; R15-S5-F6: Refresh is visible before click.; R15-S5-F7: Not sent after visible click.; R15-S5-F8: Blocked negative-control endpoint.. See docs/research/shift-notes.html#ref-R15-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S7 actual operator navigation
Read-only synthetic plotter, vga; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S7-F4: Diagnostics overview offers Inputs.. See docs/research/shift-notes.html#ref-R15-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S11 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S11-F5: Diagnostic overview fits all visible observation destinations.; R15-S11-F6: Refresh before click.; R15-S11-F7: Not sent after click.; R15-S11-F8: Same endpoint preserved.. See docs/research/shift-notes.html#ref-R15-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S12 actual operator navigation
Read-only synthetic printer, esp-square; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S12-F3: Sensor info reaches diagnostic overview with scroll edge.; R15-S12-F4: Refresh visible before click.; R15-S12-F5: Not sent after click.; R15-S12-F6: Same negative-control endpoint.. See docs/research/shift-notes.html#ref-R15-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S14 actual operator navigation
Read-only synthetic cnc, panel-portrait; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S14-F3: Overview reveals Power.; R15-S14-F7: Back restores Power.. See docs/research/shift-notes.html#ref-R15-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S15 actual operator navigation
Read-only synthetic cnc, esp-square; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S15-F5: Diagnostics exposes Inputs.; R15-S15-F9: Back highlights Inputs.. See docs/research/shift-notes.html#ref-R15-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S18 actual operator navigation
Read-only synthetic laser, 144p; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S18-F5: Diagnostic overview shows Host SD Unknown and visible read-only Refresh.; R15-S18-F6: Refresh before click.; R15-S18-F7: Refresh after verified response; same view.. See docs/research/shift-notes.html#ref-R15-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S20 actual operator navigation
Read-only synthetic plotter, vga; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S20-F4: Diagnostics shows Inputs.; R15-S20-F8: Back highlights Inputs.. See docs/research/shift-notes.html#ref-R15-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S24 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S24-F5: Diagnostics includes readback entries and Refresh.; R15-S24-F6: Before Refresh.; R15-S24-F7: Verified readbacks; Refresh remains on diagnostics.. See docs/research/shift-notes.html#ref-R15-S24, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S25 actual operator navigation
Read-only synthetic printer, esp-square; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R15-S25-F3: Diagnostic overview has a scroll boundary.; R15-S25-F4: Before Refresh.; R15-S25-F5: Verified readbacks; Refresh label remains and no state change.. See docs/research/shift-notes.html#ref-R15-S25, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S12 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R22-S12-F3: Machine diagnostics reports Probe triggered.; R22-S12-F6: Diagnostics.. See docs/research/shift-notes.html#ref-R22-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S13 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R22-S13-F6: Machine diagnostics.. See docs/research/shift-notes.html#ref-R22-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S19 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R22-S19-F6: Machine diagnostics.; R22-S19-F9: Back to diagnostics.. See docs/research/shift-notes.html#ref-R22-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R24-S3-F4: Diagnostics Power is visible; scroll cue below.; R24-S3-F7: Back to Diagnostics; Power focus restored.. See docs/research/shift-notes.html#ref-R24-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S10 actual operator navigation
Synthetic read-only browser preview lathe, wide; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R24-S10-F4: Diagnostics shows the observed machine state; Power link accessible.; R24-S10-F7: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S11 actual operator navigation
Synthetic read-only browser preview laser, small-panel; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R24-S11-F4: Diagnostics shows the observed machine state; Power link accessible.; R24-S11-F7: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S14 actual operator navigation
Synthetic read-only browser preview lathe, long-bar-portrait; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R24-S14-F4: Diagnostics shows the observed machine state; Power link accessible.; R24-S14-F7: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S8 actual operator navigation
Synthetic read-only browser preview printer, esp-square; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R25-S8-F3: Diagnostics shows Idle, primary links and scroll cue.; R25-S8-F4: Verified diagnostics.. See docs/research/shift-notes.html#ref-R25-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S9 actual operator navigation
Synthetic read-only browser preview printer, panel-landscape; staged YAML SHA-256 601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5. R25-S9-F5: Idle diagnostic list shows unknown storage and no readings.; R25-S9-F6: Verified diagnostic route.. See docs/research/shift-notes.html#ref-R25-S9, exact trace and actual capture. No production change or physical qualification.
