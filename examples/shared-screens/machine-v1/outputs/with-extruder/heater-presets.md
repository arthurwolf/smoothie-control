# Heater presets — screen design history

**Source:** [heater-presets.yaml](heater-presets.yaml) · ID `machine-v1-outputs-with-extruder-heater-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d5710a674aeb010c9c2405838ef797b4bd9fd840af3bda1d8b799f53667fd6fd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap temperature presets for the hotend or heated bed (chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (120), `container` (100), `text` (88), `machine_request` (72), `set_output` (72), `navigate` (36), `back` (12), `icon` (12), `temperature_view` (2).
- Current visible labels from authored roots (sample, not a render): `Heater presets`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Measured`, `No reading`, `Reported target`, `Output control not permitted`, `Off`, `170 °C`, `40 °C`, `190 °C`, `50 °C`, `200 °C`.
- Addressable binding references (sample): `(parameters.heater == "hotend") ? ("Hotend") : ("Heated bed")`, `(parameters.heater == "hotend") ? ("Hotend") : ("Bed heat")`.
- Current variant roots: 11 selector records, including: `{"max_width": 319, "priority": 10, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))"}`; `{"max_height": 159, "priority": 20, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))"}`; `{"min_width": 420, "min_height": 160, "max_height": 240, "priority": 25, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\")`; `{"when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))", "priority": 1}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!((((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (paramete`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!((((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (paramete`; `{"max_width": 319, "priority": 40, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))", "shape": "round", "min_height": 16`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Printer: Printer dashboard > [Hotend] Heater presets
- Printer: Printer dashboard > [Hotend] Heaters > [Hotend] Heater presets
- Prusa: Home > [Filament] Filament > [Hotend controls] Heater presets

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `shared/machine-v1/outputs/with-extruder/output-setpoint.yaml`.

Direct incoming source references (12, not a reachability claim): [heaters.md](../../../../interface-sets/marlin/heaters.md), [heaters.md](../../../../interface-sets/printer/heaters.md), [home.md](../../../../interface-sets/printer/home.md), [heaters.md](../../../../interface-sets/prusa/heaters.md), [heaters.md](../../../../interface-sets/smoothie-glcd/heaters.md), [filament.md](../../../../interface-sets/universal/filament.md), [heaters.md](../../../../interface-sets/universal/heaters.md), [home.md](../../../../interface-sets/universal/home.md), [peripherals.md](../../../../interface-sets/universal/peripherals.md), [filament.md](../../common/filament.md), [peripherals.md](../../common/peripherals.md), [temperature-alt.md](../../common/temperature-alt.md).

Shared body for 5 explicit aliases: [marlin/heater-presets.yaml](../../../../interface-sets/marlin/heater-presets.md), [printer/heater-presets.yaml](../../../../interface-sets/printer/heater-presets.md), [prusa/heater-presets.yaml](../../../../interface-sets/prusa/heater-presets.md), [smoothie-glcd/heater-presets.yaml](../../../../interface-sets/smoothie-glcd/heater-presets.md), [universal/heater-presets.yaml](../../../../interface-sets/universal/heater-presets.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+4081/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+607/−337).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+65/−54).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+25/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+635/−267).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/outputs/with-extruder/heater-presets.yaml:1249: concat("Edit draft · ", text(session.operator_hotend_value), " °C")
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b7/examples/interface-sets/marlin/heater-presets.yaml -> shared/machine-v1/outputs/with-extruder/heater-presets.yaml [{'max_width': 319, 'when': '((machine.interface_profile.extruder == true) && (parameters.heater == "hotend")) || ((machine.interface_pro

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 188. The main defect is potential wrong-heater attribution: the measurement and reported target use profile defaults, whereas set_output resolves hotend_slot/heater_slot by parameters.device first. An explicit lost slot can also fall back to another device. The 800×480 Hotend sample clearly distinguishes 24.0 °C, 0.0 °C, six immediate choices and Numeric setpoint. At 360 both large readings are genuinely vertically clipped, not a scroll cue. The 256×144 compact text and 640×172 one-row preset strip fit. These commands are not a segmented selection or a draft slider. No verified measured history exists for a temperature graph, sparkline or line chart. Proposal 1: temperature_view · accept | n12_temperature / n15_temperature | Resolve the same output ID as the visible hotend_slot or heater_slot command on every root. Bind measured and target separately to that ID in machine.temperatures and machine.targets, custom source, Celsius, show_target false. Keep exact representability gates and independent text for stale age, wrong unit, no mapping and unsupported precision. Do not redirect a lost explicit slot to another physical heater. | Prevents commanding one heater while looking at the default heater; preserves valid zero and exact readings. Proposal 2: panel · revise | Measured / Reported target | At 360 give each caption and complete numeric/unit baseline measured height, reducing redundant cell padding first. Use size small and source custom with the caption outside the view or use the existing exact primitive fallback if even that does not fit. Use an equal-grow row with zero-basis cells, not a blanket clipping panel. Retain the 800 medium views, compact 256/bar text and independent preset hit boxes. Refit the six visible choices together. | temperature_view's small 28 px figure is size metadata, not a fixed total height: its expansion contains text, a value/unit row, gap and padding. panel also adds a growing inner wrapper and defaults to clipping. The current circle already demonstrates that nominal sizing is insufficient. Proposal 3: key_value · accept | n34 / n35 | Expose a compact Output pair beside the title or above readings when device identity differs or multiple outputs exist. Bind the resolved ID, use Not configured for missing mapping. Preserve numeric editor visibility only for the same profile output and existing draft caption. | Makes the affected device explicit before one-tap action; consumes one line only when needed. Proposal 4: label · accept | n6 / n7 / output_matching_delivery / output_delivery_guidance | Show short separately bound Set and Off status labels; combine identical statuses only when both are actually present. Keep acceptance distinct from measured temperature and reported target. Preserve separate zero/set pending guards. | Avoids losing the lower-priority request result in a composite sentence. Proposal 5: alert · accept | locked-set-output | Use a nonclosable small warning for unavailable control or invalid selected mapping and persist an uncertain outcome near the applicable command; retain compact text if a full alert would obscure Off. | Explains blocked commands without hiding the observations. Proposal 6: empty_state · accept | unavailable-reason | Use the existing profile-status branches as a centered short title with one authored action per branch: Machine configuration on error, Available tools otherwise. Keep the named heater and fixed exits. | Provides a clear fallback rather than an oversized unexplained single link. Checks/uncertainties: Cross Marlin, printer, Prusa, Smoothie GLCD, universal and direct shared entry with hotend/bed, omitted device, valid nonprimary slots, inactive hotend, removed/reordered slot and malformed heater. Verify the same stable output for telemetry, mapping, permissions and every action; never silently substitute the primary heater for an explicit invalid selection. | Test independent temperature and target validity, wrong units, stale age, zero and excess precision. Keep temperature_view behind exact representability checks and preserve text precision otherwise. Check device-specific accessible naming and the 80-character key_value limit. | Verify Off=0, hotend 170/190/200/210/220 and bed 40/50/60/80/100 Celsius, exactly once per deliberate activation. Preserve separate zero/setpoint pending locks and distinct outcomes including simultaneous failures, refusal and acknowledged-without-readback. | Check numeric editor only for the matching profile output and correct output argument, retained draft caption and no request on navigation. Test both fallback actions, touch, encoder, joystick, buttons, round clipping, fixed exits, recovery and no replay. | Only the default hotend is rendered. Explicit-slot identity stability, permitted output ranges, per-request correlation and nonprimary numeric editor support are not demonstrated.

### Historical comparison or proposal — component-adoption-gallery.html #preset-temperature
Source: [component-adoption-gallery.html](../../../../../docs/component-adoption-gallery.html#preset-temperature). Historic evidence; reconcile actual current revision before acting.

Compare a hotend with its reported target: Large centered readings distinguish the controller values from the six available preset actions. Stale and unavailable values retain their own messages. The browser rendered the hotend with separate value and unit nodes. Test 216 covers bed presets and checks the requested output, denial and recovery. Test 229 exercises the editor.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/heater-presets.yaml: 3.49-inch bar, landscape marlin/heater-presets.yaml 7 10.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/heater-presets.yaml: 3.49-inch bar, landscape printer/heater-presets.yaml 7 10.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/heater-presets.yaml: 3.49-inch bar, landscape prusa/heater-presets.yaml 7 10.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/heater-presets.yaml: 3.49-inch bar, landscape smoothie-glcd/heater-presets.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/heater-presets.yaml: 3.49-inch bar, landscape universal/heater-presets.yaml 8 10.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/heater-presets.yaml: 2.41-inch marlin/heater-presets.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/heater-presets.yaml: 2.41-inch printer/heater-presets.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/heater-presets.yaml: 2.41-inch prusa/heater-presets.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/heater-presets.yaml: 2.41-inch smoothie-glcd/heater-presets.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/heater-presets.yaml: 2.41-inch universal/heater-presets.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/heater-presets.yaml: 1.85-inch round marlin/heater-presets.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/heater-presets.yaml: 1.85-inch round printer/heater-presets.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/heater-presets.yaml: 1.85-inch round prusa/heater-presets.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/heater-presets.yaml: 1.85-inch round smoothie-glcd/heater-presets.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/heater-presets.yaml: 1.85-inch round universal/heater-presets.yaml 11 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/heater-presets.yaml: 3.49-inch bar, portrait marlin/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/heater-presets.yaml: 3.49-inch bar, portrait printer/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/heater-presets.yaml: 3.49-inch bar, portrait prusa/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/heater-presets.yaml: 3.49-inch bar, portrait smoothie-glcd/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/heater-presets.yaml: 3.49-inch bar, portrait universal/heater-presets.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/heater-presets.yaml: 5-inch marlin/heater-presets.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/heater-presets.yaml: 5-inch printer/heater-presets.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/heater-presets.yaml: 5-inch prusa/heater-presets.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/heater-presets.yaml: 5-inch smoothie-glcd/heater-presets.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/heater-presets.yaml: 5-inch universal/heater-presets.yaml 4 52.9 x 5.4

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-26
Source: [operator-screen-comparisons.html](../../../../../docs/demo/operator-screen-comparisons.html#comparison-26). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/heater-presets.yaml: Heater presets: Heater presets put measured and reported target temperature together and fit routine setpoints in one row on wide, short displays. Session transcript line 2508. Heater presets use a single row on wide, short displays and two rows on other layouts so routine targets are visible with less scrolling. Before route examples/interface-sets/printer/heater-presets.yaml · source SHA-256 19e12cdd794ba9091adf10226a66b0e757b92159aab10efa986aa9210b29b748 After route examples/interface-sets/printer/heater-presets.yaml · source SHA-256 9bb3f0ad318875525dfe8a2d684df95cc7cc142d9d6dd3e109b647aaa9a100ff

### Historical comparison or proposal — research-screen-comparisons.html #comparison-29
Source: [research-screen-comparisons.html](../../../../../docs/demo/research-screen-comparisons.html#comparison-29). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/heater-presets.yaml: Heater presets: Small round Heater presets keeps the reported target readable next to measured temperature. Session transcript line 140542. Compact round heater setpoints keep the controller-reported target readable beside the measured temperature. Before route examples/interface-sets/prusa/heater-presets.yaml · source SHA-256 4c4bbf575201b1d3a7fe58733640b3e61213440f2db6c568fff46579d111b86a After route examples/interface-sets/prusa/heater-presets.yaml · source SHA-256 5e07809fb01384482fca1f4b14f992cfd696853101bfce97d931de45e65150ee

### Historical comparison or proposal — astra-screen-design.html #heater-presets-0-2
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#heater-presets-0-2). Historic evidence; reconcile actual current revision before acting.

Give the temperatures room to breathe: Now fully in view — 24 °C, 0 °C Make measured and target temperatures the first readable comparison. On the narrow portrait bar, stack the two readings to recover the truncated target label and give both preset rows more of the unused height. On the 144-pixel display, recover space for the clipped readings by reducing internal padding and vertical gaps. On the standard round layout, tighten the gaps and numeric entry height so the custom setpoint is easier to reach while preserving equal preset sizes. Center unavailable explanations and onward actions without centering overflowing scroll containers. Keep the compact round layout and landscape action rails intact. The unsupported single-link page needs navigation review and one-step Back to its meaningful parent. Verify bed presets, controller limits, observation refresh, alarm and delivery states, unpictured roots and larger displays with additional frames. Check rail continuity across destinations and Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum. These presentation edits have not been rendered.

### Historical comparison or proposal — astra-screen-design.html #heater-presets-0-1
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#heater-presets-0-1). Historic evidence; reconcile actual current revision before acting.

Give the temperatures room to breathe: Off · 51 × 60 → 53 × 96 px Make measured and target temperatures the first readable comparison. On the narrow portrait bar, stack the two readings to recover the truncated target label and give both preset rows more of the unused height. On the 144-pixel display, recover space for the clipped readings by reducing internal padding and vertical gaps. On the standard round layout, tighten the gaps and numeric entry height so the custom setpoint is easier to reach while preserving equal preset sizes. Center unavailable explanations and onward actions without centering overflowing scroll containers. Keep the compact round layout and landscape action rails intact. The unsupported single-link page needs navigation review and one-step Back to its meaningful parent. Verify bed presets, controller limits, observation refresh, alarm and delivery states, unpictured roots and larger displays with additional frames. Check rail continuity across destinations and Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum. These presentation edits have not been rendered.

### Historical comparison or proposal — astra-screen-design.html #heater-presets-0-4
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#heater-presets-0-4). Historic evidence; reconcile actual current revision before acting.

Give the temperatures room to breathe: Now fully in view — Numeric setpoint Make measured and target temperatures the first readable comparison. On the narrow portrait bar, stack the two readings to recover the truncated target label and give both preset rows more of the unused height. On the 144-pixel display, recover space for the clipped readings by reducing internal padding and vertical gaps. On the standard round layout, tighten the gaps and numeric entry height so the custom setpoint is easier to reach while preserving equal preset sizes. Center unavailable explanations and onward actions without centering overflowing scroll containers. Keep the compact round layout and landscape action rails intact. The unsupported single-link page needs navigation review and one-step Back to its meaningful parent. Verify bed presets, controller limits, observation refresh, alarm and delivery states, unpictured roots and larger displays with additional frames. Check rail continuity across destinations and Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum. These presentation edits have not been rendered.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../../../docs/research/screen-reviews/marlin/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/heater-presets.yaml: # Heater presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0c9e67671101f2d298243f75098a0c010659d4b93020ea338e490ac5c19b8e83`). This alias opens the Hotend page. The title, numeric editor link and mapping warning are readable. The mapping value and presets need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/heater-presets.md#browser-initial-1280720-desktop). SHA-256 `35a2cc967d41894b1410ac3e52d3a19af6ddfc541b622f0d969b0b9230fd98ad`. Alternate states and interaction require separate evidence. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The numeric setpoint entry, authorization advisory and output mapping fit. Presets continue below the scroll boundary. No control was activated. JPEG SHA-256 `b4816f280bb2cd476a038ea4625b2140ca2ef8c0e15d1fe7da4304c9a3699043`. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `218a0257eab06347b3bb6018f73cef7e453a8540748021da76a263a6704f5a8a`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../../../docs/research/screen-reviews/printer/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/heater-presets.yaml: # Heater presets Source is `examples/interface-sets/printer/heater-presets.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `2880e5b3c0c4d038943323cf3e3bc0530ce4b9b544c156ea090ebb54d67f2231`). The Hotend title, numeric setpoint link and safety notice fit. The output mapping value needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `cf088a84891c75b105196015b2a72b9005772b9e0c768e5c529d82f645d0afe8`. The setpoint link, mapping warning and hotend mapping fit. Historical desktop Printer browser replay JPEG SHA-256 `21cadfa1922b03f7117b5c616ce96cce72a2326bc28f7db084fd571d21f64fe0`. The mapping warning and all temperature choices fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `90682983776edd951e3a3ebca41232919a185c5146d9738f1f4eaa3e5b9d20b3`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../../../docs/research/screen-reviews/prusa/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/heater-presets.yaml: # Heater presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0c9e67671101f2d298243f75098a0c010659d4b93020ea338e490ac5c19b8e83`). This alias opens the Hotend page. The title, numeric editor link and mapping warning are readable. The mapping value and presets need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/heater-presets.md#browser-initial-1280720-desktop). SHA-256 `35a2cc967d41894b1410ac3e52d3a19af6ddfc541b622f0d969b0b9230fd98ad`. Alternate states and interaction require separate evidence. ## Historical compact operations review 12 256×144 engine viewport, 384×216 retained image, synthetic fixture. The route resolves to Hotend. The numeric setpoint link, mapping warning and hotend mapping fit. No control was activated. JPEG SHA-256 `5ce1d522bed39dd8639c16d39e327b68fbe44e31c15dd9cfcc543fdb49382d2b`. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `9338c7c9a84277a3f22ec7d53c68d59bee33c8418ac081092c2b5af2b8f12d74`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../../../docs/research/screen-reviews/smoothie-glcd/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/heater-presets.yaml: # Heater presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `978261263b771b066dc50e5518419cb39f7f3acbd045e5a2070284452316bd3d`). This alias opens the Hotend page. The title, numeric editor link and mapping warning are readable. The mapping value and presets need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The mapped Hotend fixture shows a visible mapping, full material and rating guidance, Off and five temperature choices. The fixed footer fits. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `35a2cc967d41894b1410ac3e52d3a19af6ddfc541b622f0d969b0b9230fd98ad`. ## Historical compact operations review 13 256×144 engine viewport, 384×216 retained image, synthetic fixture. The route resolves to Hotend. The numeric setpoint link, mapping warning and hotend mapping fit. No control was activated. JPEG SHA-256 `9da9f2e115d746856ee3347d739e1fb7370f79ee86400d74f50eca2feb8add6f`. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `a2217e336839be19c362161fae56804fc4d44104329a343344fc62845a118c55`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../../../docs/research/screen-reviews/universal/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/heater-presets.yaml: # Heater presets Source is `examples/interface-sets/universal/heater-presets.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `2880e5b3c0c4d038943323cf3e3bc0530ce4b9b544c156ea090ebb54d67f2231`). The numeric setpoint link and output authorization warning fit. The mapping value reaches the scrolling boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `45d7ee63164397b9d854f692e12c2e1c2200f61e4a8af30b91470102fde2daba`. Editor link, mapping warning and hotend mapping fit. Historical desktop Universal browser replay JPEG SHA-256 `4f9057b2d35e85bd301bb583622c92e9038ad29e3de0d9720ee0ff1dd13ad991`. Mapping caveat and six preset actions fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `ba967a0ddb8bdae732e403d21d2ddfdeed8aafae99dc874efe5885403d96809e`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R25 R25-S1 actual operator navigation
Synthetic read-only browser preview printer, panel-landscape; staged YAML SHA-256 d5710a674aeb010c9c2405838ef797b4bd9fd840af3bda1d8b799f53667fd6fd. R25-S1-F6: Hotend detail shows Measured 24.0 and Reported target 0.0 with permission warning.; R25-S1-F7: Same detail; preset controls muted and untouched.. See docs/research/shift-notes.html#ref-R25-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S2 actual operator navigation
Synthetic read-only browser preview printer, panel-portrait; staged YAML SHA-256 d5710a674aeb010c9c2405838ef797b4bd9fd840af3bda1d8b799f53667fd6fd. R25-S2-F4: Heated bed detail visibly 40 and 60, permission warning and muted presets.; R25-S2-F5: Later frame changes both readings to Stale · 5 s; raw assertion preceded screenshot.. See docs/research/shift-notes.html#ref-R25-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S3 actual operator navigation
Synthetic read-only browser preview printer, esp-square; staged YAML SHA-256 d5710a674aeb010c9c2405838ef797b4bd9fd840af3bda1d8b799f53667fd6fd. R25-S3-F5: Hotend detail Measured 24.0 partly clipped and Reported target No reading.; R25-S3-F6: Same verified detail, permission warning.. See docs/research/shift-notes.html#ref-R25-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-portrait; staged YAML SHA-256 d5710a674aeb010c9c2405838ef797b4bd9fd840af3bda1d8b799f53667fd6fd. R25-S7-F7: Bed measured 22.0, target 0.0 and permission notice.; R25-S7-F8: Same verified bed detail, disabled-looking presets untouched.. See docs/research/shift-notes.html#ref-R25-S7, exact trace and actual capture. No production change or physical qualification.
