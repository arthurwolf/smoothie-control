# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `plotter-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f2206f23793fa6f39bd505738ef3890c8dc891591d2f1a8979378c838ed35f95` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `text` (11), `back` (7), `empty_state` (7), `icon` (7), `card` (4).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Heater`, `Target`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls > [Heaters] Heaters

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

Catalogue case 221. The plotter Heaters page is intentionally bed-only despite the generic description. All four supplied views show a well-centered No heaters available state with consistent exits and a rotated bar title. A populated card exists in source but is not rendered here; short roots use a repeated button that can ellipsize the identity and omit the independent target. Do not import an extruder branch from the Marlin screen. Proposal 1: card · accept | heater_card / heater_open / heater_target | Use one small-padding repeated card per eligible heater, preserving max 16. Put the full device-name preset button and measured/target group on one surface; use compact stacked rows on 144p and round, side-by-side grouping where measured to fit. Preserve device:$index and heater:bed pending contract verification. | Makes the target observable alongside the corresponding device instead of hiding it in compact button-only variants. Proposal 2: temperature_view · revise | heater_open | Use source:custom, unit:celsius, show_target:false and a fixed accessible measurement label only under a known, non-null Celsius predicate using at(machine.temperatures,$item.id).value. Select the measured precision supported by the observation, preserving existing whole-degree convention only where appropriate; use exact text otherwise. Retain separately validated heater_target from machine.targets with the same ID. Keep invalid-state branches mutually exclusive. | The measured temperature already rounds to whole degrees in the button, but a dedicated readout should not silently lose useful precision. temperature_view supports at most two decimals and has a fallback lookup even with custom source. Proposal 3: tag · accept | heater_target / heater_open | Replace invalid numeric displays with explicit short tags for Measured stale, No reading or Wrong unit; keep separate target-specific invalid messages. Suppress a numeric duplicate when the tag is visible. | Distinguishes a missing sensor from an unreported target even in dense rows. Proposal 4: scroll_area · accept | heater_card | Place populated cards in a single growing vertical viewport between title and exits, inset to safe chords. Keep the empty state outside it and avoid nested vertical scrolling. | Supports sixteen items without reducing touch targets or changing the clear empty presentation. Checks/uncertainties: Use labeled synthetic ready-empty, one, several and sixteen heater fixtures, including false heated_bed with retained devices and loading/error/unavailable profiles. | Inspect long duplicate names, fresh fractions, negative and zero measurements, valid zero targets, stale and missing targets, unit mismatch and absent IDs independently. | Confirm every heater_open pushes outputs/without-extruder/heater-presets.yaml with heater:bed and the correct device:$index; verify identity at arrival after reorder and removal. | Test compact card expansion, 360 chord fit, bar rails, offscreen focus by rotary, buttons and keyboard, touch scrolling, return and resize. Ensure no command from passive readings. | No populated row geometry, exact temperature precision contract or reviewed preset-side identity resolution is provided. Historical gauges and charts would need verified per-heater limits or a history series; none is evidenced. A single remaining heater may still provide necessary observations, so bypass cannot be assumed.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/heaters.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/heaters.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/heaters.yaml 2 10.7 x 3.7

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/heaters.yaml material-dark · 600 px 27.44 27.58 +0.134

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/heaters.yaml · material-dark · 600 × 450 38.96 37.58 +3.5%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/heaters.yaml · material-dark · 600 34.08 32.09 +5.8% 34

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
