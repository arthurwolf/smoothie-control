# Output setpoint — screen design history

**Source:** [output-setpoint.yaml](output-setpoint.yaml) · ID `universal-large-output-setpoint` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8ae4a9238db8a00365c0724eab88b1cfe303b0b0a44391dfca826eb998ab3a8d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Enter an exact value for one output (chosen by parameter), for example a temperature or spindle speed, and send or zero it.

- Root kind: `container`.
- Component/node kinds in current source: `text` (78), `container` (61), `button` (48), `set_state` (36), `machine_request` (20), `set_output` (20), `number_input` (10), `navigate` (9), `temperature_view` (8), `slider` (6), `menu_link` (4), `back` (3), `icon` (3), `divider` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Output setpoint`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Measured`, `No reading`, `Measured temperature`, `Reported target`, `Reported target temperature`, `Edit °C`, `Requested celsius`, `Requested percent`, `Requested rpm`, `Requested normalized`.
- Addressable binding references (sample): `at(machine.temperatures, machine.interface_profile.hotend_output).value`, `at(machine.targets, machine.interface_profile.hotend_output).value`, `at(machine.temperatures, machine.interface_profile.bed_output).value`, `at(machine.targets, machine.interface_profile.bed_output).value`, `session.operator_hotend_value ?? 0`, `session.operator_bed_value ?? 0`, `session.operator_fan_value ?? 0`, `session.operator_spindle_value ?? 0`, `session.operator_spindle_normalized_value ?? 0`, `range_operator_fan_value`, `range_operator_spindle_value`, `range_operator_spindle_normalized_value`.
- Current variant roots: 2 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5, "when": "((machine.interface_profile.extruder == true) && (parameters.output == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.output == \"bed\")) || ((machine.interf`; `{"when": "((machine.interface_profile.extruder == true) && (parameters.output == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.output == \"bed\")) || ((machine.interface_profile.fan == true) && (parameters.output == \`.

Authored navigation examples:
- Universal workspace > [Hotend] Heater presets > [Numeric setpoint] Output setpoint
- Universal workspace > [Job] Job > [Tune] Tune job > [Fan] Cooling fan > [Numeric setpoint] Output setpoint
- Universal workspace > [Tasks] Turning preparation > [Turning setup] Turning setup > [Spindle] Spindle > [Spindle 0–1] Output setpoint

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`.

Direct incoming source references (4, not a reachability claim): [fan.md](fan.md), [heater-presets.md](heater-presets.md), [output-editors.md](output-editors.md), [spindle.md](spindle.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+5444/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+8/−5444).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1987/−1).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+48/−31).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+10/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1196/−859).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-08 · Agent report (not independent verification), Claude 63045fac-020d-46ee-aab1-672c268cc45b item 45a2dd83-5936-46dc-99fc-b49d4ee8256b: **One problem to know about:** the heater and fan value page (`universal-large/output-setpoint.yaml`) currently fails to load because it is over the engine's size limit. It loaded with the new menu and grew past the limit during later edits, apparently another agent's work on the screen generator. I sent a note to the agent I think is doing that.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 339. The 800×480 hotend example separates measured 24.0 °C and reported 0.0 °C from an editable-looking zero, disabled Apply and separately available Off. The initial zero is a display fallback, not an entered session value. On 360 and 640×172 the thermal digits are cut inside the reading surfaces; the circle also leaves the command row below the fold. At 256×144 only general metadata appears. Five distinct output modes require different units, exact input ranges, step semantics and dispatch conversions. The spindle labels currently omit the unit at the editor and final Apply action. Proposal 1: temperature_view · accept | n12_temperature, n15_temperature, n19_temperature, n22_temperature | Retain custom sources and exact one-decimal Celsius guards, explicitly set show_target false on each independent view, use small size in constrained roots and reserve measured height for caption, digits and unit. Preserve precision-sensitive fallback text plus Not mapped, Wrong unit, Stale and No reading. | Restores complete measured/target comparison without inventing target data or treating a draft as telemetry. Proposal 2: slider · accept | range_operator_fan_value, range_operator_spindle_value, range_operator_spindle_normalized_value | Lay out each applicable slider with its parameter label and track on the left and existing contrasting centered number_input on the right, reserving about a quarter of the row when it fits. Keep the same session draft, explicit 0–100/1, 0–24000/100 and 0–1/0.05 bounds and steps pending controller validation. Neither change nor commit sends a request. | Makes rapid adjustment and exact entry agree without replacing the numeric field or creating a second applied value. Proposal 3: fieldset · revise | n34, n41–n51 | Use separate parameter-guarded plain fieldsets with literal Draft °C, Draft %, Draft RPM or Draft 0–1 legends. Retain the original number_input IDs, change actions, input steps and unsigned signed-step captions with units; place the actual mapping and saved draft before Apply. Show incomplete-edit status only via a verified edit lifecycle, not keyboard presence. Do not initialize session drafts from display defaults. Keep Off separately guarded outside the editing group. Require reviewed target/session/epoch identity and controller limits before activating Apply. | fieldset.legend is decode-time text, error_text is bindable but only an error text node is implemented, and disabled affects all children. The supplied n51 uses keyboard availability rather than a demonstrated editing-state signal. There is no captured per-output context in these excerpts. Proposal 4: alert · accept | n6, n7, locked-set-output | Use nonclosable local alerts for not_sent, uncertain or blocked outcomes, retaining separate request identities. Keep pending and accepted text visible, with acceptance explicitly not treated as applied telemetry. Preserve existing independent zero/nonzero pending protections and prevent unintended replay after context changes. | Makes failed or ambiguous delivery visible without delaying an authorized Off action. Proposal 5: scroll_area · accept | Output setpoint | Use one vertical viewport for the paired readings and draft editor, with a stable Apply/Off row outside when measured space permits; keep Back/Home/Stop accessible. On short landscape place readings beside the editor before accepting overflow. Do not nest scrolling inside number_input buttons. | Restores complete readings and command reachability instead of displaying cropped values only. Proposal 6: key_value · additional | n65/n68/n71/n74/n77 and n79–n82 | Use a mono Saved draft pair with a null-aware No draft value, especially for n71 before its PWM conversion. Show the applicable mapped ID as a separate bound pair even for sparse configurations. Use wrapping text for values exceeding the 80-character limit. | Prevents an unentered fan value or a changed output mapping from looking like a reviewed command. The operator can compare the intended value with actual telemetry. Checks/uncertainties: Cover hotend 0–300 and bed 0–120 in °C with exact 1 and adjustment 5, fan 0–100 with round(percent×255/100), RPM 0–24000 step 100 and normalized 0–1 step 0.05. Check actual controller-specific limits and invalid arguments. | Inspect the emitted ID, unit and exact value for Apply and Off. Verify null versus entered zero, independent zero/setpoint pending guards, authorization, denial, uncertainty, late replies, remap and no replay. | Check slider change/commit produce no machine requests, keyboard and physical exact editing, touch drag versus scroll, signed step names, draft retention after Back/resize and visible Apply/Off on eligible roots. | Only hotend is rendered. Numeric editing state, service validation, target capture and request correlation are unseen. A stepper_input or numeric_keypad would alter exact entry/clamping semantics; no replacement is justified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/output-setpoint.yaml 10 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/output-setpoint.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/output-setpoint.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/output-setpoint.yaml 13 0.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/output-setpoint.yaml 13 52.9 x 5.4

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-29
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-29). Historic evidence; reconcile actual current revision before acting.

Output setpoint: The mapped output editor avoids displaying misleading readings after disconnection or a unit mismatch. Session transcript line 24844. Filament and output panels hide numeric readings when the controller is disconnected or the configured output units do not match the panel. Before route examples/interface-sets/universal-large/output-setpoint.yaml · source SHA-256 3796984ea23d6ecdef82904dbfde95bfff15e59b86ad56431c77cfa14104231e After route examples/interface-sets/universal-large/output-setpoint.yaml · source SHA-256 6817d708280ed6e3014f2d50593bcf8df953576934e8684b829cb0dcacd86615

### Historical comparison or proposal — panel-changes.html #ranked-07
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-07). Historic evidence; reconcile actual current revision before acting.

Spindle speed setpoint: Drag to set the draft or type the exact value. Apply still sends the request.

### Historical comparison or proposal — astra-screen-design.html #output-setpoint-3-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#output-setpoint-3-2). Historic evidence; reconcile actual current revision before acting.

Make the controller’s answer visible: Now fully in view — Settings, Settings, hotend · Fixed workspace rail The operator needs to compare the draft with the measured output and reported target before applying a change. On the narrow portrait display, stack the two readings at full width to recover the clipped target label and use the spare vertical space. On the shortest display, reclaim editor padding and internal gaps so the readings begin sooner without shrinking buttons. On standard panels, tighten the gap above the readings and emphasize the editable value. On Universal Large, place state and progress beside their labels and use compact horizontal rows for configuration details, retaining the prominent paired readings and separate navigation rail. Center unavailable explanations without centering scrolling content. Keep the existing round layouts and landscape action rail where space is already constrained. The input surface and misleading dropdown-like hint need renderer review. Verify actual editing, long spindle values, unavailable readings, other configured devices, alarms, observation refresh, focus reveal and rail movement with companion frames. Unpictured roots and sizes remain visually unverified. Check Universal Large eligibility above 800 × 600 separately from the generator’s 600 × 400 minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Spindle speed setpoint: Drag to set the draft or type the exact value. Apply still sends the request.

### Existing Markdown review (recorded at earlier revision) — output-setpoint.md
Source: [output-setpoint.md](../../../docs/research/screen-reviews/universal-large/output-setpoint.md). Historic evidence; reconcile actual current revision before acting.

# Output setpoint default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `42d1690bff0ff8419c7617f7b15d9ee59c19aa729e9f41b3e79e158b07963580`). The default Hotend °C title, zero input, signed five-degree steps and separate Apply and Off actions fit. Readbacks require scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact observation and editor review 256×144 engine viewport, retained browser preview, synthetic fixture. Byte-identical to the [inspected initial frame](../universal-large/setpoint-hotend.md#historical-compact-observation-and-editor-review). No control was activated. JPEG SHA-256 `7c56f5935b7ec01c8aeefc43b48e3717872cb239d9aef693e04e5ce44f90c9ff`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `7a220e87ec1bc12cf889ae8d49c8925c871b62460576ddd2838a1381d0e56627` for universal-large. The Hotend editor, mapping and limits fit beside the sidebar. The historical unset reading shows a Celsius suffix. See [matched unit evidence](../host/spindle-editor-captions.md). No control was activated. ## Research-led output delivery update **Disposition: improved, partially verified.** Source SHA-256 `7ceaa773ccc0d9d8aa544343bf7f7d5239b218a424faa862d76aded9f8e1d3ac`. The [screen design rules](../../../screen-design-rules.md) call for separating actual readings, draft values and delivery outcomes. The shared editor now fixes delivery feedback above its scrolling fields and guards repeated submissions while preserving access to Off. All 30 final-source simulated journeys passed across five output mappings and six display presets. They exercised draft cancellation, disconnect and reconnect, a single Apply, Off while Apply was pending, acknowledgment and refusal, and Back to the synthetic caller's focus. Both messages fit the clip rectangles while both requests were pending and after Off was acknowledged. No machine transport was used. The package's Hotend editor also passed the real browser text-paint check for concurrent feedback at four constrained geometries with the authored theme. See [coverage and packed-target evidence](../coverage.md#output-setpoint-feedback). Native panel painting, additional themes and physical input remain open. The editor now labels the input “Draft” beside the value. Updated source SHA-256 `1d94f7db663805e533abf241af3e5d843fdfaba3bc900971b5939785615eb95b`. The same 30 simulated journeys passed on this revision and both delivery messages remained visible during concurrent feedback. The short-height layout now includes the 640×172 panel. Final source SHA-256 `5e7b01755bc05939ecd57e3ea6a798c4493c3c505c88aea62f31b26c8b7e448e`. The five output journeys at this size passed on the updated source, and the Chromium Hotend check showed Draft and both mixed-status captions fully in view.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M152 output drafts cloud replay
Current hotend/fan drafts retain values on Back/reopen and clear on output remap across fourteen native runtime cases. Ten compact layouts clip the Saved draft card entirely after reopening. Isolated candidate moves existing conditional draft card to start of scroll content and labels it Draft · not applied; fourteen of fourteen visible and full editor focus, known readback clipping unchanged. Fourteen bed/normalized-spindle collateral cases also pass; RPM spindle fixture did not open, remains unverified. No shared YAML or real machine actions, visual acceptance pending. [Exact replay, patch and limitations](../../../docs/research/shift-notes-iris-20261224/M152-OUTPUT-DRAFT-CLOUD-20261229.json).
