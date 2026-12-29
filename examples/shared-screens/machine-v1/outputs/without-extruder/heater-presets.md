# Heater presets — screen design history

**Source:** [heater-presets.yaml](heater-presets.yaml) · ID `machine-v1-outputs-without-extruder-heater-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a37839502c351d5ef492f8e929737d7dcfa04ba39b2a728c22836d9180e12585` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap temperature presets for the hotend or heated bed (chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (114), `container` (100), `text` (88), `machine_request` (72), `set_output` (72), `navigate` (30), `back` (12), `icon` (12), `temperature_view` (2).
- Current visible labels from authored roots (sample, not a render): `Heater presets`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Measured`, `No reading`, `Reported target`, `Output control not permitted`, `Off`, `170 °C`, `40 °C`, `190 °C`, `50 °C`, `200 °C`.
- Addressable binding references (sample): `(parameters.heater == "hotend") ? ("Hotend") : ("Heated bed")`, `(parameters.heater == "hotend") ? ("Hotend") : ("Bed heat")`.
- Current variant roots: 11 selector records, including: `{"max_width": 319, "priority": 10, "when": "((false) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))"}`; `{"max_height": 159, "priority": 20, "when": "((false) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))"}`; `{"min_width": 420, "min_height": 160, "max_height": 240, "priority": 25, "when": "((false) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))"}`; `{"when": "((false) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))", "priority": 1}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!((((false) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))) ?? false)"}`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!((((false) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))) ?? false)"}`; `{"max_width": 319, "priority": 40, "when": "((false) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))", "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "((false) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))"`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls > [Hotend] Heater presets
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls > [Heaters] Heaters > [Heater] Heater presets
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Heated bed] Heater presets

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `shared/machine-v1/outputs/without-extruder/output-setpoint.yaml`.

Direct incoming source references (9, not a reachability claim): [heaters.md](../../../../interface-sets/cnc/heaters.md), [peripherals.md](../../../../interface-sets/cnc/peripherals.md), [heaters.md](../../../../interface-sets/laser/heaters.md), [peripherals.md](../../../../interface-sets/laser/peripherals.md), [heaters.md](../../../../interface-sets/lathe/heaters.md), [peripherals.md](../../../../interface-sets/lathe/peripherals.md), [heaters.md](../../../../interface-sets/plotter/heaters.md), [peripherals.md](../../../../interface-sets/plotter/peripherals.md), [temperature.md](../../common/temperature.md).

Shared body for 4 explicit aliases: [cnc/heater-presets.yaml](../../../../interface-sets/cnc/heater-presets.md), [laser/heater-presets.yaml](../../../../interface-sets/laser/heater-presets.md), [lathe/heater-presets.yaml](../../../../interface-sets/lathe/heater-presets.md), [plotter/heater-presets.yaml](../../../../interface-sets/plotter/heater-presets.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3993/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+607/−336).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+62/−51).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+580/−260).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/outputs/without-extruder/heater-presets.yaml:4262: concat("Edit draft · ", text(session.operator_bed_value), " °C")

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

