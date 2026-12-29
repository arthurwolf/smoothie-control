# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `laser-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `aed0ea154117f1b9256fe71fb585c2a37b96ea2adcaa1ab6eaa6405a401dddf8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `text` (11), `back` (7), `empty_state` (7), `icon` (7), `card` (4).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Heater`, `Target`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls > [Heaters] Heaters

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/without-extruder/heater-presets.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1189/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+17/−17).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+50/−8).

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

Catalogue case 121. The shown No heaters available state is already centered and legible on 800×480, 360 round, 256×144 and the 640×172 rail layout. Do not fill the empty area with fabricated heater readings. The more serious issue is the route contract: Temperature controls can send multiple hotends here, yet the supplied repeat is machine.devices.heater gated by heated_bed and always passes heater=bed. Some compact variants repeat just heater_open and may lose the target line. This mismatch must be resolved before expanding adoption. Proposal 1: card · revise | heater_card / heater_open | Keep a single max-16 repeat with the dynamic name button and independent readings in card.children, small padding where it fits. Verify actual collection, role and slot membership before retaining heater=bed and device=$index. If hotend routing is unsupported, correct the responsible caller or establish a supported role-specific mapping first; never redirect a hotend to a bed preset. | A per-device card cannot correct the disagreement between a multiple-hotend caller and a bed-only destination. A card title is not bindable, and duplicating repeat owners would multiply or detach rows. Proposal 2: temperature_view · revise | heater_open | Use source:custom, unit:celsius, show_target:false and bindings.value from at(machine.temperatures, $item.id).value behind explicit known, non-null and Celsius visibility. Preserve the present rounded actual presentation only where appropriate. Provide a device-specific accessible label through verified repeat support. Use explicit stale/missing/wrong-unit text in the mutually exclusive fallback. | The proposed bracket syntax is not demonstrated by these bindings. temperature_view custom falls back to a custom_unbound path when its binding is null, and fixed decimals can change displayed precision. Proposal 3: key_value · accept | heater_target | Use inline Target with a direct bound value, preserving exact reported target plus °C, and explicit stale, missing and unit mismatch paths independently of the observation. Retain wrapping text if measured error copy exceeds available width. | Separates an applied target from a rounded measurement rather than showing an ambiguous slash pair. Proposal 4: stack · accept | heater_card | Use a centered row of growing name navigation and a tight column of actual and target on wide/bar; stack inside the safe chord or micro width when necessary. Give all device links common measured type and visible boundaries. | Improves scan speed without adding a second selectable control to each card. Proposal 5: scroll_area · accept | heater_card / device_list_status | Keep the centered empty state outside the populated-list viewport. Use one vertical fill area for all visible cards, with focus reveal, overflow cue and fixed exits. | Maintains accessible device selection without paging or shrinking rows. Checks/uncertainties: Test loading/error, ready-empty, profile false with a nonempty array, bed-only, hotend-only, mixed, one and 16-device fixtures. Confirm role, ID and index after reordering and on return. | Check actual and target independently, including zero, fractional, negative, stale, missing and incompatible units. Target remains controller-reported, never an editor draft. | On all four geometries check long labels, card growth and full target visibility. Traverse through the final row by touch, wheel and supported physical controls; restore focus and scroll on Back and resize. | No request from this list or its readouts. Verify downstream heater identity before any guarded edit. | No populated cards, maximum supported heater-role mapping, or hotend-compatible navigation contract is demonstrated. Historical temperature graphs and sparklines lack sample history; gauges lack verified limits.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/heaters.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/heaters.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/heaters.yaml 2 10.7 x 3.7

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

laser/heaters.yaml blueprint-dark · 800 px 29.11 29.81 +0.698

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

laser/heaters.yaml · blueprint-dark · 800 × 480 39.56 37.59 +5.0%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

laser/heaters.yaml · blueprint-dark · 800 33.88 32.35 +4.5% 35

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
