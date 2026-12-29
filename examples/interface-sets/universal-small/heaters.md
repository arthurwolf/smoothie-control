# Heaters — screen design history

**Source:** [heaters.yaml](heaters.yaml) · ID `universal-small-heaters` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b88c31427e71c0ce4d9b83b173f88e8f933f06308560653e198d3a3b7d8db68d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per hotend and heater when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (36), `button` (24), `navigate` (18), `text` (12), `back` (6), `card` (6), `empty_state` (6), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Heaters`, `Hotend`, `Target`, `Heater`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Hotend] Heaters
- Machine dashboard > [Tasks] Print preparation > [Temperatures] Temperature controls > [Heaters] Heaters

Outgoing authored navigation targets (sample): `heater-presets.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [home.md](home.md), [temperature.md](temperature.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1267/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+32/−32).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+86/−13).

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

Catalogue case 400. All four supplied Heaters views are clean, centered No heaters available states with accessible-looking exits. The bar appropriately uses a rotated title and side rail. None shows the repeated controls. Source has both card-based and compact button-only variants, up to 16 hotends and 16 heaters. The hotend card has an independent target line, while the heater excerpt does not show one. Both opening buttons round measured temperatures to whole degrees, risking an apparent match with a more precise reported target. Proposal 1: card · accept | hotend_card / heater_card | Retain small padding and one repeat per supported device, grouping its existing named open button with both measured and reported-target information. Apply equivalent target treatment to bed/heater entries, retaining compact button-first layouts where needed. If scope filtering leaves exactly one safe destination, evaluate bypass only when its useful observations survive at the destination. | Associates the report with the actual control, unlike a shared default temperature header. Repeated cards cost more space than one-line buttons. Proposal 2: temperature_view · revise | hotend_open / heater_open | Retain the named button with its original heater and device arguments; place a small custom-source passive view as a sibling only on sufficiently roomy cards. Bind value through the individual $item.id only for exact known Celsius samples. Keep the target as an independently validated row rather than a potentially ambiguous slash display. Use explicit accessible measurement labels and exact wrapped fallback text. Resolve destination telemetry and command identity before considering a sole-link bypass. | temperature_view supports only two decimal places and a fixed 16-character label. A dynamic $item.label cannot be bound to it, and nesting many views inside repeated cards can consume the screen expansion budget. The destination currently reads default-output telemetry in some branches. Proposal 3: label · accept | hotend_target / heater_open | Use foreground body labels for independently validated target and fallback values in every compact root. Allow wrapping outside buttons for stale, no reading, unit mismatch and full device identity. Avoid rounding a measurement so it appears to equal a precise target. | Maintains distinction between missing target and missing measurement even where a temperature view would be too tall. Proposal 4: scroll_area · accept | hotend_card / heater_card | Keep both populated groups in one vertical fill viewport, with a scrollbar or fade. Start at the first item on overflow; keep device_list_status separately centered when both groups are empty and preserve the exit rail. | Scales beyond one viewport while avoiding artificial pages and offscreen negative centering. Proposal 5: key_value · additional | hotend_target and equivalent heater target | Where a compact pair fits, use literal Reported target and bindings.value from machine.targets at the same $item.id. Include exact Celsius unit once or the existing stale, missing or mismatch reason. Keep the dynamic device name outside this fixed label. | Makes target meaning consistent across hotends and other heaters without implying controller confirmation from the open action. Checks/uncertainties: Use labeled zero, single, several and maximum 16+16 fixtures with profile mismatches, duplicate labels, missing data and renamed IDs. Verify neither duplicates nor orphan targets appear; preserve the already effective centered empty appearance. | Check hotend_open and heater_open each push heater-presets.yaml with the original array index and hotend/bed discriminator. Validate stable ID correspondence through reorder or removal; no output request from opening a row. | Measure expanded primitive counts against the 512-node budget, actual card insets, full translated names, and last-device touch, wheel and physical focus reveal. Check Back, resizing and restoration. | Audit single-link bypass only if the destination retains all important observations and no meaningful state is skipped. | Populated widths, hardware inventory invariants, and target availability for non-bed heater roles are not demonstrated. Graph, sparkline, gauge and range choices lack verified history, scales or interval-editing tasks.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/heaters.yaml 4 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/heaters.yaml 6 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/heaters.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/heaters.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/heaters.yaml 6 53.6 x 3.8

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
