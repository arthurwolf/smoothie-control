# Heater presets — screen design history

**Source:** [heater-presets.yaml](heater-presets.yaml) · ID `universal-small-heater-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8b7fb8be39f9d34e5145a3b53141d0938ce98b067d0c1197fddf29e403fdfe17` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap temperature presets for the hotend or heated bed (chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (120), `container` (100), `text` (88), `machine_request` (72), `set_output` (72), `navigate` (36), `back` (12), `icon` (12), `temperature_view` (2).
- Current visible labels from authored roots (sample, not a render): `Heater presets`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Measured`, `No reading`, `Reported target`, `Output control not permitted`, `Off`, `170 °C`, `40 °C`, `190 °C`, `50 °C`, `200 °C`.
- Addressable binding references (sample): `(parameters.heater == "hotend") ? ("Hotend") : ("Heated bed")`, `(parameters.heater == "hotend") ? ("Hotend") : ("Bed heat")`.
- Current variant roots: 11 selector records, including: `{"max_width": 319, "priority": 10, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))"}`; `{"max_height": 159, "priority": 20, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))"}`; `{"min_width": 420, "min_height": 160, "max_height": 240, "priority": 25, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\")`; `{"when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))", "priority": 1}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!((((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (paramete`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!((((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (paramete`; `{"max_width": 319, "priority": 40, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))", "shape": "round", "min_height": 16`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Hotend] Heater presets
- Machine dashboard > [Hotend] Heaters > [Hotend] Heater presets
- Machine dashboard > [Tasks] Print preparation > [Filament] Filament > [Hotend controls] Heater presets

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `output-setpoint.yaml`.

Direct incoming source references (5, not a reachability claim): [filament.md](filament.md), [heaters.md](heaters.md), [home.md](home.md), [peripherals.md](peripherals.md), [temperature.md](temperature.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2364/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4093/−2332).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+212/−256).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+606/−336).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+60/−49).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+28/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+633/−265).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 399. The pictured Hotend controls are already strong: 800×480 and 360 show 24.0 °C measured and 0.0 °C reported target above six well-separated presets and Numeric setpoint. Micro keeps a 3×2 grid with compact text, while the bar uses six equal peers. The critical flaw is potential identity divergence: the readouts use profile-default outputs, but commands can resolve device slots. A selected nondefault heater could display the wrong temperature. No visible draft or acknowledgment establishes applied heat. Proposal 1: temperature_view · revise | n12_temperature / n15_temperature | Validate heater exactly as hotend or bed. Honor the verified omitted/-1 default contract only; for an explicit device require the matching existing hotend_slot or heater_slot ID and correct unit. Use the identical resolved ID in temperatures, targets, mapping, eligibility and set_output expressions. Invalidate changed mappings. Preserve existing custom decimals 1 views only when exactly representable, with explicit a11y labels, show_target false and complementary exact text or stale-age/mapping/unit reasons. | The two supplied route records omit device, yet the heater list passes it. The current fallback to the default on any missing slot is unsafe, and no reusable resolved-ID binding mechanism is demonstrated. Proposal 2: key_value · accept | Output mapping | Use an inline foreground Output pair directly beside or above the readings for repeated devices; stack it on narrow roots when necessary. Show the full selected label or ID and an explicit mapping failure. Keep lengthy identities readable outside the component's 80-character value limit. | Identifies what Off or a preset affects before activation, at the cost of a short line when device identity matters. Proposal 3: label · accept | n6 / n7 / output_matching_delivery / output_delivery_guidance | Use named foreground labels for Set and Off, binding each to its own delivery channel. Condense identical states only with explicit scope; keep nonmatching outcomes separately legible. Preserve acceptance versus observed target and Edit draft text. | Avoids losing one request result behind compact severity prioritization. Proposal 4: alert · revise | locked-set-output | Use distinct short nonclosable warnings for proven blockers and each unresolved result. Keep setpoint and Off feedback separately named; condense only identical outcomes with explicit scope. Preserve capability, unit, applicable hotend active checks and each channel's own pending inhibition. Never infer effective output from acceptance. | Capability absence, host denial, identity failure and uncertain delivery are not interchangeable. One generic warning would obscure the independent zero and nonzero channels. Proposal 5: empty_state · revise | unavailable-reason | Retain a centered heater-specific reason when loading, failure or missing hardware must be explained. Use separate static actions for discovery.yaml on profile error and extensions.yaml otherwise. Audit any genuinely navigation-only single-link branch at its caller for safe bypass and one-step Back; never bypass a preset or automatically send heat. | An unavailable branch can carry meaningful state or merely be a lone safe onward link. The proposed unconditional never-bypass rule conflicts with the latter case. Proposal 6: stack · accept | Off / 170 °C / Numeric setpoint | Preserve two equal three-button rows on 800, 360 and 144p and six peers on the bar. Stretch equal-width children, keep visible gaps and themed normal/disabled outlines, and refit page-wide labels including Edit draft. Keep numeric navigation restricted to its original matching default output. | Retains the good direct preset layout while improving compact recognition and target consistency. Proposal 7: scroll_area · accept | Numeric setpoint | When messages or mapping cause overflow, use one vertical task viewport with focus reveal and fixed exits, keeping heater identity and critical outcome visible where possible. | Avoids clipping controls during non-idle states without shrinking the preset grid. Checks/uncertainties: Test actual list callers with default and nondefault hotend/bed slots, removal, inactive hotend, unit mismatch, stale/null and high-precision samples. Check session/epoch changes and no wrong-target numeric editor. | Verify exact hotend 170/190/200/210/220 and bed 40/50/60/80/100 Celsius requests and independent zero. Numeric setpoint passes only matching default output hotend or bed. Check host guards, concurrent outcomes and no automatic replay. | Check compact dual-message overflow, complete focused preset and numeric-link labels, touch versus physical activation, Back and valid draft retention. | Device routing inventory is incomplete relative to caller source. No bed, multi-heater, failure or delivery captures are shown. Static segmented choices or a bottom sheet do not preserve these guarded immediate actions; no thermal history is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/heater-presets.yaml 8 10.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/heater-presets.yaml 11 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/heater-presets.yaml 11 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/heater-presets.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/heater-presets.yaml 4 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../docs/research/screen-reviews/universal-small/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

# Heater presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `48eae98fed4c235e7ccb5022b12ac47974e8eaeffac58928242cd39328c9ee16`). The Hotend alias fits the warning and mapping name. Off, 170 °C and 190 °C fit; the next temperature reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The named Hotend mapping, full mapping advisory, Off and five temperatures fit. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `5ce616a861f0d532615ebb55a6db5e34dcdbc193decd1de1d1d605347dc29329`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `82948204dda5d9784a54e9810d3836645730053c5216e16daadda8e0e3fb2dfe` for universal-small. The mapping requirement, Numeric setpoint and Hotend mapping fit. Further controls begin below the scroll edge. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `88725e6fb2dcbc4eb14589c9a500fd00d81e5f92209c471c026be635243195c6`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
