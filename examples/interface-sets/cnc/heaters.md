# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `cnc-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `139b8a5193c23ee95d3c17b1b7c953f3ed9f4c192b8b1452485dd473c3d6220b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `text` (11), `back` (7), `empty_state` (7), `icon` (7), `card` (4).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Heater`, `Target`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls > [Heaters] Heaters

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

Catalogue case 66. No heaters available is already centered and legible at 800×480, 360 round, 256×144 and 640×172. The bar correctly keeps its rotated title and right exits. No benefit is evident in changing these empty views. The populated source is specifically a heated-bed-gated machine.devices.heater repeat capped at 16, despite the broader screen description. Some roots concatenate a rounded measurement into a button and omit separate target evidence. A listbox or data_table would introduce fixed options or a 12-row ceiling and would not preserve these direct device routes. Proposal 1: card · accept | heater_card | Retain small padding and max:16 repeat; use the same device grouping on compact roots instead of a single concatenated heater_open button. Give the bound name button usable growth and put passive readings alongside on wide panels, beneath it when narrow. Preserve heated_bed filtering and device:$index, heater:bed push. Do not add unverified hotend rows. | Keeps device, actual and target together and reduces name truncation; costs some vertical space on compact panels. Proposal 2: temperature_view · accept | heater_open | Use small custom Celsius views for known nonnull measured values at $item.id, with show_target:false and a Measured accessible name. Retain an explicit text fallback for unsupported precision or invalid data. Keep the name button solely responsible for navigation. | Avoids rounding a useful measurement into an oversized navigation caption. Proposal 3: label · accept | heater_target | Keep a separate foreground Target label with the exact validated machine.targets[$item.id] value and °C in all roots; retain No target reading and Target unit mismatch. Preserve a wrapping fallback for long content. | A missing target no longer resembles an unspecified or zero setpoint. Proposal 4: tag · accept | heater_target | Use small warning-tone read-only tags labeled Measured stale or Target stale only for the corresponding stale validity, replacing rather than repeating stale text in that row. | Makes stale evidence findable without implying a controllable state. Proposal 5: scroll_area · revise | Heaters | Retain or replace the existing populated scroll owner with one vertical fill scroll_area, accessible label Heater list, and one repeated card template with the original max:16 and profile guard. Disable the fade where the runtime cue suffices. Keep device_list_status outside, complementary to the final visible rows, and verify restoration against $item.id rather than the old ordinal. | The scroll_area content wrapper is naturally sized; it does not provide device-key restoration automatically, and its default fade can hide the final target. The empty state should not be nested in a scrolling card list. Checks/uncertainties: Use labeled fixtures containing zero, one, several and 16 heaters, including heated_bed false with records and loading/error/unknown configuration. Do not infer a missing feature from this empty sample. | Check custom temperature_view has the required accessible label and separate Measured identification. Test zero, fractional and higher precision Celsius, stale or missing measurement, wrong unit and independently stale target; use 20 px small tags only where the complete state fits. | Check repeat expansion and compact card height for long names and duplicate prefixes. Compare list ID to heater_slot at the forwarded device index, including reordering while away. | Test touch scroll without opening a row, keyboard, encoder, joystick and button traversal to the last heater, Back and resize restoration. A row only pushes the without-extruder preset route with heater:bed. | Populated layouts, supported device ordering and actual per-host heater mappings are not shown. A single-heater bypass is not justified until the independent target and measurement context is shown to survive it.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/heaters.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/heaters.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/heaters.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-random-check.html #s3
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s3). Historic evidence; reconcile actual current revision before acting.

Heaters: Detail · 313 pixels changed (0.14%) The thermometer matches the nozzle and bed controls. The empty area below them remains.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
