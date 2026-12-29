# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `universal-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `51d633045c9583f3fe55407e5c86454d69330abb63009c2af7dda171bf522af4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (42), `button` (28), `navigate` (21), `text` (15), `card` (8), `back` (7), `empty_state` (7), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Hotend`, `Target`, `Heater`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Hotend] Heaters
- Machine dashboard > [Tasks] Print preparation > [Temperatures] Temperature controls > [Heaters] Heaters

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1470/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+25/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+100/−15).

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

Catalogue case 476. The existing No heaters available state is centered and appropriately quiet at 800×480, 360, 256×144 and 640×172. Preserve it. This route is supposed to receive multiple devices, so the empty fixture is insufficient for assessing populated usability. Roomy roots already repeat cards, while compact roots repeat combined name/reading buttons. The historical heaters card and temperature_view proposals are relevant; gauge, range_slider, stat and graph/sparkline alternatives would impose unsupported ranges, precision or series sources. A preset link is not itself a heater command. Proposal 1: card · accept | hotend_card / heater_card / hotend_open / heater_open | Keep small-padding cards on roomy roots; on compact roots use one compact surface per device with a growing, clearly actionable device-name button and adjacent or stacked passive reading. Preserve the two separate repeats, class visibility, device:$index and heater:hotend versus heater:bed. Do not let measured digits truncate the device identity. | Makes the target of preset navigation unambiguous while using slightly more row height than a combined label. Proposal 2: temperature_view · revise | hotend_open / heater_open / hotend_target | Use the repeated device-name button as the visible identity and sole navigation target. Where measured space and precision allow, render source:custom with known, non-null Celsius value from the same $item.id and show_target:false, plus separately validated reported-target text. A combined view is acceptable only with both valid observations and matched precision, using a different target-absent branch. Provide a verified accessible per-device context. Do not add a bed target until its channel is established. | temperature_view has a fixed 16-character label, a single decimals setting capped at two, and a bound numeric target that expands to a slash suffix even if runtime data becomes missing. It cannot represent a dynamic repeated device name or the existing independent target failure messages by itself. Proposal 3: tag · accept | hotend_target / heater_open | Use small noninteractive status tags for stale measurements, with separate target-stale text when appropriate. Keep No reading and unit mismatch explicit, replacing only the unavailable numeric slot, not the device name. | Prevents a clipped suffix or an unqualified dash from misrepresenting heater state. Proposal 4: scroll_area · accept | hotend_card / heater_card | Put all visible repeated cards or compact rows in one vertical fill viewport with small gaps and an overflow affordance; keep the existing centered empty state and fixed exits outside. Avoid nesting with any existing same-axis scroll container. | Allows all devices to be visited without paginating or compressing touch targets. Checks/uncertainties: Preserve the exact final inventory predicate and four profile-status titles; compare empty, filtered, single hotend, bed only, mixed and 16+16 devices at all sizes. Check the expanded-node budget and complete first/last entries. | Verify measured versus target zero, rounding, fractional values, stale, missing, wrong-unit and unmapped cases independently. Test long similar device labels and body contrast without relying on a clipped suffix. | Verify the two class-specific $index arguments resolve to the intended stable $item.id at the shared presets destination, including removal, reorder, reconnect and Back. No request should be issued by navigating. | Traverse both repeat groups continuously by touch, wheel, encoder, arrows, joystick and buttons. Preserve focus and offset on resize. Assess a lone onward route only if no meaningful readings or explanation are lost. | No actual populated render, bed target binding, repeated accessible association or destination index validation is demonstrated. The current empty view does not prove an absent heater capability.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/heaters.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/heaters.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/heaters.yaml 6 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #heaters-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#heaters-0-3). Historic evidence; reconcile actual current revision before acting.

Give heater selection the space it deserves: Nozzle · 226 × 28 → 226 × 44 px Nozzle and Bed are the primary choices. Larger equal-height rows make them easier to select while keeping the list anchored below Heaters and Back and Stop accessible. The narrow portrait and round displays gain substantially larger targets without stacking labels or centering scrollable content. The shortest landscape layouts retain compact rows, with room for two devices at the declared 180-pixel minimum. Universal Large gains a more compact status column with inline progress and centered state, leaving the heater list visually dominant. Fixed row heights preserve predictable scrolling for additional devices, so very tall displays retain some empty space. The unpictured short and large fallback layouts need rendering checks. Verify long device names, populated and empty device lists, unavailable readings, active alarms, focus reveal, round-edge key hints and companion frames for rail movement. Check whether live temperatures can be exposed in the selector and whether device coverage and observation refresh are complete. Universal Large also needs a size-policy review because the requested threshold above 800 × 600 differs from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #heaters-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#heaters-0-5). Historic evidence; reconcile actual current revision before acting.

Give heater selection the space it deserves: Nozzle · 254 × 18 → 254 × 28 px Nozzle and Bed are the primary choices. Larger equal-height rows make them easier to select while keeping the list anchored below Heaters and Back and Stop accessible. The narrow portrait and round displays gain substantially larger targets without stacking labels or centering scrollable content. The shortest landscape layouts retain compact rows, with room for two devices at the declared 180-pixel minimum. Universal Large gains a more compact status column with inline progress and centered state, leaving the heater list visually dominant. Fixed row heights preserve predictable scrolling for additional devices, so very tall displays retain some empty space. The unpictured short and large fallback layouts need rendering checks. Verify long device names, populated and empty device lists, unavailable readings, active alarms, focus reveal, round-edge key hints and companion frames for rail movement. Check whether live temperatures can be exposed in the selector and whether device coverage and observation refresh are complete. Universal Large also needs a size-policy review because the requested threshold above 800 × 600 differs from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #heaters-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#heaters-0-4). Historic evidence; reconcile actual current revision before acting.

Give heater selection the space it deserves: Nozzle · 166 × 28 → 166 × 52 px Nozzle and Bed are the primary choices. Larger equal-height rows make them easier to select while keeping the list anchored below Heaters and Back and Stop accessible. The narrow portrait and round displays gain substantially larger targets without stacking labels or centering scrollable content. The shortest landscape layouts retain compact rows, with room for two devices at the declared 180-pixel minimum. Universal Large gains a more compact status column with inline progress and centered state, leaving the heater list visually dominant. Fixed row heights preserve predictable scrolling for additional devices, so very tall displays retain some empty space. The unpictured short and large fallback layouts need rendering checks. Verify long device names, populated and empty device lists, unavailable readings, active alarms, focus reveal, round-edge key hints and companion frames for rail movement. Check whether live temperatures can be exposed in the selector and whether device coverage and observation refresh are complete. Universal Large also needs a size-policy review because the requested threshold above 800 × 600 differs from the current 600 × 400 generator minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
