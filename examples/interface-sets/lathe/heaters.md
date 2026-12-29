# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `lathe-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fb3a3f7d713d56990f471056cb0f2395db2c08329131bf68edacdf4747b13084` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `text` (11), `back` (7), `empty_state` (7), `icon` (7), `card` (4).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Heater`, `Target`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls > [Heaters] Heaters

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

Catalogue case 153. The empty Heaters screen is already appropriately centered on 800×480, the 360 circle, 256×144 and the 640×172 bar with its fixed rail. Do not fill that space with imagined hardware. The populated branch is more consequential: heater_card repeats machine.devices.heater up to 16, filtered by heated_bed, yet every push says heater=bed. Some compact variants repeat the button directly and can truncate a changing measurement appended to the name. The target lookup exists independently, so a slash target or a preset draft is unnecessary. Proposal 1: temperature_view · revise | heater_card / heater_open | First verify each eligible device against the without-extruder preset consumer, retaining its original $index and heater=bed contract only when the consumer resolves the same ID. In populated cards keep the dynamic navigation name and a separate custom, text-variant Celsius view with show_target false, decimals 0 for the existing rounded actual, and an explicit accessible name in device context. Emit only for known nonnull Celsius observations; retain mutually exclusive stale, missing and wrong-unit text. Keep long names readable on compact roots. | The separation is worthwhile, but temperature_view needs a required accessible label, its visible label is static, and its custom fallback must not be relied on for invalid readings. The generic heated_bed gate does not establish that every repeated heater is a valid bed target. Proposal 2: key_value · accept | heater_target | Use an inline Target pair with foreground value from the existing machine.targets lookup, retaining reported precision and local error cases. Add the target to populated compact variants that currently only show heater_open, stacked where width requires it; never use a draft preset as the applied target. | Makes actual versus desired temperature explicit and supports incomplete target telemetry without ambiguous slash notation. Proposal 3: scroll_area · accept | heater_card / repeated heater_open | Use a single continuous vertical viewport for visible repeated items, retaining the max-16 contract and fixed navigation. Give rows measured minima, unobscured taps, safe circular insets and a visible scroll affordance. Keep the centered empty_state outside the populated scroller. | Supports the largest authored configuration and long device labels without paging or shrinking targets. Checks/uncertainties: Use labeled zero, ready-filtered, one, several and 16-device fixtures, including a hotend-only profile, a bed with no measurement and distinct nondefault IDs. Compare each measurement and target to its device after reorder. | Test actual and target independently for zero, negative, fractional, stale, wrong unit and missing values. Preserve reported target precision. Do not infer heat application from a return from the preset screen. | At all four sizes inspect card padding, actual label baselines and long-name fit. Traverse an initially offscreen heater by swipe, wheel, encoder, joystick and two buttons, activate once, then restore focus and scroll on Back and resize. | When exactly one device remains, inspect whether a caller can safely push the same preset destination directly, preserving device identity, arguments and history. Do not bypass useful live observations or auto-activate a preset. | Only the empty branch is rendered. The heater array's role semantics and the receiving preset screen's treatment of a nondefault device are not proven. No temperature history is supplied for a graph or sparkline.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/heaters.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/heaters.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/heaters.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
