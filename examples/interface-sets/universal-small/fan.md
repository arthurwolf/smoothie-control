# Cooling fan — screen design history

**Source:** [fan.yaml](fan.yaml) · ID `universal-small-fan` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `37e4f895ebfd9a4ed1757905c4e96d4439e58f758df81ffeb35783ffa4889cae` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the cooling fan output on the real machine, with delivery feedback.

- Root kind: `container`.
- Component/node kinds in current source: `container` (90), `text` (86), `button` (80), `navigate` (36), `machine_request` (30), `set_output` (30), `back` (14), `icon` (9).
- Current visible labels from authored roots (sample, not a render): `Cooling fan`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Numeric setpoint`, `Reported cooling`, `Output control not permitted`, `Off`, `25 %`, `50 %`, `75 %`, `100 %`, `Output mapping`, `Both uncertain`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 13 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 0}`; `{"priority": 10, "when": "machine.interface_profile.fan == true", "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10, "when": "machine.interface_profile.fan == true"}`; `{"max_height": 159, "priority": 20, "when": "machine.interface_profile.fan == true"}`; `{"when": "machine.interface_profile.fan == true", "priority": 1}`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!((machine.interface_profile.fan == true) ?? false)"}`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!((machine.interface_profile.fan == true) ?? false)"}`; `{"max_width": 319, "priority": 40, "when": "machine.interface_profile.fan == true", "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42, "when": "machine.interface_profile.fan == true"}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Tune] Tune job > [Fan] Cooling fan
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Cooling fan] Cooling fan
- Machine dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Cooling fan] Cooling fan

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `output-setpoint.yaml`.

Direct incoming source references (4, not a reachability claim): [fans.md](fans.md), [observation-center.md](observation-center.md), [peripherals.md](peripherals.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1449/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+129/−33).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4449/−747).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+44/−202).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+96/−74).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+24/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1206/−257).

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

Catalogue case 394. The 800×480 Cooling fan fixture shows a 0% report, a very tall Numeric setpoint link and five much smaller disabled presets above a large empty band. On 360, 100% occupies its own full-width row and looks unusually important. Micro and bar fit all five but have compact targets. A known PWM zero is meaningful, not proof of airflow or RPM. This screen has 32 slot arguments and independent Off/setpoint delivery paths. Proposal 1: meter · accept | n11–n12 Reported cooling | Use a horizontal meter labeled Reported output, min 0, max 100, show_value true, unit %. Bind the existing rounded 100×PWM/255 only for known, non-null, valid 0–255 PWM on the resolved output. Otherwise render Stale, No reading or an appropriate mapping/unit reason. Do not infer RPM or airflow. | Gives an at-a-glance actual level while preserving the number and keeping the draft separate. Proposal 2: stack · accept | n9 and n14–n18 | Group reported output, slot-0 Edit draft/Numeric setpoint and preset actions. On 800×480 distribute spare height to a centered preset group rather than a giant helper link. On round use equal 2×2 nonzero presets with a separate equally legible Off target; retain one row on wide and micro only when usable. Give disabled controls visible borders. | Avoids overweighting 100% and improves deliberate preset selection without changing dispatch semantics. Proposal 3: key_value · revise | n21–n22 | Display a validated nonempty resolved output ID when multiple or ambiguous, using inline/stacked key_value up to 80 characters and wrapped text beyond. Permit profile fallback only for documented slot 0. Capture and verify epoch as well as session, slot identity and unit through an established context mechanism. Preserve output fan navigation only when its actual target matches selected slot 0; invalidate mismatches and require fresh review. | The existing fan_context contains session and resolved ID, not epoch. The title's slot-1 test misses sparse inventories. The slot-0-only editor push does not independently establish that the profile's default is the selected slot. Proposal 4: alert · accept | locked-set-output, n6, n7 and output_delivery_guidance | Use a small nonclosable warning for actual blockers and unresolved requests. Preserve distinct Setpoint and Off pending, not-sent, uncertain and accepted evidence, including combined outcomes; never present acknowledgment as applied output. Do not change the independent pending gates without an established host concurrency policy. | Explains disabled controls and prevents conflicting replies being mistaken for actual cooling. Proposal 5: empty_state · revise | unavailable-reason | Use mutually exclusive small empty_state instances or retain the existing individually guarded buttons. Bind the short title to the verified profile/mapping reason, wire events.action to discovery.yaml on error and extensions.yaml otherwise. Keep the full Cooling fan identity, Back and Stop; do not bypass the explanatory fallback. | empty_state.action_text is a literal, not a bindable label. A single dynamically labeled action cannot represent both routes reliably, and an unmapped slot is not necessarily unsupported hardware. Proposal 6: scroll_area · accept | Cooling fan | Allow overflow of mapping and delivery detail in one vertical body between fixed header and exits, keeping the actual level and immediately actionable controls visible where practical. | Accommodates long IDs and dual outcomes without truncating controls. Checks/uncertainties: Use machine-disabled fixtures for slots 0, 1, sparse higher slots and 31. Compare mapping removal, duplicate labels, changed unit, read-only and session/epoch changes against the exact output ID. Verify meter visibility only for valid numeric PWM 0–255 and no invented thresholds. | Trace preset payloads 0, 64, 128, 191 and 255 pwm, including 25/50/75% rounding, and verify the numeric editor remains navigation-only with the correct draft. Test every combination of Set and Off pending/not_sent/uncertain/acknowledged without collapsing conflicting results. | Measure round 2×2 nonzero grouping plus Off, 144p usable targets, dual-outcome overflow, keyboard, joystick, touch, rotary and two-button return and resize. Keep host interlocks and no automatic replay. | Only slot 0 idle-like telemetry is pictured. No epoch capture, concurrency policy, actual editor resolution, feedback correlation or measured rotation speed is demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/fan.yaml 7 13.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/fan.yaml 8 9.3 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/fan.yaml 8 6.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/fan.yaml 8 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/fan.yaml 8 21.0 x 3.8

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../docs/research/screen-reviews/universal-small/fan.md). Historic evidence; reconcile actual current revision before acting.

# Cooling fan Historical round browser first frame at 360×360 with the synthetic profile (JPEG `20474ed18a418040c83fc07d10e7797bc3df793db15c8013cdd267321341bdbb`). The complete heading, caution, mapping name, Off, 25% and 50% fit. The 75% action starts at the lower marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The named fan mapping, full mapping advisory, Off and four percentages fit. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `596bd1d07c69f8e959a3331fb8f1ea59a157ee77f68ff20679aa90a7a05204ef`. ## Historical compact operations review 7 256×144 engine viewport, 384×216 retained image, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/fan.md#historical-compact-operations-review-7). No control was activated. JPEG SHA-256 `39b717cbeac86c610c83e43d98173db558a5cd01abc3bb148d3502dbef37ba1f`. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `179b354d459d3cbc193c914e9ea9372ac010775c31caaea773a78d3b14acd10b`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
