# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `machine-v1-common-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a956e312827d8a27812a73eeee0cf48e700d1d4a03676e59e0f139b7e0439966` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Root kind: `container`.
- Component/node kinds in current source: `button` (63), `navigate` (56), `container` (51), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Installed peripherals`, `Precision output controls`, `Hotend`, `Heated bed`, `Cooling fan`, `Spindle`, `Spindles`, `Probe`, `Back`, `Stop`, `Peripherals`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Prusa: Home > [More controls] More controls > [Installed peripherals] Installed peripherals

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/output-editors.yaml`, `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/spindle-alt.yaml`, `spindles.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/common/stop.yaml`.

Shared body for 4 explicit aliases: [marlin/peripherals.yaml](../../../interface-sets/marlin/peripherals.md), [printer/peripherals.yaml](../../../interface-sets/printer/peripherals.md), [prusa/peripherals.yaml](../../../interface-sets/prusa/peripherals.md), [smoothie-glcd/peripherals.yaml](../../../interface-sets/smoothie-glcd/peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2300/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+341/−54).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+83/−68).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+25/−19).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 200. All six pictured destinations are visible. At 800×480 the first four form two balanced pairs but Spindle and Probe each consume a whole row. At 640×172 the 3+2+1 arrangement similarly overemphasizes Probe. The 360 list is coherent and fits; at 256×144 Precision output controls barely fits its wider first cell and targets are shallow. The real task is selecting an installed subsystem, not switching or energizing it. Proposal 1: panel · revise | n6–n12 / spindles_link | Use measured two-column row geometry on 800, with Spindle or Spindles and Probe sharing a third row when present. Trial three cells per bar row only with complete captions; otherwise use pairs. Preserve the one-column circle and shortest-root minimums, allowing a full-width precision link if necessary. Treat the singular/plural alternatives as one logical position without modifying either guard. Use distinct admitted heater assets matching the destinations. | A wrapping panel does not guarantee equal columns from minimum widths alone, and its default clip behavior can conceal overflow. The plural spindle guard is inventory-based, unlike the singular profile guard. Identical thermometer symbols cannot be changed to unverified assets. Proposal 2: scroll_area · accept | Precision output controls | Where overflow is possible, place the filtered body in one vertical fill scroll_area with a visible trailing cue, outside the title and Back/Home/Stop. Do not nest scrolling panels; start at top on overflow and center a short fitting fallback. If only n6 remains, consider routing directly only after auditing its destination and history. | Preserves readable targets instead of compressing the six-row 144p menu; an overflow state may require scrolling. Checks/uncertainties: Check extruder, bed, fan and probe flags independently; exercise zero, one and multiple spindle records and the profile-false/nonempty-inventory discrepancy. | Verify n6 opens output-editors, n7/n8 retain heater:hotend/bed, n9 opens fan, n10 opens spindle-alt and spindles_link resolves the calling package's spindles.yaml. Check all four hosts. | Measure long translated labels and edge insets at 144p, round and bar; ensure filtered cells leave no blank focus stops. Test touch, wheel, rotary, joystick and two-button traversal and return. | If only n6 remains, inspect its destination and caller history before skipping this page. Never auto-enter a command or editable control. | No sparse profile, alternate spindle inventory or physical control evidence is supplied. A fixed menu, tree_view or selector cannot reproduce these independent runtime conditions without additional routing logic. No color-controlled peripheral is evidenced for the historical color_picker proposal.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/peripherals.yaml: 3.49-inch bar, landscape marlin/peripherals.yaml 5 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/peripherals.yaml: 3.49-inch bar, landscape printer/peripherals.yaml 5 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/peripherals.yaml: 3.49-inch bar, landscape prusa/peripherals.yaml 5 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/peripherals.yaml: 3.49-inch bar, landscape smoothie-glcd/peripherals.yaml 4 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/peripherals.yaml: 2.41-inch marlin/peripherals.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/peripherals.yaml: 2.41-inch printer/peripherals.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/peripherals.yaml: 2.41-inch prusa/peripherals.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/peripherals.yaml: 2.41-inch smoothie-glcd/peripherals.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/peripherals.yaml: 1.85-inch round marlin/peripherals.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/peripherals.yaml: 1.85-inch round printer/peripherals.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/peripherals.yaml: 1.85-inch round prusa/peripherals.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/peripherals.yaml: 1.85-inch round smoothie-glcd/peripherals.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/peripherals.yaml: 3.49-inch bar, portrait marlin/peripherals.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/peripherals.yaml: 3.49-inch bar, portrait printer/peripherals.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/peripherals.yaml: 3.49-inch bar, portrait prusa/peripherals.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/peripherals.yaml: 3.49-inch bar, portrait smoothie-glcd/peripherals.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #peripherals-1-4
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#peripherals-1-4). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Precision output controls · 81 × 142 → 166 × 54 px The immediate task is choosing an installed device while keeping Back and Stop accessible. Precision output controls is repeatedly clipped, especially on square displays and short landscape bars. Give it a larger share of its row, keep its icon inline and use smaller lettering where necessary. On narrow portrait displays, turn paired rows into full-width lists so device names remain distinguishable and the enormous gaps between rows disappear. Match button height limits to their rows on larger panels. Compact the Universal Large status column with inline State and Progress readouts while retaining the job filename and independent scrolling. Leave the readable round lists unchanged. The portrait title lacks a symbol, which needs a structural change. Verify conditional Spindles visibility, populated device coverage, focus reveal, rail continuity between destinations and unpictured sizes after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. These presentation changes cannot enforce that policy or establish runtime behavior.

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../../docs/research/screen-reviews/marlin/peripherals.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/peripherals.yaml: # Installed peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c812ead7ef2c6aca160fd06c6e07babd1c2455fa0827e29729067475c067272b`). The heading truncates. Precision output controls, Hotend and Heated bed fit. The next link meets the historical scroll marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/peripherals.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `8f6e615cc4caa17b863fe12a799e0fc5e0b400500e653b4a89194bb66f0dcbe8`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `7fa31f00e365fb1ae674e06afba0c85594e57d82aa3fbf592349c344cadf9ba3` for marlin. Four peripheral links fit. Spindle reaches the scroll edge above Back and Stop. No control was activated.

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../../docs/research/screen-reviews/printer/peripherals.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/peripherals.yaml: # Peripherals Source is `examples/interface-sets/printer/peripherals.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `e994e1b1ee23841c557985dec3e2ba9e6bf038b90acf79e5c23041414a028da0`). Precision output controls, Hotend and Heated bed fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `5870522cc704f19ed54b398995181a0eca4e6d81b53b4514adf20a85f86592c8`. Four peripheral destinations fit. Spindle starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `08da95916bf0b16b6e62fd973b8f42b5e489ab32840c68424f681bb6783158a8`. All six peripheral destinations fit.

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../../docs/research/screen-reviews/prusa/peripherals.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/peripherals.yaml: # Installed peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ed1851b8b55abac2d27abe9bb02c2f2550af282f7f61abdff51b0849d3858288`). The heading truncates. Precision output controls, Hotend and Heated bed fit. The next link meets the historical scroll marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/peripherals.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `8f6e615cc4caa17b863fe12a799e0fc5e0b400500e653b4a89194bb66f0dcbe8`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e197742b99ff66335831df5fde620f4028d8e954c4837270b173c1af53ffc06b` for prusa. Four peripheral links fit. Spindle reaches the scroll edge above Back and Stop. No control was activated.

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../../docs/research/screen-reviews/smoothie-glcd/peripherals.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/peripherals.yaml: # Installed peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `2bdc7cd623909cd4eea8680dc4dda229184b5f2e0a9153de4febb3560ca14b64`). The heading truncates. Precision output controls, Hotend and Heated bed fit. The next link meets the historical scroll marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. The mapped-output link and all five peripheral destinations fit. No control was activated. JPEG SHA-256 `8f6e615cc4caa17b863fe12a799e0fc5e0b400500e653b4a89194bb66f0dcbe8`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `6ced502bdacebc4b66bdb50853caf05f53121f451b65ae7cd1221ff1f0547442` for smoothie-glcd. Four peripheral links fit. Spindle reaches the scroll edge above Back and Stop. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
