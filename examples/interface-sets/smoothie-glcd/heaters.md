# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `smoothie-glcd-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9babf7dcdb46d07a3b708edb965bb44485c50fb25730055c49503fed43117fd1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (42), `button` (28), `navigate` (21), `text` (15), `card` (8), `back` (7), `empty_state` (7), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Hotend`, `Target`, `Heater`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Tune] Tune job > [Temperatures] Temperature controls > [Heaters] Heaters

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1470/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+25/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+98/−14).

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

Catalogue case 277. The GLCD Heaters list has an adequate centered empty state at 800×480, 360 round and 256×144, and preserves the left title/right exits at 640×172. It correctly filters hotend and heater collections independently. Some populated roots already use small cards; in the button-only roots the one-line bound name competes with a measurement or potentially long fault text. The Tune route must preserve the family-local device index and not become an actuation shortcut. Proposal 1: card · accept | hotend_card / heater_card | Keep small-padding per-device cards and bring compact one-line repeats into an equivalent small card where needed. Put the full device-name navigation button and passive measurement on one surface, with target beneath or alongside on wide roots. Preserve both profile predicates, max 16 per family, index and heater arguments. | Stops a long name from pushing the measured value or fault beyond a one-line button. Costs some vertical room, recovered with continuous scrolling. Proposal 2: temperature_view · revise | hotend_open / heater_open | Use source:custom, unit:celsius, show_target:false, decimals:0 with bindings.value from round(at(machine.temperatures,$item.id).value), under the exact known/non-null/Celsius predicate. Supply a literal family-appropriate a11y label and place the bound name button adjacent. Use explicit stale/no-reading/wrong-unit text otherwise. Measure small and medium roles before selecting them. | The existing output uses round before text conversion; decimals:0 alone is not proof of identical rounding. The custom-source view needs an authored accessible name. Proposal 3: key_value · revise | hotend_target / heater_card | Use an inline Target pair only where full exact hotend target text fits; otherwise retain wrapping target text. Preserve independent machine.targets lookup validity and Celsius checks. Add a bed target or target-unavailable explanation only against a verified device contract, never a preset or assumed reading. | The bed target channel is not evidenced. Unsupported targets should not be described as missing telemetry. Proposal 4: scroll_area · accept | hotend_card / heater_card | Use one labeled vertical fill area for both families, starting at the first row when overflowing. Keep the centered empty state outside it and the footer or side rail fixed. Use equal-width wrapping peers only when both full names and values fit. | Preserves direct access to every heater instead of limiting visible entries or adding pages. Checks/uncertainties: Simulate 0, 1, several and 16+16 devices, both profile flags independently, duplicate names, remapping and removal. Inspect all four empty configuration states and full first/last card visibility. | Check measured zero, negative and rounding boundaries, stale, wrong unit and independent missing/valid target values. No numeric dial, heat-range selector, sparkle or temperature history without actual supporting data. | Verify the original push to heater-presets.yaml using heater:hotend or bed and device:$index. A name tap must never send a heater request. Preserve any meaningful single-device observations before considering bypass. | Traverse with touch, wheel, keyboard, encoder, joystick and two buttons; verify full focused card reveal, back to Temperature controls, retained selection and scroll after resize. | No actual populated heater, target support for beds, observation cadence, stable-ID restoration or physical fit is established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/heaters.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/heaters.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/heaters.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
