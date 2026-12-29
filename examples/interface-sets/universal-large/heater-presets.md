# Heater presets — screen design history

**Source:** [heater-presets.yaml](heater-presets.yaml) · ID `universal-large-heater-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9b906607a5e9f2cc6404196ee5de4eb3c18f0a970d7d6bc086dfada98db6ad2d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap temperature presets for the hotend or heated bed (chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (36), `container` (35), `text` (30), `machine_request` (24), `set_output` (24), `navigate` (13), `menu_link` (4), `temperature_view` (4), `back` (3), `icon` (3), `divider` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Heater presets`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Measured`, `No reading`, `Measured temperature`, `Reported target`, `Reported target temperature`, `Output control not permitted`, `Off`, `170 °C`, `40 °C`, `190 °C`.
- Addressable binding references (sample): `(parameters.heater == "hotend") ? ("Hotend") : ("Heated bed")`, `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5, "when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))"}`; `{"when": "((machine.interface_profile.extruder == true) && (parameters.heater == \"hotend\")) || ((machine.interface_profile.heated_bed == true) && (parameters.heater == \"bed\"))", "priority": 1}`.

Authored navigation examples:
- Universal workspace > [Hotend] Heater presets
- Universal workspace > [Hotend] Heaters > [Hotend] Heater presets
- Universal workspace > [Motion] Manual movement > [Filament setup] Filament > [Hotend controls] Heater presets

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `output-setpoint.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`.

Direct incoming source references (5, not a reachability claim): [filament.md](filament.md), [heaters.md](heaters.md), [home.md](home.md), [peripherals.md](peripherals.md), [temperature.md](temperature.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+3235/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4666/−3201).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1157/−4659).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+227/−100).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+47/−38).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+2/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+265/−94).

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

Catalogue case 310. At 800×480 the hotend grid is effective: separate 24.0 °C and 0.0 °C observations, six well-spaced actions and Numeric setpoint. On 360 and 640×172 the digits are visibly cut inside their reading surfaces, not just at the scrolling boundary. The 256×144 initial body is rail metadata. More importantly, measured and target bindings use profile defaults while presets can address indexed devices. An invalid explicit slot can silently fall back to the default output. This is a target-identity issue before it is a typography issue. Proposal 1: temperature_view · accept | n12_temperature / n15_temperature | Resolve the same hotend_slot or heater_slot id as the request, with default only for legitimate default entry. Bind measured and reported target separately at that id, source custom, show_target false; retain independent known/unit/non-null/precision tests and exact text/stale-age fallbacks. Use small size on short or round roots and reserve full measured digit/unit height. | Prevents wrong-heater monitoring and restores cut readings without rounding away original precision. Proposal 2: key_value · revise | n34 / n35 | Validate heater as hotend or bed and distinguish absent device from an explicit unresolved slot. Surface the resolved ID before presets using a mono key_value or wrapping text for long IDs. Validate slot identity against captured entry context and suppress dispatch on removal, reorder or changed session/epoch until re-reviewed. Preserve existing default-only exact editor predicates and respective output arguments. | A default heater is legitimate for an unindexed caller, but an explicit index supplied by heaters.yaml must resolve to the intended device, not just a nonempty current slot. key_value values are limited to 80 characters. Proposal 3: alert · accept | n6 / n7 / locked-set-output | Show nonclosable local warning/error alerts for lock, not-sent and uncertain delivery. Retain separate ordinary pending and accepted messages for setpoint and zero; acceptance must not mutate measured or reported target. Keep independent pending gates, particularly Off availability. | Clarifies delivery without blocking access to the zero request indiscriminately. Proposal 4: stack · accept | n17–n31 preset controls | Keep two equal three-column preset rows with gaps, plus a full-width exact-edit link. On short wide roots try readings at left and controls at right; reserve units and gaps before distributing height. Retain each authored value and argument. | Retains the effective wide grid without sacrificing observation fit. Proposal 5: scroll_area · accept | Numeric setpoint | Use one continuous task viewport on overflowing roots, task before rail metadata, stable external exits. Keep Off easy to find and preserve the exact draft label on return. | Prevents clipping and keeps all controls accessible without shrinking targets. Proposal 6: empty_state · revise | unavailable-reason | Use two mutually exclusive small empty_state instances with short bound titles and literal Available tools or Machine configuration actions pushing extensions.yaml or discovery.yaml respectively. Preserve the heater-specific title, shell exits and the profile-error distinction, falling back to the existing measured buttons if necessary. | The existing reasons are meaningful; automatic bypass would remove them. empty_state's action caption is literal and its button has a 44 px minimum plus wide component padding. Checks/uncertainties: Compare indexed and default hotend/bed data using deliberately different synthetic measurements and targets. Check cyclic remapping, inactive hotend, empty IDs, unknown units, independent stale ages, exact zero and precision beyond one decimal. | Verify set_output values 0/170/190/200/210/220 for hotend and 0/40/50/60/80/100 for bed in Celsius, correct output ID and existing independent pending guards. Confirm authorized Off remains reachable. | Test held drafts, Back, touch swipes versus preset activation, encoder/two-button traversal and restored focus. Inspect fitted reading heights on native and Wasm with actual fonts. | No indexed-device or bed render, verified slot-capture mechanism or controller-specific temperature limits are supplied. Historical segmented presets and bottom sheets would incorrectly suggest draft selection or obstruct the already clear grid.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/heater-presets.yaml 12 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/heater-presets.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/heater-presets.yaml 11 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/heater-presets.yaml 15 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/heater-presets.yaml 8 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-34
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-34). Historic evidence; reconcile actual current revision before acting.

Heater presets: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Heater presets: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../docs/research/screen-reviews/universal-large/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

# Heater presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `40342db5cf2c7307c84f18f4617ab24b1e6db3e7c76d8c543924ec10357a683d`). This alias opens the Hotend page. The title, numeric editor link and mapping warning are readable. The mapping value and presets need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The mapping and limits advisory, named Hotend output, Off and five temperatures fit. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `e8c801878bd639a138a40d3aa613e4f0802b5084f5c8e5aeb9135e94abffee97`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c14c5fce6349b91fafc5b0d10cc0185b0494e18932c1d9d8c6a6c34f7552f815` for universal-large. The mapping requirement, Numeric setpoint and Hotend mapping fit. Further controls begin below the scroll edge. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `7b2039575f553ff0e43ef5d25cb51e0f61f4472d7ac029a5bba58f79161fd01c`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
