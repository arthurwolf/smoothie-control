# Machine diagnostics — screen design history

**Source:** [diagnostics.yaml](diagnostics.yaml) · ID `universal-large-diagnostics` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f8b5b9b67337eedd781f5b6c7a9db75e2067bf94be0d9353060cd0b97760c033` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Machine health readings in one place, with links to alarms, inputs, power, network and detection.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `button` (20), `navigate` (20), `text` (10), `key_value` (6), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `machine_request` (2), `refresh_status` (2), `sd_status` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Machine diagnostics`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Waiting for status`, `Refresh`, `Refresh status`, `Connection`, `Alarms`, `Inputs`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for status" : text(machine.machine_state)`, `text(machine.network.ip ?? "No reading")`, `text(machine.probe ?? "No reading")`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [Diagnostics] Machine diagnostics
- Universal workspace > [Settings] Settings and information > [Health] Machine health > [Diagnostics] Machine diagnostics
- Universal workspace > [Settings] Settings and information > [Manual console] Manual console > [Diagnostics] Machine diagnostics

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `connection.yaml`, `alarms.yaml`, `live-inputs.yaml`, `live-power.yaml`, `live-network.yaml`, `discovery.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [console.md](console.md), [health-center.md](health-center.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1871/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3789/−455).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+76/−4094).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+97/−38).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+81/−24).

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

Catalogue case 301. The 800×480 diagnostics body repeats Idle from the rail, then presents Refresh, Connection and Alarms, followed by Inputs, Power and Network links detached from the observations below. Host SD card is Unknown and the network and probe are missing; voltage and the last routes are offscreen. At 360 the three top actions crowd Connection, and the 640×172 viewport cuts the action row. At 256×144 only generic status is visible. A useful redesign associates each report with its destination without turning a reading into a switch or changing Live inputs. Proposal 1: panel · accept | n22, n24–n29, n32–n43 | Use plain stretched task groups on wide rectangles: retain the three top controls, then place subsystem links beside their associated readings where measured widths allow. Center the short mode and normalize unknown/empty cases like the rail. Use a single column or two labeled tools per row on narrow chords instead of crowding Connection. | Exposes more actionable health evidence while preserving destination names and the restored Live inputs appearance. Proposal 2: key_value · accept | n35, n38, n41 | Pair Network address with Network, Probe with Inputs and Voltage with Power. Use stacked layout for long addresses and narrow widths, inline for short reports. Preserve n41 validity, volt, nonnull and observed_at checks; label Voltage once and retain V with the value. Treat empty network strings as No reading. | Avoids scrolling past a link to learn whether its reading needs attention. Proposal 3: scroll_area · revise | n24–n43 | Use one labeled vertical scroll_area with sizing fill, nonshrinking grouped rows, and fade false when a continuation indicator is already present. Keep mode and the first diagnostic action ahead of generic facts on retained compact roots. Do not nest the SD or address observations in another vertical scroll owner. Keep Back/Home/Stop outside. | The proposed viewport needs an explicit relationship to the existing panel layout and a way to read passive content with physical inputs. Proposal 4: alert · additional | n24 Refresh | Keep the refresh_status button identifiable as Refresh, showing Checking… while pending. Add a short nonclosable warning for not_sent or uncertain using screen.status_refresh_delivery, and guard against duplicate pending activation. Avoid creating a second Refresh action. | An operator can distinguish the remedy from the failed request without interpreting a missing observation as a delivery failure. Checks/uncertainties: Exercise all eight diagnostic actions and confirm that only Refresh submits refresh_status; Connection, Alarms, Inputs, Power, Network, Axis observations and Detect machine remain pushes. | Check machine_state empty/unknown, IP and probe missing, nonboolean probe, stale voltage age, wrong unit, zero volts, SD missing versus unknown, and a full populated fixture. | Test touch, wheel, keyboard, encoder, joystick and two-button access to the final route, passive text scrolling, return, resize and recovery; compare wide, round and short layouts and larger eligible workspaces. | No populated power or network view, long-address fit, current refresh lifecycle or visible final action is demonstrated. A power_status substitution would lose the voltage precision and stale-age semantics.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/diagnostics.yaml 10 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/diagnostics.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/diagnostics.yaml 10 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/diagnostics.yaml 14 0.0 x 6.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/diagnostics.yaml 14 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — diagnostics.md
Source: [diagnostics.md](../../../docs/research/screen-reviews/universal-large/diagnostics.md). Historic evidence; reconcile actual current revision before acting.

# Machine diagnostics Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact initial browser screen at 256×144 (JPEG `8af6f97d3ff4c8ee40a7da8f08e3682033cd5e5e299c76938d1b0a61f59d6562`). Inputs, Power, Network and the unavailable SD reading are legible. Back and Stop stay visible. Lower readings are outside the initial scroll window. ### Historical Universal Large round initial viewport Browser replay JPEG SHA-256 `a945c42c37841d2a3082d7b0b5be6eb86e1c06c13f4d5d8b5437f48ea6e9920b` for universal-large. The title truncates to “Machine…”. Inputs, Power and Network fit. The SD row begins at the scroll edge. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `5d575e26f0e562668e6d4c54e79b721451784993798c4b067c9d6d020d8c89e9` for universal-large. Inputs, Power and Network and the four unset observations fit. Detected peripherals fits just above the scroll cue beside the sidebar. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R15 R15-S10 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 f8b5b9b67337eedd781f5b6c7a9db75e2067bf94be0d9353060cd0b97760c033. R15-S10-F3: Diagnostics fits the main observation controls and readback rows.; R15-S10-F4: Refresh visible before click.; R15-S10-F5: Not sent after click.; R15-S10-F6: Same endpoint preserved.. See docs/research/shift-notes.html#ref-R15-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S23 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 f8b5b9b67337eedd781f5b6c7a9db75e2067bf94be0d9353060cd0b97760c033. R15-S23-F3: Large diagnostics exposes observation controls, substantial unused lower region.; R15-S23-F4: Before Refresh.; R15-S23-F5: Verified readbacks, same view with Refresh in focus.. See docs/research/shift-notes.html#ref-R15-S23, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R23 astra-300-1: diagnostic observation grouping
Trial two explicitly labelled diagnostics/observation columns at 800×480 while keeping a single body viewport and original ordered actions/guards. Actual wide fixture: Inputs/Power/Network routes open and Back restores origin focus, Home return verified. Small original already fits and draft is not recommended due excess whitespace/shrunk touch targets; Large wide exposes two formerly below-fold links. Bar unchanged; Large bar remained clipped and the route harness could not reach Inputs. No other size/fixture/locale/input qualification. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline aa2bbff38692adcfc5cd15081e2319d310554046915ab8671beefeb83fffdb13; draft 0f20f3421784132db477538dadc06de1225a9d157edcc5e62f94ab2b4edba415. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r23-astra-300-1).
