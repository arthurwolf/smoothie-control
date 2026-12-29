# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `universal-large-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6c72956bd33acaa3f9e8d23e569a50a31b41db3bb877080f8aae8b50aca94ac7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (30), `text` (21), `navigate` (17), `button` (12), `menu_link` (8), `card` (6), `divider` (4), `back` (3), `empty_state` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Hotend`, `Target`, `Heater`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Hotend] Heaters
- Universal workspace > [Tasks] Print preparation > [Temperatures] Temperature controls > [Heaters] Heaters

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `heater-presets.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [home.md](home.md), [temperature.md](temperature.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1013/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+108/−58).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+114/−17).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 311. The 800×480, 360 and 640×172 examples show a centered No heaters available result, not populated cards. At 256×144 the generic workspace rail hides the task. The source already repeats separate hotend and heater cards up to 16 each, with role-specific filtering. Hotend target text is explicit; equivalent heater target content is not exposed in the supplied excerpt. The navigation button currently mixes a changing rounded temperature with the device name, making stable identification harder when several devices are present. Proposal 1: card · accept | hotend_card / heater_card | Retain small padding, repeat bounds and profile conditions. Give each card a first-row device-name button with visible navigation affordance and separate measured/target area. Preserve heater=hotend or bed and device=$index; validate array-to-slot identity before the destination can command. Only bypass a single link if it has no unique observation or state after comparison. | Makes the name stable and prevents reading changes from moving the navigation target. Proposal 2: temperature_view · revise | hotend_open / hotend_target / heater_open | Keep each bound device-name button and independently guarded measured and target values keyed by $item.id. Use small custom Celsius views with show_target false and explicit accessible roles/names only when exact representability, full fit and expansion budget are demonstrated. Otherwise use centered, wrapping text with full precision and independent stale/no-reading/unit fallbacks. Verify the heater target source before displaying it. | temperature_view requires an accessibility label, has a literal caption and a maximum precision of two decimals. Multiplying two expanded views and their fallbacks across 32 cards also risks the screen's expansion budget. Proposal 3: tag · accept | hotend_target / heater_open | Use compact noninteractive Stale or Unit mismatch tags in the corresponding measured or target slot; keep No reading in place for absent observations. No warning tag should replace the device name. | Clarifies incomplete telemetry without adding a second navigation step. Proposal 4: scroll_area · revise | hotend_card / heater_card | Keep one labeled vertical scroll_area for both nonshrinking repeat groups only when needed, with the existing filtered empty_state outside that region. Preserve per-class array indexing and restore focus by verified device identity. Consider bypass only at a safe originating navigation action after checking whether the same observations and context survive. | A fill viewport does not by itself establish stable repeat identity, and a lone device card may contain unique observations worth retaining. Checks/uncertainties: Test zero, one, sixteen and combined maximum devices, bed-only and extruder-only profiles, duplicate labels, missing mapping and array/slot disagreement. Inspect expansion counts and the actual repeated IDs. | Verify hotend_open and heater_open push heater-presets.yaml with the correct heater and original device index; no set_output on selection. Compare the delivered target ID with the rendered reading after reorder and reconnect. | Check touch edges, scroll from within cards, wheel, keyboard, encoder, joystick and two-button traversal to the last device; restore focus and scroll after Back and resize. | The empty fixture cannot establish whether the profile lacks heaters or simply lacks mapped device arrays. Populated appearance, stable identity across changes and accessible per-device names remain open.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/heaters.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/heaters.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/heaters.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/heaters.yaml 10 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/heaters.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #heaters-10-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#heaters-10-1). Historic evidence; reconcile actual current revision before acting.

Give heater selection the space it deserves: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Nozzle and Bed are the primary choices. Larger equal-height rows make them easier to select while keeping the list anchored below Heaters and Back and Stop accessible. The narrow portrait and round displays gain substantially larger targets without stacking labels or centering scrollable content. The shortest landscape layouts retain compact rows, with room for two devices at the declared 180-pixel minimum. Universal Large gains a more compact status column with inline progress and centered state, leaving the heater list visually dominant. Fixed row heights preserve predictable scrolling for additional devices, so very tall displays retain some empty space. The unpictured short and large fallback layouts need rendering checks. Verify long device names, populated and empty device lists, unavailable readings, active alarms, focus reveal, round-edge key hints and companion frames for rail movement. Check whether live temperatures can be exposed in the selector and whether device coverage and observation refresh are complete. Universal Large also needs a size-policy review because the requested threshold above 800 × 600 differs from the current 600 × 400 generator minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