Catalogue case 65. Only the CNC hotend-unavailable branch is pictured. At 800×480 and 360 the giant Available tools button overwhelms the reason; 256×144 and 640×172 show the same imbalance in less space. This does not establish that every supported host lacks heaters. In the operating code the measured and target bindings use profile-default IDs while the requests can use a selected slot. That mismatch is more important than presentation. The existing temperature_view branches are preferable to a gauge, range slider or temperature graph without verified ranges/history. Proposal 1: empty_state · revise | unavailable-reason | Retain the heater-specific title and reason. Use separate small empty_state instances with fixed Machine configuration or Available tools actions, events.action preserving the existing shared pushes. Reduce outer padding on micro if needed for the 44 px action. Consider bypass at an upstream purely redundant link only after verifying the full profile branch and one-Back history. | The helper destination varies with profile state, while empty_state action_text is literal. The historical lone-link bypass only applies when no meaningful explanation or state remains. Proposal 2: key_value · accept | n34/n35 | Display the resolved output identity beside the heater name before controls. Resolve explicit hotend_slot/heater_slot consistently; use profile defaults only for a valid default selection. If an explicit slot disappears, show Not mapped and block dispatch rather than silently redirecting to the default. | Prevents an operator heating another device after a mapping change. Proposal 3: temperature_view · accept | n12_temperature/n15_temperature | Bind separate custom Celsius views to machine.temperatures and machine.targets at the same resolved ID as the controls. Retain independent validity, nonnull and exact one-decimal representability tests, show_target:false, and explicit Measured/Reported target labels. Use small size where necessary. | Shows the correct actual and target without substituting a draft or rounded value. Proposal 4: label · revise | Measured / Reported target | Keep a centered wrapping primitive fallback for each measured/target channel, complementary to its exact one-decimal temperature_view predicate. Explicitly distinguish missing mapping, mismatched configured/observed units, stale with valid age, unavailable data and exact higher-precision text. Do not coerce one channel from the other. | The label component has no wrap or text_align prop, and a wrong observed unit currently falls through differently from a wrong configured unit. Proposal 5: panel · accept | Heater presets | Use a plain growing panel, side-by-side readings and presets on wide roots, stacked in the safe circle and compact rectangle. Keep the existing numeric bed editor only when the selected device is the profile bed; preserve draft state and argument. | Keeps actual, target and editable draft distinguishable without a preset overlay. Proposal 6: stack · accept | Off | Lay out visible actions in equal growing rows with gaps; render only the selected heater's Off and five preset buttons. Preserve hotend 170/190/200/210/220 and bed 40/50/60/80/100 °C, independent zero/set locks and hotend active guard. Revalidate controller context, host permission and permitted limits before dispatch. | Avoids uneven growth from hidden alternatives and preserves direct, explicit choices. Proposal 7: alert · accept | output_delivery_guidance | Show nonclosable local warning/error feedback for uncertain and not-sent outcomes. Preserve both delivery channels, including mixed priority, and distinguish accepted requests from reported targets. Retain readable independent pending and capability explanations. | Prevents an accepted heating request being mistaken for attained temperature. Checks/uncertainties: Render bed and hotend through CNC, laser, lathe and plotter; ensure explicit device slots never fall back to a different output on removal or remap. Compare title, ID, measurement, target and request identity. | Check both signs of measurement, zero target, stale and invalid time, mixed precision, profile loading/error and independent capability denial. Check all five original temperatures per heater plus Off, exact Celsius intents and each original pending guard. | Verify n31's bed-only numeric editor with matching profile output, draft preservation and no request on navigation. Test compact visibility under simultaneous outcomes, touch drag and physical focus, including fixed Back/Home/Stop and recovery. | No operational heater, nondefault slot, delivery or bed editor is rendered. The triggering profile selectors, slot identity contract, actual heater limits and host confirmation policy are not fully shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/heater-presets.yaml: 3.49-inch bar, landscape cnc/heater-presets.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/heater-presets.yaml: 3.49-inch bar, landscape laser/heater-presets.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/heater-presets.yaml: 3.49-inch bar, landscape lathe/heater-presets.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/heater-presets.yaml: 3.49-inch bar, landscape plotter/heater-presets.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/heater-presets.yaml: 2.41-inch cnc/heater-presets.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/heater-presets.yaml: 2.41-inch laser/heater-presets.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/heater-presets.yaml: 2.41-inch lathe/heater-presets.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/heater-presets.yaml: 2.41-inch plotter/heater-presets.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/heater-presets.yaml: 1.85-inch round cnc/heater-presets.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/heater-presets.yaml: 1.85-inch round laser/heater-presets.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/heater-presets.yaml: 1.85-inch round lathe/heater-presets.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/heater-presets.yaml: 1.85-inch round plotter/heater-presets.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/heater-presets.yaml: 3.49-inch bar, portrait cnc/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/heater-presets.yaml: 3.49-inch bar, portrait laser/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/heater-presets.yaml: 3.49-inch bar, portrait lathe/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/heater-presets.yaml: 3.49-inch bar, portrait plotter/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/heater-presets.yaml: 5-inch cnc/heater-presets.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/heater-presets.yaml: 5-inch laser/heater-presets.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/heater-presets.yaml: 5-inch lathe/heater-presets.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/heater-presets.yaml: 5-inch plotter/heater-presets.yaml 2 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #heater-presets-1-1
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#heater-presets-1-1). Historic evidence; reconcile actual current revision before acting.

Give the temperatures room to breathe: Layout changes · basis, direction, gap, max height, min height, padding, text align, text role Make measured and target temperatures the first readable comparison. On the narrow portrait bar, stack the two readings to recover the truncated target label and give both preset rows more of the unused height. On the 144-pixel display, recover space for the clipped readings by reducing internal padding and vertical gaps. On the standard round layout, tighten the gaps and numeric entry height so the custom setpoint is easier to reach while preserving equal preset sizes. Center unavailable explanations and onward actions without centering overflowing scroll containers. Keep the compact round layout and landscape action rails intact. The unsupported single-link page needs navigation review and one-step Back to its meaningful parent. Verify bed presets, controller limits, observation refresh, alarm and delivery states, unpictured roots and larger displays with additional frames. Check rail continuity across destinations and Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum. These presentation edits have not been rendered.

