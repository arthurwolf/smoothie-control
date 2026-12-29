# Machine diagnostics — screen design history

**Source:** [diagnostics.yaml](diagnostics.yaml) · ID `universal-small-diagnostics` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a093cc6b6f920063dc4d496b844ac04e9412e98d651e638b29918db5e459ef02` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Machine health readings in one place, with links to alarms, inputs, power, network and detection.

- Root kind: `container`.
- Component/node kinds in current source: `button` (70), `container` (62), `navigate` (56), `text` (44), `back` (7), `machine_request` (7), `refresh_status` (7), `sd_status` (7), `key_value` (6), `icon` (5), `stack` (1).
- Current visible labels from authored roots (sample, not a render): `Machine diagnostics`, `Waiting for status`, `Refresh`, `Refresh status`, `Connection`, `Alarms`, `Inputs`, `Power`, `Network`, `Host SD card`, `Network address`, `Probe`, `Voltage (V)`, `Axis observations`, `Detect machine`, `Back`.
- Addressable binding references (sample): `(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for status" : text(machine.machine_state)`, `text(machine.network.ip ?? "No reading")`, `text(machine.probe ?? "No reading")`.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Diagnostics] Machine diagnostics
- Machine dashboard > [Settings] Settings and information > [Health] Machine health > [Diagnostics] Machine diagnostics
- Machine dashboard > [Settings] Settings and information > [Manual console] Manual console > [Diagnostics] Machine diagnostics

Outgoing authored navigation targets (sample): `connection.yaml`, `alarms.yaml`, `live-inputs.yaml`, `live-power.yaml`, `live-network.yaml`, `axis-info.yaml`, `discovery.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [console.md](console.md), [health-center.md](health-center.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1218/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3364/−318).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+70/−777).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+119/−90).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+22/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+161/−81).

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

Catalogue case 390. Machine diagnostics at 800×480 is a long stack of shallow rows; Probe and Voltage values sit far from their labels. The small left-aligned Idle line has little presence. The 360 preview reaches Network address before the scroll boundary. Micro already groups Inputs, Power and Network effectively, while the bar spends three rows on them and does not show an observation. Host SD card Unknown and No reading are valid simulated states, not evidence of failed hardware. Proposal 1: key_value · accept | n19, n22 and n25 | Keep direct reason-aware bindings, including known volt unit, null guard and stale age. Use compact stacked Network address and inline Probe/Voltage inside a narrower observation column; omit the duplicate V in the term when the reading already displays its unit. Preserve No reading and valid zero distinctly. | Keeps label/value pairs within one glance and retains freshness that a general power lamp would lose. Proposal 2: stack · accept | diagnostic_links and n11–n13 | Extend the small-gap equal-width Inputs, Power and Network row to the bar and roomy roots where measured captions fit. Keep symbols with labels, preserve the existing Live inputs route and appearance, and match Axis positions naming at its link. | Reclaims two bar rows and exposes useful readings earlier. Proposal 3: panel · accept | Machine diagnostics | At 800×480 use two plain growing panels below the centered state: primary diagnostic actions and links on one side, the SD and bound observation group on the other. Use a subtle common surface only for passive facts and distinct borders for actions. | Clarifies what can be activated while avoiding the very long Probe/Voltage scan. Proposal 4: scroll_area · accept | n16 through n27 | Provide one continuous bounded body for overflow on round, micro and bar, with clear scroll cue. Keep Refresh and important alarms accessible and the exit shell fixed. Do not nest another vertical scrolling panel. | Preserves last observations and discovery access even when the compact first viewport is full. Proposal 5: label · revise | n6 | Use centered foreground primitive text for a short standalone state, or a measured centered stack that actually centers the expanded label text. Treat blank, both Unknown casings and absent usable timestamp as waiting; keep reported Alarm, Hold and Run explicit without deriving a health verdict. | label's expanded child grows within a row but has no exposed text_align property. The current n6 binding also special-cases only lowercase unknown. Proposal 6: alert · additional | n8/n7 Refresh outcome | Keep the actual refresh_status action and recognizable Refresh caption. Inhibit repeat while its established status_refresh_delivery is pending and display a short nonclosable local reason for not_sent or uncertain, replacing rather than duplicating the compact failure caption where needed. | Distinguishes a failed refresh from missing measurements and avoids repeated requests while waiting. Checks/uncertainties: Compare exact actions by resolved root: compact n8/n9 are not the ordinary Refresh/Connection pair. Check all pushes, including axis-info.yaml and discovery.yaml. Keep the restored Live inputs cards, muted centered captions, larger values and rounded surfaces untouched. | Test missing, long IPv6, empty and valid address data; Probe false versus absent; voltage zero, signed, stale with age, future timestamp and wrong units. Confirm Host SD card's machine.sd_present actually represents the named host storage. | Compare 800 two-panel grouping, 360 chord, 256×144 and 640×172 continuation cues with touch and physical focus through the last discovery action, Back and resize. | No populated hardware or refresh cadence is supplied. Historical power_status would omit validity/age and could signal healthy without verified thresholds; meter lacks a range, console_log has no supplied history, and definition_list would require an absent live-list writer.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Long-bar has appropriate right nav rail; only three diagnostic categories fit, tiny scroll marker. recommendation: Give a legible more-items cue, test actual scrolling with mouse and constrained controls.

### Historical comparison or proposal — component-adoption-gallery.html #host-card-presence
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#host-card-presence). Historic evidence; reconcile actual current revision before acting.

Identify the host card slot: Earlier version. The screen source has changed since this capture. The panel identifies the slot and spells out Present. The controller file list is independent of this host observation. Core test 248 checks host observations across eleven interfaces, including missing and stale readings. The test only injects simulated snapshots.

### Historical comparison or proposal — component-adoption-gallery.html #probe-status
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#probe-status). Historic evidence; reconcile actual current revision before acting.

Read probe status above the footer: The complete probe reading now fits above Back and Home. The network address keeps its own line. Neither missing observation is shown as a negative result.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/diagnostics.yaml 8 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/diagnostics.yaml 10 15.8 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/diagnostics.yaml 10 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/diagnostics.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/diagnostics.yaml 10 35.5 x 3.8

### Historical comparison or proposal — astra-screen-design.html #diagnostics-1-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#diagnostics-1-5). Historic evidence; reconcile actual current revision before acting.

A centered machine state and a readable diagnostic action cluster: Connection · 71 × 28 → 90 × 28 px Center the live machine state beneath the title so it anchors the choice between refreshing, checking connectivity and investigating alarms. On the narrow portrait bar, give each action a full-width row to recover the truncated Connection label, reclaiming space from oversized reading cards. On round displays, give Connection more width and use compact inline labels to protect the circular edges. On the shortest panels, reduce reading-card padding to make scrolling through observations more efficient. Preserve the existing landscape action rail, wide-panel navigation, reading bindings, Back and Stop. The narrow portrait and small-round roots lack a title symbol, which requires a structural edit outside this patch. Verify populated alarms, long network addresses, device coverage, observation refresh, focus reveal, round-edge clearance and companion navigation frames. Unpictured sizes and conditional states remain unverified. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-687ee92da348df0a3380d522
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-687ee92da348df0a3380d522). Historic evidence; reconcile actual current revision before acting.

universal-small/diagnostics.yaml: diagnostics.yaml · synthetic-connected-idle-v1 Observed: Long-bar has appropriate right nav rail; only three diagnostic categories fit, tiny scroll marker. Recommendation: Give a legible more-items cue, test actual scrolling with mouse and constrained controls.

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../docs/research/screen-reviews/universal-small/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

# Machine diagnostics Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact initial browser screen at 256×144 (JPEG `245308f829733627d5fac3df96522fa16c7e3083333fb6f60bf87adb2319cde9`). Inputs, Power, Network and the unavailable SD reading are legible. Back and Stop stay visible. Lower readings are outside the initial scroll window. ### Historical Universal Small round initial viewport Browser replay JPEG SHA-256 `9aceb1b418fad361f21ce041cad25c9b6afbd47741c12a446558c17f20020515` for universal-small. The historical header shows “Machine…”. Inputs, Power, Network and the unset SD, network address and probe rows fit by the scroll boundary. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `90538f6c3a2fd91ec6f14501f7e62d7c68b9a1424d5d905e0d7cf0df410d42a7` for universal-small. Inputs, Power and Network and the four unset observations fit. All four lower links fit in the full-width view. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R23 astra-389-3: diagnostic observation grouping
Trial two explicitly labelled diagnostics/observation columns at 800×480 while keeping a single body viewport and original ordered actions/guards. Actual wide fixture: Inputs/Power/Network routes open and Back restores origin focus, Home return verified. Small original already fits and draft is not recommended due excess whitespace/shrunk touch targets; Large wide exposes two formerly below-fold links. Bar unchanged; Large bar remained clipped and the route harness could not reach Inputs. No other size/fixture/locale/input qualification. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline 422f791b2c223eace3659c2b3e6b2de6838404e7f94e272d110a345985ccf6e7; draft 4f6ab645dde3163a783a45de1a8b05c4f5c3ad2181aa9d6d41f3a19259e6db80. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r23-astra-389-3).
