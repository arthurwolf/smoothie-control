# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `marlin-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fd9baff1446c91ed9a86f103af4a61c57cefbb9196052327bcb3ee669d37790c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (42), `button` (28), `navigate` (21), `text` (15), `card` (8), `back` (7), `empty_state` (7), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Hotend`, `Target`, `Heater`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Temperature] Temperature controls > [Heaters] Heaters

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1470/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+25/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+98/−14).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes/b7/examples/interface-sets; python3 ../../../t2.py root marlin/heaters.yaml marlin/fans.yaml marlin/fan.yaml marlin/home.yaml printer/prepare.yaml printer/babystep.yaml universal/status.yaml | cut -c1-420 # nofilter

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 189. All four simulated views show a well-centered No heaters available state, not a populated device list. The 800×480 header and footer, 360 round chords, compact 256×144 title and 640×172 side rails leave different amounts of room for actual heaters. Preserve the existing empty presentation. The populated task is identifying a device, comparing its measured and reported temperatures and opening its presets, never changing heat on this page. Proposal 1: card · accept | hotend_card / heater_card | Retain small card padding, group one named button with its corresponding observation pair, and add the missing target treatment for heater rows where supported by machine.targets. Use thin compact cards or a single coherent row on short roots, with the identity always distinguishable and a visible button border. | Makes the heater and its data one unit without putting every reading inside a button. Proposal 2: temperature_view · revise | hotend_open / heater_open / hotend_target | Use source:custom, unit:celsius, show_target:false and an explicit accessible name for the measured view. Bind value to at(machine.temperatures,$item.id).value only under a valid Celsius predicate. Keep independently validated target text, including exact fractions, and retain the named navigation button. Use ordinary text for unsupported precision and invalid observations. | temperature_view uses one decimals setting for both numbers, accepts at most two decimals and formats an unset bound target as dashes. Its literal label cannot carry a repeated device name. Proposal 3: label · accept | hotend_open / heater_open | Keep $item.label as the visible navigation identity. On narrow layouts move the measured value or local reason to a foreground label in the same row or directly below. Permit full name wrapping or an accessible reading view rather than losing the distinguishing suffix. | Avoids selecting the wrong device because two long buttons ellipsize identically. Proposal 4: scroll_area · revise | hotend_card / heater_card | Use one labeled vertical fill viewport for both repeat groups, with nonshrinking rows, fade:false and a verified runtime scroll cue. Keep the empty_state as its mutually exclusive sibling. Preserve repeat order and $index routing; require runtime identity reconciliation before claiming reorder-safe focus or activation. | The fade is a permanent 20 px bottom overlay, not an overflow-sensitive scrollbar. scroll_area has no identity-restoration property. Proposal 5: key_value · additional | hotend_target / corresponding heater target | Use literal Target and a bound foreground value in a compact inline pair where width permits; stack or retain wrapping text on narrow cards. Resolve the target using the same $item.id as the measured observation. | Separates the controller target from a measured temperature or an unsent preset without requiring a second temperature dial. Checks/uncertainties: Exercise loading, error, unavailable, ready-empty, single, mixed and 16+16 synthetic inventories, including contradictory profile flags. | Check zero, stale, wrong unit, null and high-precision measured and target combinations independently. | Traverse to the final device by touch, wheel, encoder and buttons; verify hotend versus bed and device:$index at arrival, Back, resize and removal while focused. | Confirm no machine request on navigation, observation touch or list scrolling. | No populated render, actual repeated-row geometry, stable-ID restoration mechanism or preset-side device resolution is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/heaters.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/heaters.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/heaters.yaml 6 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
