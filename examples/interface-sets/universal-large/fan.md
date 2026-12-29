# Cooling fan — screen design history

**Source:** [fan.yaml](fan.yaml) · ID `universal-large-fan` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `727a3913db8c734c6669f4dd3293552b2545e20cc8bc0a9460e44ada7ac76f3d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the cooling fan output on the real machine, with delivery feedback.

- Root kind: `container`.
- Component/node kinds in current source: `container` (27), `text` (26), `button` (20), `navigate` (11), `machine_request` (10), `set_output` (10), `menu_link` (4), `back` (3), `icon` (3), `divider` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Cooling fan`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Numeric setpoint`, `Reported cooling`, `Output control not permitted`, `Off`, `25 %`, `50 %`, `75 %`, `100 %`, `Output mapping`, `State`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5, "when": "machine.interface_profile.fan == true"}`; `{"when": "machine.interface_profile.fan == true", "priority": 1}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Tune] Tune job > [Fan] Cooling fan
- Universal workspace > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Cooling fan] Cooling fan
- Universal workspace > [Job] Job > [Tune] Tune job > [Fans] Fans > [Fan] Cooling fan

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `output-setpoint.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`.

Direct incoming source references (4, not a reachability claim): [fans.md](fans.md), [observation-center.md](observation-center.md), [peripherals.md](peripherals.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2017/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+172/−44).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3885/−2142).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1612/−3870).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1/−1).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+62/−35).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+2/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+133/−61).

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

Catalogue case 305. The simulated slot-0 view shows 0% reported cooling, an active-looking Numeric setpoint route and five grey preset actions without a visible immediate reason. The 800×480 task pane has substantial unused space, but at 360 the 100% row is partly obscured below four narrow peers. At 640×172 only Numeric setpoint is initially readable, while 256×144 shows generic workspace facts. The existing header identifies a second fan by testing slot 1, which misses sparse configurations. The request mapping and actual observation must refer to the same output. Proposal 1: meter · accept | Reported cooling, n12 | Use a horizontal meter with show_value true, unit %, range 0–100 and the same rounded PWM conversion only for a known, nonnull, in-range 0–255 pwm observation for the resolved output. Otherwise replace the meter with Stale, No reading or an explicit mapping/unit reason. Do not add warning thresholds or infer fan RPM. | Makes applied output visually distinct from the editable draft and preserves an exact zero without implying progress. Proposal 2: alert · revise | locked-set-output, n21, n22 | Expose the resolved slot and output before the actions even when slot 1 is absent. Preserve slot-0-only profile fallback, mapping, PWM unit, capability and delivery gates. Add captured epoch to the context at a verified lifecycle point, require matching session/epoch/ID on dispatch, and invalidate changed context for new review. Use nonclosable alerts only for substantiated blockers, not inferred host denial. | fan_context currently captures session ID and output ID, not connection_epoch; host-denial telemetry and a validated context-invalidation lifecycle are not shown. Proposal 3: empty_state · revise | unavailable-reason, Available tools, Machine configuration | Use two mutually exclusive small empty states with bound short titles: configuration error with Machine configuration pushing discovery.yaml; other unavailable conditions with Available tools pushing extensions.yaml. Retain Cooling fan and exits. Preserve existing buttons if their expanded replacements lose hit size or icon clarity. | empty_state has a literal action_text and one action event, not a dynamically bound action caption. Proposal 4: stack · accept | n9, Off, n15–n18 | Group observed level and existing exact draft link above separate preset buttons. Use equal growing peers and consistent gaps; keep Off visually distinct from nonzero commands. On round layouts use two balanced rows rather than four plus a clipped full-width 100%. Preserve slot-0-only output-setpoint.yaml argument output=fan and valid draft label. | All five commands become easier to find without conflating draft editing and immediate actuation. Proposal 5: label · revise | n6, n7 | Preserve n6 and n7 as independent wrapping status lines adjacent to presets; use label only where its 120-character limit fits. Keep sending, accepted, not sent and unconfirmed separate. Do not disable authorized zero merely because a nonzero request is pending or assign an old outcome to a new mapping. | Two delivery channels are documented but serialization, captured target and response correlation are not. Proposal 6: scroll_area · revise | Numeric setpoint, Off, 100 %, Output mapping | Keep the complete wide group together. On constrained roots use one labeled vertical viewport with nonshrinking groups and a clear final-row inset, avoiding a gradient over 100%. Keep shell exits external. | One scrolling body is appropriate only where content overflows. Checks/uncertainties: Check slots 0–31, sparse/reordered mappings, missing fan, PWM 0/64/128/191/255, null, stale, incompatible units and invalid ranges. | Inspect one set_output per eligible action with the exact output ID and PWM value; no request from scrolling, numeric navigation, draft edits or reconnect. | Exercise opposing pending streams, late replies, denial, two-button/encoder focus and draft restoration after output-setpoint.yaml with output=fan. | No nondefault slot, populated delivery, remap or eligibility-boundary view is supplied. Meter represents reported PWM percentage, not measured rotation or proven physical cooling.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/fan.yaml 10 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/fan.yaml 8 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/fan.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/fan.yaml 14 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/fan.yaml 13 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-50
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-50). Historic evidence; reconcile actual current revision before acting.

Cooling fan: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #fan-2-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#fan-2-2). Historic evidence; reconcile actual current revision before acting.

Make reported cooling the anchor of the preset bank: Now fully in view — Settings, Settings · Fixed workspace rail The immediate decision is whether to change the reported fan percentage, with Back and Stop always available. Emphasize the live percentage over output mapping, give narrow portrait presets equal full-width rows, and compress the short displays' readouts so the final preset and mapping have room. On round displays, use a compact horizontal reading and larger preset targets. On the large split panel, balance setpoint and presets, center the machine state and put progress beside its percentage label. Preserve disabled controls, scrolling, focus and navigation. Unpictured fallback and compact round variants remain unverified. Missing fan symbols on some narrow and round roots need source changes. Check populated devices, observation refresh, valid preset limits, alarm states and companion navigation frames separately. Review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Cooling fan: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../docs/research/screen-reviews/universal-large/fan.md). Historic evidence; reconcile actual current revision before acting.

# Cooling fan Historical round browser first frame at 360×360 with the synthetic profile (JPEG `18c4f006d102c6ccd61a4195876c69f90523582ae66c12989a0381832e897057`). The full title and numeric editor link fit, and the mapped-output warning is readable above the start of the output card. The percentage actions need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The mapping advisory, named fan mapping, Off and four percentage values fit clearly. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `7e17c47b94369305eedacac7be0df09ae755965a3d55eed7c0a76cb5e8962983`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `a5ef5aec9cb010f7a37149f0ce2de0b1672bfc255c2659f242f0c9ff68b50824` for universal-large. The mapping requirement, Numeric setpoint and fan mapping fit. Further controls start below the scroll cue. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `0caa28e80d474bf0faa980c3b641203acd82638a5ccbbbc8619b82382fdd67da`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