### Historical comparison or proposal — astra-screen-design.html #heater-presets-1-4
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#heater-presets-1-4). Historic evidence; reconcile actual current revision before acting.

Give the temperatures room to breathe: Layout changes · basis, gap, max height, min height, text align Make measured and target temperatures the first readable comparison. On the narrow portrait bar, stack the two readings to recover the truncated target label and give both preset rows more of the unused height. On the 144-pixel display, recover space for the clipped readings by reducing internal padding and vertical gaps. On the standard round layout, tighten the gaps and numeric entry height so the custom setpoint is easier to reach while preserving equal preset sizes. Center unavailable explanations and onward actions without centering overflowing scroll containers. Keep the compact round layout and landscape action rails intact. The unsupported single-link page needs navigation review and one-step Back to its meaningful parent. Verify bed presets, controller limits, observation refresh, alarm and delivery states, unpictured roots and larger displays with additional frames. Check rail continuity across destinations and Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum. These presentation edits have not been rendered.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../../../docs/research/screen-reviews/cnc/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/heater-presets.yaml: # CNC Heater Presets Reviewed the initial default-theme browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG. Round and landscape were checked in scaled previews. Exact hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). The Hotend alias shows its warning, mapping and numeric setpoint link. The compact marker crosses the first preset and round places it near the bottom of the mapping. Landscape shows all presets. See the [shared findings](../shared-causes.md) for the round heading and scroll marker. Alternate themes, scrolled, focused and native states remain open where applicable. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `1c9989a8be6e395205ab399bec9748c8efe093a008fa1ac64d915c488ef3e05c`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../../../docs/research/screen-reviews/laser/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/heater-presets.yaml: # Heater presets Source is `examples/interface-sets/laser/heater-presets.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `868a111fd42968ceb1d250a62001758fa7c20d08a0aad53d96904b2eb93620d2`). The numeric setpoint link and mapping warning fit. The mapping value reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `7202baffb9a75e0977777e5d85e70bfb4639fbaca239b3dad5ce3a862b41dc36` for laser. The initial viewport is byte-identical to the frame documented in the [plotter hotend review](../plotter/hotend.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `35a2cc967d41894b1410ac3e52d3a19af6ddfc541b622f0d969b0b9230fd98ad` for laser. The initial viewport is byte-identical to the frame documented in the [marlin heater-presets review](../marlin/heater-presets.md). Interaction is tracked separately. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `17f16b773ff0da1657649b428006073a233cc182467d6654248f2dee4ce3fda4`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../../../docs/research/screen-reviews/lathe/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/heater-presets.yaml: # Heater presets Source is `examples/interface-sets/lathe/heater-presets.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `a45efb56499131f6846e7ca39598f87e618c960708b47d98896ade2a42cf3cf6`). The numeric setpoint link and mapping warning fit. The mapping value reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `c6797760144e5f66bd63a4dd3cf5fec1da70a53b03129709ec89952738878d69`. The numeric editor link, mapping requirement and hotend mapping fit. Historical desktop Lathe browser replay JPEG SHA-256 `4ab6c144d8b007bac9e5ce0b7c4926066f49b67695b53ef705f064e6b3eac4c9`. The mapping warning and six output presets fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `231df45b1c341991af5a13a23e776c5cf5ae39677f19073ddac88ea728a88b6a`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../../../docs/research/screen-reviews/plotter/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/heater-presets.yaml: # Heater presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `978261263b771b066dc50e5518419cb39f7f3acbd045e5a2070284452316bd3d`). This alias opens the Hotend page. The title, numeric editor link and mapping warning are readable. The mapping value and presets need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/heater-presets.md#browser-initial-1280720-desktop). SHA-256 `35a2cc967d41894b1410ac3e52d3a19af6ddfc541b622f0d969b0b9230fd98ad`. Alternate states and interaction require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `58bd52810cea602490fe2de0a5a20e0c0aa259ea3514f334d8df8f4c837c0d3e` for plotter. The mapping requirement, Numeric setpoint and Hotend mapping fit. Further controls begin below the scroll edge. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `3e2685c643dbc1800d20ac0c3bb14abb7be440a4331a943a8b028a90b5b54af2`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
