# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `prusa-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `33b2dddbce5c1f76e2f464ff9f7692092b39f64d22bea6bc9837f16c8f1cee48` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (42), `button` (28), `navigate` (21), `text` (15), `card` (8), `back` (7), `empty_state` (7), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Hotend`, `Target`, `Heater`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Preheat] Temperature controls > [Heaters] Heaters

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

Catalogue case 261. Preheat → Temperature controls → Heaters reaches a centered No heaters available state in all examples. At 800×480 and 360 round there is no reason to enlarge or decorate the empty view; the 256×144 and 640×172 templates retain clear exits. Source shows two independent max-16 families, with small cards on some roots and concatenated one-line links on others. The operator needs the right device and its measured state, not an assumed target or a heat command. Proposal 1: card · accept | heater_card | Use a small-padding card for each visible hotend and bed-family device in applicable size roots, preserving the original separate repeat sources, maximum 16 each, profile guards and original name button. Separate navigation text from the measurement and use a consistent target treatment where its binding is supported. | Long device names no longer compete with changing readings inside one button; cards cost height compared with bare links. Proposal 2: temperature_view · revise | hotend_open | Use source:custom, unit:celsius, decimals:0, show_target:false and a family-appropriate literal a11y label. Bind the rounded at(machine.temperatures,$item.id).value only when known, non-null and Celsius; show the original fault alternatives separately and keep the full bound name on its navigation button. Verify accessible association with that specific repeated device. | temperature_view has a literal accessible label, its fallback is dashes, and formatting is not proven equivalent to the existing rounding. Proposal 3: label · revise | hotend_target | Preserve centered wrapping target text or use a measured Target key_value with an independently validated exact machine.targets lookup. Use separate measured and target prefixes for stale, missing and wrong-unit cases. Add bed-family target information only for verified same-ID channels. | A generic label does not guarantee centered or wrapped text. No bed-family target producer is shown, and the hotend target should not be formatted using the actual's rounded precision. Proposal 4: scroll_area · accept | hotend_card | Put both visible repeat groups in one vertical fill viewport with an affordance and fixed navigation. Use a compact reading/name row on 640, stacked content where narrow, and no extra scroller inside cards. | Supports the largest collection without pages or squeezed names. Checks/uncertainties: Supply realistic simulated hotends and beds: none, one, several and 16 per family, profile-disabled records and duplicate names. Check speed of finding the first device and final focus reveal on all geometries. | Verify zero, negative and rounding boundary values, changing units, valid target without actual and the reverse. No fake history, threshold gauge or target range editor. | Compare 800 inline groups and 640 compact rows against 360 chord-safe and 256 stacked content. Check actual button edges, vertical scrolling by touch, wheel, keyboard, joystick, rotary and two buttons. | Verify heater-presets.yaml receives device:$index with the correct hotend/bed argument, no heater command, and restoration to the same mapped device and caller. Do not bypass a sole link if this screen provides necessary observations. | The supplied fixture cannot establish populated fit, actual and target sampling, bed target support or destination identity after remapping.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/heaters.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/heaters.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/heaters.yaml 6 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
