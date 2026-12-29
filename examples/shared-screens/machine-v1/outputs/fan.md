# Cooling fan — screen design history

**Source:** [fan.yaml](fan.yaml) · ID `machine-v1-outputs-fan` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9ea774f6a67be60626bb73208a92fd44ea95cf7ed5e17725e36032568f988ef9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the cooling fan output on the real machine, with delivery feedback.

- Root kind: `container`.
- Component/node kinds in current source: `container` (90), `text` (90), `button` (80), `navigate` (36), `machine_request` (30), `set_output` (30), `back` (14), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Cooling fan`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Numeric setpoint`, `Reported cooling`, `Output control not permitted`, `Off`, `25 %`, `50 %`, `75 %`, `100 %`, `Output mapping`, `Both uncertain`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 13 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 0}`; `{"max_width": 319, "priority": 10, "when": "machine.interface_profile.fan == true"}`; `{"max_height": 159, "priority": 20, "when": "machine.interface_profile.fan == true"}`; `{"when": "machine.interface_profile.fan == true", "priority": 1}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!((machine.interface_profile.fan == true) ?? false)"}`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!((machine.interface_profile.fan == true) ?? false)"}`; `{"shape": "round", "max_width": 479, "min_height": 320, "max_height": 479, "priority": 37, "when": "!((machine.interface_profile.fan == true) ?? false)"}`; `{"max_width": 319, "priority": 40, "when": "machine.interface_profile.fan == true", "shape": "round", "min_height": 160, "max_height": 319}`; `{"max_width": 479, "priority": 41, "when": "machine.interface_profile.fan == true", "shape": "round", "min_height": 320, "max_height": 479}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "machine.interface_profile.fan == true"}`.

Authored navigation examples:
- Marlin: Info screen > [Tune] Tune job > [Fan] Cooling fan
- Prusa: Home > [Control] Control > [Fan] Cooling fan
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job > [Fan] Cooling fan

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `output-setpoint.yaml`.

Direct incoming source references (21, not a reachability claim): [fans.md](../../../interface-sets/cnc/fans.md), [peripherals.md](../../../interface-sets/cnc/peripherals.md), [fans.md](../../../interface-sets/laser/fans.md), [peripherals.md](../../../interface-sets/laser/peripherals.md), [tune.md](../../../interface-sets/laser/tune.md), [fans.md](../../../interface-sets/lathe/fans.md), [peripherals.md](../../../interface-sets/lathe/peripherals.md), [fans.md](../../../interface-sets/marlin/fans.md), [fans.md](../../../interface-sets/plotter/fans.md), [peripherals.md](../../../interface-sets/plotter/peripherals.md), [fans.md](../../../interface-sets/printer/fans.md), [control.md](../../../interface-sets/prusa/control.md), [fans.md](../../../interface-sets/prusa/fans.md), [fans.md](../../../interface-sets/smoothie-glcd/fans.md), [fans.md](../../../interface-sets/universal/fans.md), [peripherals.md](../../../interface-sets/universal/peripherals.md), [tune.md](../../../interface-sets/universal/tune.md), [peripherals.md](../common/peripherals.md). Additional callers use the same source route.

Shared body for 9 explicit aliases: [cnc/fan.yaml](../../../interface-sets/cnc/fan.md), [laser/fan.yaml](../../../interface-sets/laser/fan.md), [lathe/fan.yaml](../../../interface-sets/lathe/fan.md), [marlin/fan.yaml](../../../interface-sets/marlin/fan.md), [plotter/fan.yaml](../../../interface-sets/plotter/fan.md), [printer/fan.yaml](../../../interface-sets/printer/fan.md), [prusa/fan.yaml](../../../interface-sets/prusa/fan.md), [smoothie-glcd/fan.yaml](../../../interface-sets/smoothie-glcd/fan.md), [universal/fan.yaml](../../../interface-sets/universal/fan.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+6125/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+101/−80).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+22/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+329/−216).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/outputs/fan.yaml:1304: concat("Edit draft · ", text(session.operator_fan_value), " /
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button fan_name 'Fan' [heigh=48 grow=1 basis=0] B:$item.label V:machine.interface_profile.fan == true ['shared/machine-v1/outputs/fan.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b7/examples/interface-sets/marlin/fan.yaml -> shared/machine-v1/outputs/fan.yaml [{'shape': 'rect', 'min_width': 400, 'min_height': 180, 'max_height': 240}, {'max_width': 319, 'when': 'machine.interface_profile.fan == true'}, {'max_height': 159, 'when': 'machine.interface_profile.fan == true'}, {'when': 'machine.interface_profile.fan == true'}, {'max_width': 319}, {'max_height': 159}, {'shape': 'round', 'max_wi
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b7/examples/interface-sets/marlin/fan.yaml -> shared/machine-v1/outputs/fan.yaml [{'shape': 'rect', 'min_width': 400, 'min_height': 180, 'max_height': 240}, {'max_width': 319, 'when': 'machine.interface_profile.fan == true'}, {'max_height': 159, 'when':

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 61. The simulated slot-0 views report 0% while Off and all four presets appear disabled. Zero is a real observation, not evidence of permission, and Numeric setpoint is navigation. At 800×480 the editor link is much taller than the presets and a large band is unused. At 360 the lone full-width 100% looks disproportionately important. The 256×144 row is shallow; the 640×172 rail works but leaves little space for delivery. No rendered mapping identifies the fan. Unlike a slider or segmented picker these are immediate, independently gated requests. Proposal 1: key_value · revise | Output mapping | Expose the resolved ID using key_value with a fixed Output label and bindings.value, wrapping text for long IDs. Preserve the slot-0-only fallback, distinguish empty/missing mappings, and capture and compare session_id, connection_epoch and resolved ID consistently. On change require review, not silent recapture. Confirm the numeric editor resolves the identical profile output before offering it. | The captured fan_context currently contains session_id and resolved ID only. The title's slot-1 test misses sparse configurations, and the exact editor takes output:fan, not a slot. Proposal 2: meter · revise | Reported cooling | Use a horizontal accent meter, min:0, max:100, show_value:true, unit:%, no thresholds, only under a null-safe known PWM 0–255 predicate for the resolved output. Bind the rounded conversion; use a mutually exclusive textual fallback for stale, invalid, wrong unit or no reading. Prefer plain text at 144p if necessary. | meter has no neutral tone and the bound-value expansion does not dynamically substitute its unset branch on null. A percentage represents PWM command level, not measured fan speed. Proposal 3: label · revise | locked-set-output | Keep report validity local to the readout. Derive control reasons from mapping, PWM unit, capability and captured context, with separate Set and Off pending states. Report denial only when established. Preserve both delivery channels and avoid one message masking the other. | Stale or absent feedback is not one of the supplied command interlocks. Inability to observe and inability to request can coexist. Proposal 4: panel · revise | Numeric setpoint | Use the proposed plain panel and stronger button boundaries, but retain the existing slot/profile guard and require matching resolved output identity. Keep session.operator_fan_value zero distinct from unset and preserve the original output-setpoint.yaml push. | The exact route cannot safely represent a slot-0 mapping different from the profile fan. Proposal 5: stack · accept | Off | Use equal growing preset buttons with visible gaps. On round place Off separately and distribute the four numeric presets in two equal pairs; retain five peers in one row where they fit. Preserve each typed PWM value and its own pending guard. | Removes misleading emphasis on 100% without merging Off into the setpoint gate. Proposal 6: alert · accept | output_delivery_guidance | Render nonclosable small warning/error alerts for uncertain or not-sent results, naming Set and Off separately when different. Retain both outcomes and guidance to check readings; do not auto-retry. | Unconfirmed delivery remains visible instead of disappearing in a toast. Proposal 7: empty_state · revise | unavailable-reason | Use separate mutually exclusive small instances with fixed action_text and events.action pushes to discovery or extensions. Retain the existing profile error versus other state logic and compact fallback labels where required. | empty_state.action_text is decode-time only, with no conditional action slot. Checks/uncertainties: Exercise slots 0–31 across nine hosts with zero, sparse, multiple and remapped fans. Check PWM 0/64/128/191/255 and invalid feedback; capture one eligible set_output with that ID and pwm only. | Test independent pending locks, combined and mixed outcomes, accepted without readback, uncertain delivery, interrupted sessions and no replay. Verify fallback and exact-entry returns. | Measure 360 2+2 presets, 144p overflow and full fan names; check touch, encoder, keyboard and button access to Off and fixed exits. | The images do not establish why controls are disabled, whether a slot equals its profile mapping, or how delivery is correlated across remaps. No other slot is rendered.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/fan.yaml: 3.49-inch bar, landscape cnc/fan.yaml 6 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/fan.yaml: 3.49-inch bar, landscape laser/fan.yaml 6 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/fan.yaml: 3.49-inch bar, landscape lathe/fan.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/fan.yaml: 3.49-inch bar, landscape marlin/fan.yaml 6 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/fan.yaml: 3.49-inch bar, landscape plotter/fan.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: 3.49-inch bar, landscape printer/fan.yaml 6 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/fan.yaml: 3.49-inch bar, landscape prusa/fan.yaml 6 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/fan.yaml: 3.49-inch bar, landscape smoothie-glcd/fan.yaml 6 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/fan.yaml: 3.49-inch bar, landscape universal/fan.yaml 7 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/fan.yaml: 2.41-inch cnc/fan.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/fan.yaml: 2.41-inch laser/fan.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/fan.yaml: 2.41-inch lathe/fan.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/fan.yaml: 2.41-inch marlin/fan.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/fan.yaml: 2.41-inch plotter/fan.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: 2.41-inch printer/fan.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/fan.yaml: 2.41-inch prusa/fan.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/fan.yaml: 2.41-inch smoothie-glcd/fan.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/fan.yaml: 2.41-inch universal/fan.yaml 8 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/fan.yaml: 1.85-inch round cnc/fan.yaml 8 6.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/fan.yaml: 1.85-inch round laser/fan.yaml 8 6.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/fan.yaml: 1.85-inch round lathe/fan.yaml 3 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/fan.yaml: 1.85-inch round marlin/fan.yaml 8 6.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/fan.yaml: 1.85-inch round plotter/fan.yaml 3 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: 1.85-inch round printer/fan.yaml 8 6.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/fan.yaml: 1.85-inch round prusa/fan.yaml 8 6.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/fan.yaml: 1.85-inch round smoothie-glcd/fan.yaml 8 6.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/fan.yaml: 1.85-inch round universal/fan.yaml 10 6.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/fan.yaml: 3.49-inch bar, portrait cnc/fan.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/fan.yaml: 3.49-inch bar, portrait laser/fan.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/fan.yaml: 3.49-inch bar, portrait lathe/fan.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/fan.yaml: 3.49-inch bar, portrait marlin/fan.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/fan.yaml: 3.49-inch bar, portrait plotter/fan.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: 3.49-inch bar, portrait printer/fan.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/fan.yaml: 3.49-inch bar, portrait prusa/fan.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/fan.yaml: 3.49-inch bar, portrait smoothie-glcd/fan.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/fan.yaml: 3.49-inch bar, portrait universal/fan.yaml 8 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/fan.yaml: 5-inch cnc/fan.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/fan.yaml: 5-inch laser/fan.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/fan.yaml: 5-inch lathe/fan.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/fan.yaml: 5-inch marlin/fan.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/fan.yaml: 5-inch plotter/fan.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: 5-inch printer/fan.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/fan.yaml: 5-inch prusa/fan.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/fan.yaml: 5-inch smoothie-glcd/fan.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/fan.yaml: 5-inch universal/fan.yaml 8 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #fan-0-12
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#fan-0-12). Historic evidence; reconcile actual current revision before acting.

Make reported cooling the anchor of the preset bank: Now fully in view — Off, 25 %, 50 %, 75 % The immediate decision is whether to change the reported fan percentage, with Back and Stop always available. Emphasize the live percentage over output mapping, give narrow portrait presets equal full-width rows, and compress the short displays' readouts so the final preset and mapping have room. On round displays, use a compact horizontal reading and larger preset targets. On the large split panel, balance setpoint and presets, center the machine state and put progress beside its percentage label. Preserve disabled controls, scrolling, focus and navigation. Unpictured fallback and compact round variants remain unverified. Missing fan symbols on some narrow and round roots need source changes. Check populated devices, observation refresh, valid preset limits, alarm states and companion navigation frames separately. Review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #fan-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#fan-0-3). Historic evidence; reconcile actual current revision before acting.

Make reported cooling the anchor of the preset bank: Now fully in view — 100 %, Output mapping, fan The immediate decision is whether to change the reported fan percentage, with Back and Stop always available. Emphasize the live percentage over output mapping, give narrow portrait presets equal full-width rows, and compress the short displays' readouts so the final preset and mapping have room. On round displays, use a compact horizontal reading and larger preset targets. On the large split panel, balance setpoint and presets, center the machine state and put progress beside its percentage label. Preserve disabled controls, scrolling, focus and navigation. Unpictured fallback and compact round variants remain unverified. Missing fan symbols on some narrow and round roots need source changes. Check populated devices, observation refresh, valid preset limits, alarm states and companion navigation frames separately. Review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #fan-0-11
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#fan-0-11). Historic evidence; reconcile actual current revision before acting.

Make reported cooling the anchor of the preset bank: Off · 51 × 28 → 51 × 38 px The immediate decision is whether to change the reported fan percentage, with Back and Stop always available. Emphasize the live percentage over output mapping, give narrow portrait presets equal full-width rows, and compress the short displays' readouts so the final preset and mapping have room. On round displays, use a compact horizontal reading and larger preset targets. On the large split panel, balance setpoint and presets, center the machine state and put progress beside its percentage label. Preserve disabled controls, scrolling, focus and navigation. Unpictured fallback and compact round variants remain unverified. Missing fan symbols on some narrow and round roots need source changes. Check populated devices, observation refresh, valid preset limits, alarm states and companion navigation frames separately. Review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #fan-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#fan-0-2). Historic evidence; reconcile actual current revision before acting.

Make reported cooling the anchor of the preset bank: Off · 51 × 28 → 166 × 46 px The immediate decision is whether to change the reported fan percentage, with Back and Stop always available. Emphasize the live percentage over output mapping, give narrow portrait presets equal full-width rows, and compress the short displays' readouts so the final preset and mapping have room. On round displays, use a compact horizontal reading and larger preset targets. On the large split panel, balance setpoint and presets, center the machine state and put progress beside its percentage label. Preserve disabled controls, scrolling, focus and navigation. Unpictured fallback and compact round variants remain unverified. Missing fan symbols on some narrow and round roots need source changes. Check populated devices, observation refresh, valid preset limits, alarm states and companion navigation frames separately. Review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — iris-ui-proposal-comparisons-2026-12-24.html #printer-fan-context
Source: [iris-ui-proposal-comparisons-2026-12-24.html](../../../../docs/research/iris-ui-proposal-comparisons-2026-12-24.html#printer-fan-context). Historic evidence; reconcile actual current revision before acting.

3. Unavailable fan presets: printer · 480×800 · shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Real alert explains that presets are unavailable until the fan is identified. Existing numeric-setpoint and disabled preset row remain. Next validation: Useful but small low-contrast banner; verify actual eligibility predicate and accessibility at smaller sizes. Baseline SHA256 9ea774f6a67be60626bb73208a92fd44ea95cf7ed5e17725e36032568f988ef9 Draft SHA256 507fcd79b8bd28a2602fd4548086099f17baf41a6b0f9584404e34dde000286a Renderer SHA256 018c1d37a5eba95830d3eaf54481733c696dd77022a9b0d3978e664d14bfdabf

### Historical comparison or proposal — screen-layout-trials.html #trial2
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial2). Historic evidence; reconcile actual current revision before acting.

Cooling fan: My assessment No visual choice to make at the main size. The smaller panel still cuts off the output mapping. Changing the spacing inside that group deserves a separate trial. Local filter No passing alternative

### Historical comparison or proposal — screen-layout-trials.html #trial2
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial2). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/fan.yaml: Cooling fan: My assessment No visual choice to make at the main size. The smaller panel still cuts off the output mapping. Changing the spacing inside that group deserves a separate trial. Local filter No passing alternative

### Historical comparison or proposal — shift-notes.html #iris-screen-0c8aaafb76d7f1290c736780
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-screen-0c8aaafb76d7f1290c736780). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: Fan presets look disabled without an explanation: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 · material-dark Observed: 480 portrait shows Numeric setpoint, reported cooling 0%, a row of very muted Off/25/50/75/100 controls, and extensive empty space. The image alone does not prove hit targets are disabled or why. Recommendation: Add a source-backed local eligibility reason if action unsupported; keep the reported value adjacent to numeric and preset controls. Reproduce supported, missing capability and job-state variants and inspect actual enabled state. Component: alert · draft render requested. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-screen-0c8aaafb76d7f1290c736780
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-screen-0c8aaafb76d7f1290c736780). Historic evidence; reconcile actual current revision before acting.

Fan presets look disabled without an explanation: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 · material-dark Observed: 480 portrait shows Numeric setpoint, reported cooling 0%, a row of very muted Off/25/50/75/100 controls, and extensive empty space. The image alone does not prove hit targets are disabled or why. Recommendation: Add a source-backed local eligibility reason if action unsupported; keep the reported value adjacent to numeric and preset controls. Reproduce supported, missing capability and job-state variants and inspect actual enabled state. Component: alert · draft render requested. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-0c8aaafb76d7f1290c736780
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-0c8aaafb76d7f1290c736780). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: Muted fan presets reproduced: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Observed: Numeric setpoint and actual reading are visible, five presets remain muted, with no reason given. Recommendation: Render a local eligibility reason using existing context condition. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-0c8aaafb76d7f1290c736780
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-0c8aaafb76d7f1290c736780). Historic evidence; reconcile actual current revision before acting.

Muted fan presets reproduced: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Observed: Numeric setpoint and actual reading are visible, five presets remain muted, with no reason given. Recommendation: Render a local eligibility reason using existing context condition. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

printer-fan-context-draft — comparison unavailable: Native renderer rejected draft YAML. The original screen is retained above; no draft image or successful improvement exists.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-6067e8666dfb7ef3be8f1efb
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-6067e8666dfb7ef3be8f1efb). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: Tiny fan presets remain visually disabled with blank context: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Observed: All five percentages fit and 0% reported, but muted controls and empty body offer no explanation for unavailable actions. Recommendation: Add concise eligibility message for the same existing predicate, then inspect whether tiny size retains setpoint and current value. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-6067e8666dfb7ef3be8f1efb
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-6067e8666dfb7ef3be8f1efb). Historic evidence; reconcile actual current revision before acting.

Tiny fan presets remain visually disabled with blank context: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Observed: All five percentages fit and 0% reported, but muted controls and empty body offer no explanation for unavailable actions. Recommendation: Add concise eligibility message for the same existing predicate, then inspect whether tiny size retains setpoint and current value. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-0c8aaafb76d7f1290c736780
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-0c8aaafb76d7f1290c736780). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: Cooling fan baseline reproduced: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Observed: Exact R5 PNG: reported cooling 0%, muted presets, numeric setpoint visible. Recommendation: Repair candidate alert ID and verify that it explains the absent fan context without implying a failure. Component candidate: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-0c8aaafb76d7f1290c736780
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-0c8aaafb76d7f1290c736780). Historic evidence; reconcile actual current revision before acting.

Cooling fan baseline reproduced: fan.yaml → shared/machine-v1/outputs/fan.yaml · synthetic-connected-idle-v1 Observed: Exact R5 PNG: reported cooling 0%, muted presets, numeric setpoint visible. Recommendation: Repair candidate alert ID and verify that it explains the absent fan context without implying a failure. Component candidate: alert. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../../docs/research/screen-reviews/cnc/fan.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/fan.yaml: # CNC Fan Reviewed the default-theme initial browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG, with round and landscape in scaled previews. Exact scene hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). The cooling warning and mapping fit on round. Compact clips the first preset at the marker. Landscape shows the full set of presets with no footer overlap. See [shared findings](../shared-causes.md) for the round header and scroll marker. Other themes, scrolled, focused and native states remain open where applicable. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `16ef0a8b5007561ba673115ba4870381dd283697a996a311f1df32dba4f75e98`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../../docs/research/screen-reviews/laser/fan.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/fan.yaml: # Laser fan ## Browser initial 256×144 Numeric setpoint, the output-mapping caution and the fan mapping fit. Presets continue below the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `0967172ec1a144b5899fad03f80f608e9f575c96a9a54a57a815c1c872b265f9`. Historical 720p browser replay JPEG SHA-256 `17f17ca0fda59c1ebbc896a6aee53e6b2f7eea03098e48cac185aad4fd3a7107` for laser. The initial viewport is byte-identical to the frame documented in the [marlin fan review](../marlin/fan.md). Interaction is tracked separately. Historical round Laser browser replay JPEG SHA-256 `b491ff7bf76e806323bdc6abd9b7542b0a80220306bdedb7b1ea21e2571beaf6`. The numeric setpoint route and mapping warning fit. The mapping card starts above the footer. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `66f71345316cffe9aff67a219f83fcc7d2433831d4920e4928de3607f6989797`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../../docs/research/screen-reviews/lathe/fan.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/fan.yaml: # Lathe fan ## Browser initial 256×144 Numeric setpoint, the output-mapping caution and the fan mapping fit. Presets continue below the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `2bcafec563250643b13ff3dee7bcd93c579db8a3b437c1b7396f1910a95ed291`. Historical round Lathe browser replay JPEG SHA-256 `382bd570269f8750c233dc9c9d205cfaa88c2b94d053811098e2efba52f060df`. The editor link and mapping warning fit. The mapping card starts near the scroll cue. Historical desktop Lathe browser replay JPEG SHA-256 `f7a746ebe127e8d535a0d5aa9f9caee7789281db2946af6d0468709b0c191135`. The editor link, mapping warning and five output choices fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `3b2d8de7aac17753739b8d658d6c49637e7d1973e9b4505e67aad19917413221`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../../docs/research/screen-reviews/marlin/fan.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/fan.yaml: # Cooling fan Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8780c2c52f7f96f521e21bea6be77d1c775978f55f15d2418f6c20be5c3a56e6`). The full title and numeric editor link fit, and the mapped-output warning is readable above the start of the output card. The percentage actions need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/fan.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `17f17ca0fda59c1ebbc896a6aee53e6b2f7eea03098e48cac185aad4fd3a7107`. ## Historical compact operations review 7 256×144 engine viewport, 384×216 retained image, synthetic fixture. Numeric setpoint, the mapping requirement and the fan mapping fit. Further output content continues below the scroll cue. No control was activated. JPEG SHA-256 `39b717cbeac86c610c83e43d98173db558a5cd01abc3bb148d3502dbef37ba1f`. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `8c2466bba404048989ad9f86bfee666bb58f49cb9caf8ec26672852262ce912a`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../../docs/research/screen-reviews/plotter/fan.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/fan.yaml: # Cooling fan Historical round browser first frame at 360×360 with the synthetic profile (JPEG `10835ea07b45be7a7a72d7fd32a738c43819fc631e5cb7f9285836b63ec6786b`). The full title and numeric editor link fit, and the mapped-output warning is readable above the start of the output card. The percentage actions need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/fan.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `17f17ca0fda59c1ebbc896a6aee53e6b2f7eea03098e48cac185aad4fd3a7107`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `87a69952349d0d593f7e74161896089cf347ab49bc8e24b27b64b4d9c38857a4` for plotter. The mapping requirement, Numeric setpoint and fan mapping fit. Further controls start below the scroll cue. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `93aec78fdab4d9958f2224cfa978e46b321a8f3f65791cb3d6360ff35879ce8b`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../../docs/research/screen-reviews/printer/fan.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/fan.yaml: # Fan Source is `examples/interface-sets/printer/fan.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `b883f97941204f60e2a3811f7f93ac1aeab096076d4ecc74ab2a0c55086e46fe`). The Numeric setpoint link and mapping caution fit. The mapping value reaches the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `e174b456f43e9690b79d26314978e362e6fd16bd4e3cf62c01c3462bba229231`. The editor link, mapping warning and fan mapping fit. Historical desktop Printer browser replay JPEG SHA-256 `74ede5e4f3181ee888c158716a3102bc6e8203b51d59ca7c96d59516fae69070`. The editor link, mapping guidance and all five output choices fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `77264ed9ae36d44da5b00b6d3f167fd4b838d8af2ab97fbf0a3f5e230bd7c778`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../../docs/research/screen-reviews/prusa/fan.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/fan.yaml: # Cooling fan Historical round browser first frame at 360×360 with the synthetic profile (JPEG `10835ea07b45be7a7a72d7fd32a738c43819fc631e5cb7f9285836b63ec6786b`). The full title and numeric editor link fit, and the mapped-output warning is readable above the start of the output card. The percentage actions need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/fan.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `17f17ca0fda59c1ebbc896a6aee53e6b2f7eea03098e48cac185aad4fd3a7107`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `1b0a948054ee88dbaad580a3846461085dd4b93bcb61c28d4bffbe9e6904a29f` for prusa. The mapping requirement, Numeric setpoint and fan mapping fit. Further controls start below the scroll cue. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `460e75f7e542aab2591e045f097bc747e61984cc28d51983b56ba3b75817a2fa`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../../docs/research/screen-reviews/smoothie-glcd/fan.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/fan.yaml: # Cooling fan Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ca605da68fecef058a863d40a0e708eb1461514e83a230898173526c73c26115`). The full title and numeric editor link fit, and the mapped-output warning is readable above the start of the output card. The percentage actions need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The configured fan mapping, safety guidance and five presets fit. No preset was exercised. No control was activated. JPEG SHA-256 `17f17ca0fda59c1ebbc896a6aee53e6b2f7eea03098e48cac185aad4fd3a7107`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c93f0c39594d7267830655e3ccdef8cf8a5d4019d77c5549a148bb55d2aef37a` for smoothie-glcd. The mapping requirement, Numeric setpoint and fan mapping fit. Further controls start below the scroll cue. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `7dbe329441f8550ea329228bd5ec94da335e95681fa634c7d7220c84011b30eb`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../../../docs/research/screen-reviews/universal/fan.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/fan.yaml: # Fan Source is `examples/interface-sets/universal/fan.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `47e83e09de194d3d92005d8c884bf5879b864f01a430f8c225ea5a02b31b7074`). The Numeric setpoint link and mapping caution fit. The mapping value reaches the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `abdbb49a52d49ee3d429dd96496a0079cb808515a236c2c08fe75f7e76c5719f`. Editor link, mapping warning and fan mapping fit. Historical desktop Universal browser replay JPEG SHA-256 `3b6cf0ef3c7a5afca5de9e959dd31af3e703be0a990009df9e21c744364cacaa`. All fan presets and the mapping notice fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `60ad0010a1997eddd2ec43effb4d54d830ea26b2d469ef14eb376630aa1e40f1`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-24 · Iris R10 paired navigation evidence

