# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `printer-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c50a440a661afa8a5c4a42b47e8b6413bfe21a11c5a2ffc0282d369456d208fb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (42), `button` (28), `navigate` (21), `text` (15), `card` (8), `back` (7), `empty_state` (7), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Hotend`, `Target`, `Heater`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Printer dashboard > [Hotend] Heaters
- Printer dashboard > [Prepare] Print preparation > [Temperatures] Temperature controls > [Heaters] Heaters

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1470/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+25/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+99/−14).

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

Catalogue case 243. No heaters available is already centered and legible at 800×480, on the 360 circle and at 256×144; 640×172 sensibly uses the space between rails. The empty predicate correctly considers both device families and their profile gates. Populated layout is unshown. Some roots already repeat small cards, others concatenate the name and rounded temperature in a one-line button. The latter risks losing device identity or a fault indication. This is a chooser, not an editor. Proposal 1: card · accept | hotend_card/heater_card | Use small-padding repeated cards on roomy roots; keep the label-only navigation button distinct from the passive actual/target group. In compact button-only variants use a compact grouped row with the full device label and separate readings where they fit. Preserve both repeat limits and profile conditions. | Prevents temperature text from pushing a distinguishing device name into ellipsis. Proposal 2: temperature_view · revise | hotend_open/heater_open | Use source:custom, unit:celsius, show_target:false, decimals:0 and bindings.value from round(at(machine.temperatures,$item.id).value) only under the original known/non-null/Celsius checks. Supply a literal family-specific a11y label and keep the bound device button adjacent; show explicit mutually exclusive invalid text. Measure small versus medium rather than assuming a compact fit. | The custom view requires a literal accessible label, and decimals alone should not be assumed to reproduce the existing round expression. Its null fallback is dashes, not an adequate validity explanation. Proposal 3: key_value · revise | hotend_target/heater_card | Use a Target key_value with bindings.value preserving exact text and Celsius, stale, missing and mismatch branches for hotends. Use a stacked layout or retained centered text where inline cannot fit. Add a bed target only after confirming the matching ID contract; do not replace it with a draft or fabricated missing report. | Only hotend target telemetry is demonstrated; absence of an established bed target channel is not evidence of a missing reading. Proposal 4: scroll_area · revise | hotend_card/heater_card | Use one labeled vertical viewport for both nonshrinking repeat groups, preserving each max:16 and family-local index. Keep empty_state and shell outside, remove redundant outer scrolling, and verify repeat focus recovery rather than assuming it. | A fill scroll_area has a natural-height inner content container, not automatic equal-height cards or identity restoration. Checks/uncertainties: Supply labeled simulated configurations with 0, 1, 2 and 16+16 devices, bed-only, extruder-only, duplicate labels, filtered families and remapping during return. | Check actual and target independently, including zero, fractional boundaries, missing sensor, stale and wrong units. No gauge, range slider or history graph without supported limits, interval editing or sample history. | Traverse offscreen cards using touch, wheel, keyboard, rotary, joystick and buttons. Verify the heater-presets push carries device:$index and heater:hotend or bed, never a heater command; preserve Back through both callers. | No populated render, bed target contract, physical sizing or single-device bypass equivalence is supplied.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Large empty screen says no heaters available but provides no reason or diagnostic route. recommendation: Use an empty-state explanation and capability context, preserving conservative disabled state.

### Historical comparison or proposal — component-adoption-gallery.html #heater-targets
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#heater-targets). Historic evidence; reconcile actual current revision before acting.

Compare heater temperatures with their targets: Earlier version. The screen source has changed since this capture. Each card keeps the reported target with the measured temperature and the button for that heater. Zero remains visible. Test 247 checks a stale target, a missing reading, an unexpected unit and the sixteenth heater with button focus and a simulated tap.

### Historical comparison or proposal — component-adoption-gallery.html #device-list-state
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#device-list-state). Historic evidence; reconcile actual current revision before acting.

Distinguish a missing heater from a loading configuration: Earlier version. The screen source has changed since this capture. The blank list now names the missing device. Loading and failed reads have separate messages. A mapped heater replaces the notice with its own link. Core test 247 covers all 44 destinations with zero, one, three and sixteen devices. Tests 096 and 226 cover device interaction and feedback.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/heaters.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/heaters.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/heaters.yaml 6 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-01c84a3ba5d210bd27bd294b
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-01c84a3ba5d210bd27bd294b). Historic evidence; reconcile actual current revision before acting.

printer/heaters.yaml: heaters.yaml · synthetic-connected-idle-v1 Observed: Large empty screen says no heaters available but provides no reason or diagnostic route. Recommendation: Use an empty-state explanation and capability context, preserving conservative disabled state.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