Candidate only, not implemented. The extra explanation is legible at enlarged preview, small at actual panel scale. Numeric setpoint opens and Back returns; all preset controls remain unavailable in this fixture. No output adjustment was performed. Actual same-fixture before/after screen and paired raw browser recordings: [comparison report](../../../../docs/research/iris-ui-proposal-comparisons-2026-12-24.html#printer-fan-context). One geometry, additional sizes and eligibility cases pending. NI-Build receipt 237b581121484fcca12c7028c1214b64.

### 2026-12-25 · R25 R25-S6 actual operator navigation
Synthetic read-only browser preview printer, small-panel; staged YAML SHA-256 9ea774f6a67be60626bb73208a92fd44ea95cf7ed5e17725e36032568f988ef9. R25-S6-F3: Cooling fan reached; reported cooling Unknown, permission warning, muted presets.; R25-S6-F4: Blocked screenshot proves actual screen; title Cooling fan rather than Fan.. See docs/research/shift-notes.html#ref-R25-S6, exact trace and actual capture. No production change or physical qualification.

- 2026-12-25 R25-S6-R1: corrected read-only test title (actual Cooling fan). Actual Prusa home → Control → fan → Back → Home, unknown cooling, output permission denied, five presets confirmed disabled; 15 allowed telemetry requests, no unexpected wire. 10.512s browser elapsed. Original failed assertion retained; no source layout or machine change. [Review proof](file:///home/arthur/dev/smoothieware/smoothie-control/docs/research/shift-notes.html#ref-R25-S6-R1).
