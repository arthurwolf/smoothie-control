# Override adjustment — screen design history

**Source:** [override-adjust.yaml](override-adjust.yaml) · ID `machine-v1-overrides-with-extruder-override-adjust` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `36ce9d1841884ce7a691a5a17ec3de2bf5a784cf07f304a193c575f11c3199e6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Change one running override (feed, flow or laser speed, chosen by parameter) in steps.

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `set_state` (81), `container` (72), `text` (49), `navigate` (42), `icon` (36), `machine_request` (21), `number_input` (21), `set_override` (21), `slider` (18), `back` (14).
- Current visible labels from authored roots (sample, not a render): `Override adjustment`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Now · no reading`, `5%`, `Requested percentage`, `Feed %`, `Flow %`, `Speed %`, `Presets`, `Set request from preset`, `Apply`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed %") : (parameters.override == "flow") ? ("Flow %") : ("Laser %")`, `session.operator_feed_percent ?? 100`, `session.operator_flow_percent ?? 100`, `session.operator_speed_percent ?? 100`, `range_operator_feed_percent`, `range_operator_flow_percent`, `range_operator_speed_percent`, `(parameters.override == "feed") ? ("Set feed %") : (parameters.override == "flow") ? ("Set flow %") : ("Set laser %")`.
- Current variant roots: 13 selector records, including: `{"priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"min_height": 160, "max_height": 240, "priority": 25, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "priority": 1}`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_height": `; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) `.

Authored navigation examples:
- Marlin: Info screen > [Tune] Tune job > [Adjust flow %] Override adjustment
- Marlin: Info screen > [Tune] Tune job > [Presets] Override presets > [Review draft] Override adjustment
- Printer: Printer dashboard > [Job] Job > [Print monitor] Print monitor > [Adjust flow] Override adjustment

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `shared/machine-v1/overrides/with-extruder/override-presets.yaml`.

Direct incoming source references (3, not a reachability claim): [tune-alt.md](../../common/tune-alt.md), [override-overview.md](override-overview.md), [override-presets.md](override-presets.md).

Shared body for 4 explicit aliases: [marlin/override-adjust.yaml](../../../../interface-sets/marlin/override-adjust.md), [printer/override-adjust.yaml](../../../../interface-sets/printer/override-adjust.md), [prusa/override-adjust.yaml](../../../../interface-sets/prusa/override-adjust.md), [smoothie-glcd/override-adjust.yaml](../../../../interface-sets/smoothie-glcd/override-adjust.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+5717/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+29/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+35/−24).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1821/−516).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b7/examples/interface-sets/printer/override-adjust.yaml -> shared/machine-v1/overrides/with-extruder/override-adjust.yaml [{'max_width': 319, 'when': '(parameters.override == "feed") || ((machine.interface_profile.extruder == true) && (parameters.override == "flow")) || ((false) && (parameters.override == "speed"))'}, {'max_height': 159, 'when': '(parameters.override == "feed") || ((machine.interface_profile.extruder == true) && (parameters.override == "flow")) || ((fal
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== printer/override-adjust.yaml -> shared/machine-v1/overrides/with-extruder/override-adjust.yaml [{'max_width': 319, 'when': '(parameters.override == "feed") || ((machine.interface_profile.extruder == true) && (parameters.override == "flow")) || ((false) && (parameters.override == "speed"))'}, {'max_height': 159, 'when': '(parameters.override == "feed") || ((machine.interface_profile.extruder == true) && (parameters.override == "flow")) || ((false) && (parameters.override == "speed"))'}, {'min_height': 160, 'max_height': 240, 'when': '(parameters.override == "feed") || ((machine.interface_
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b8a/examples/interface-sets/printer/override-adjust.yaml -> shared/machine-v1/overrides/with-extruder/override-adjust.yaml [{'max_width': 319, 'when': '(parameters.override == "feed")
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: shared/machine-v1/overrides/with-extruder/override-adjust.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; sed -n 372,425p examples/interface-sets/final_pages.py | cut -c1-260; F=examples/shared-screens/machine-v1/overrides/with-extruder/override-adjust.yaml; grep -n "override-apply\|Apply" -B2 -A28 $F | grep -A14 enabled_when | head -30; sed -n 1325,1350p examples/interface-sets/generate.py | cut -c1-300; sed -n 2380,2395p examples/interface-sets/generate.py | cut -c1-200
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; grep -n "fan_output *=" -B8 -A3 examples/interface-sets/generate.py | cut -c1-300; grep -n "def _fan_words" -A25 examples/interface-sets/final_pages.py | cut -c1-260; grep -n "fan" examples/interface-sets/final_{text,structure}.py | cut -c1-220 | head; F=examples/shared-screens/machine-v1/overrides/with-extruder/override-adjust.yaml; grep -n "override-now-next" -B16 $F | head -30; sed -n 690,745p examples/interface-sets/final_pages.py; cat /media/arthur/tmp/smoothie-control-shift-fixes/final34.state

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 197. Feed % shows Now · no reading and Choose a value while the editable control displays 100 and Apply is disabled. That is a seed, not telemetry or a chosen percentage. At 800×480 the field and actions are very tall; the 360 circle has a useful centered numeric field and stacked signs. The 256×144 root fits without a visible slider, while 640×172 has room for the track but unusually small action captions. Preserve the distinction between exact entry, draft selection and Apply. Proposal 1: key_value · accept | override-now-next | Replace the space-padded concatenation with an inline foreground Reported pair for the selected override, using only known non-null observations, explicit stale or No reading text and the percent unit. Make it prominent above the draft, with a compact inline alternative for 144p. | Prevents the large seed value from being mistaken for actual machine feedback. Proposal 2: label · accept | override-now-next / n7 | Label the editable field Draft % and distinguish the 100 starting value from a committed session draft. When no choice exists, show Choose a value and keep Apply disabled. When a valid draft exists, name the amount in Apply. Bind separate request status to the current target only. | Explains the initially disabled Apply and distinguishes accepted request from actual override. Proposal 3: panel · accept | operator_feed_percent / operator_flow_percent / operator_speed_percent | Use a plain stretched editor group. On 800×480 and 640×172 allocate the labeled track at left and a contrasting centered exact field with trailing edit symbol at right; retain equal separate ±5% controls and the existing signed accessible names. On round preserve the centered exact field if the side-by-side minimum cannot fit; keep the 144p exact-and-step layout. | Uses the wide panel's spare area for a coherent draft rather than an oversized isolated number. Proposal 4: slider · accept | range_operator_feed_percent / range_operator_flow_percent / range_operator_speed_percent | Keep tonal single-value sliders tied to their own session drafts, with the existing exact field as readout and no second show_value. Use the authored 0–200 step 1 only for targets whose controller contract confirms those limits; revalidate each separately. Change edits the draft only, never send on release or detent. | Provides rapid adjustment alongside exact entry without turning a drag into immediate machine control. Proposal 5: alert · accept | override-blocked / n26 / n27 / n28 | Use a short nonclosable warning for a rejected target capability or conflicting flow/speed support; retain a distinct uncertain-delivery message. Keep override and per-target capability gates, mutual exclusion, non-null validated percentage, pending lock and host authority. Keep speed unavailable wherever its selected root currently forbids it. | Explains why a seemingly valid draft cannot be sent without loosening command interlocks. Proposal 6: empty_state · revise | unavailable-reason | Use mutually exclusive small empty_state instances with a bound reason and literal Tools or Controller action, wiring events.action to extensions.yaml or discovery.yaml as currently resolved. On cramped roots retain the existing compact labeled buttons. Speed's interface-limit branch must not become a controller failure or an active editor. | The fallback's action label and destination vary by profile and interface; empty_state has a fixed action_text and a minimum 44 px button. Checks/uncertainties: Check the feed, flow and speed selectors on Marlin, printer, Prusa and GLCD; determine which speed roots are actually unavailable. Confirm flow requires its applicable extruder profile and conflicting flow/speed capabilities remain blocked. | Inspect null, explicit 100, zero, 200, fractional reported values and values outside the editing range. Never clamp telemetry to the draft or synthesize a report from session state. | Confirm the number_input change reads its own screen.draft key; slider change reads its own range key and ±5% edits clamp only the matching session draft. Preserve Presets override arguments. | Simulate drag, release, arrows, encoder and two-button input. Only explicit eligible Apply requests set_override with the matching target and committed percentage. Test pending, not_sent, uncertain and acknowledged without replay after recovery. | Measure the slider's 120 px horizontal minimum, field sign and unit clearance, round middle chord, bar labels and 144p feedback expansion. | The controller-specific percent limits, current observation unit metadata and editing-state availability are not established. The historical numeric_keypad proposal clamps on OK and needs about 220 px even at small size; it is not an equivalent replacement. A knob or stepper would also reduce direct exact-entry access.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-adjust.yaml: 2.41-inch marlin/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-adjust.yaml: 2.41-inch printer/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-adjust.yaml: 2.41-inch prusa/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-adjust.yaml: 2.41-inch smoothie-glcd/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-adjust.yaml: 1.85-inch round marlin/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-adjust.yaml: 1.85-inch round printer/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-adjust.yaml: 1.85-inch round prusa/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-adjust.yaml: 1.85-inch round smoothie-glcd/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-adjust.yaml: 3.49-inch bar, portrait marlin/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-adjust.yaml: 3.49-inch bar, portrait printer/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-adjust.yaml: 3.49-inch bar, portrait prusa/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-adjust.yaml: 3.49-inch bar, portrait smoothie-glcd/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-adjust.yaml: 5-inch marlin/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-adjust.yaml: 5-inch printer/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-adjust.yaml: 5-inch prusa/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-adjust.yaml: 5-inch smoothie-glcd/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-05
Source: [panel-changes.html](../../../../../docs/panel-changes.html#ranked-05). Historic evidence; reconcile actual current revision before acting.

Flow override: Drag to set the draft or type the exact value. Apply still sends the request.

### Historical comparison or proposal — panel-random-check.html #s23
Source: [panel-random-check.html](../../../../../docs/panel-random-check.html#s23). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-adjust.yaml: Feed adjustment: Identical · 0 pixels changed (0.00%) The value, step controls and disabled Apply button match exactly.

### Historical comparison or proposal — panel-random-check.html #s23
Source: [panel-random-check.html](../../../../../docs/panel-random-check.html#s23). Historic evidence; reconcile actual current revision before acting.

Feed adjustment: Identical · 0 pixels changed (0.00%) The value, step controls and disabled Apply button match exactly.

### Historical comparison or proposal — astra-screen-design.html #override-adjust-1-1
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#override-adjust-1-1). Historic evidence; reconcile actual current revision before acting.

Center the proposed override and rescue the live reading: Presets · 60 × 288 → 166 × 137 px The operator needs to compare the proposed percentage with Now before applying it. Centering the editable number between equal steps makes that comparison easier across supported layouts. On the 172 × 640 portrait bar, Now visibly truncates 100% to 10… while the adjacent controls occupy almost the full height. Stack the reading, Presets and Apply vertically, giving the reading a dedicated full-width band and both actions equal remaining space. Keep the step controls inline and preserve the separate Back and Stop footer. Retain the compact landscape geometry and existing round margins. Center fallback explanations and large fallback tiles without changing their destinations. The unavailable states, compact round roots, alternate override parameters, focused cursor, longer values and unpictured sizes still need rendered verification. Check live observation refresh, valid preset limits, missing device coverage and companion navigation frames separately. Universal Large also needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. No behavior or eligibility changes are included.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Shared · with extruder · Flow override: Drag to set the draft or type the exact value. Apply still sends the request.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../../../docs/research/screen-reviews/marlin/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-adjust.yaml: # Feed % Historical round browser first frame at 360×360 with the synthetic profile (JPEG `983cc724ff2fc1288f4489c754390365f98f8e32793319c96700bcb3c8626ffd`). The editor presents the requested percentage, symmetric decrement and increment, and a separate dimmed Apply control. More readouts follow in the scroller. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical initial 1280×720 desktop image match The retained JPEG is byte-identical to the [reviewed initial frame](../laser/adjust-feed.md). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `ea8a09d8b8a4c5034b5c1b9aa7815d07f3ad7a3b3b11bfa6e531d0197ac7e4c1`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `027ce670e3f5ae4f802dcfcb350e8c662dde340798662ad93c7497dcf60b6970` for marlin. The requested percentage, 100 value, both adjustments and Apply fit above the scroll cue and fixed footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../../../docs/research/screen-reviews/printer/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-adjust.yaml: # Printer override adjust ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../printer/adjust-feed.md). SHA-256 `35e63ab2bb6fcb424a90d21ed6f5e48a771d0b02a24ad4e64a1bd8812da26f84`. Alternate states and interactions need separate evidence. Historical compact Printer browser replay JPEG SHA-256 `840bdf19f42959cb362ad47a62b1873a69f43ec5a136d5b1989562094e0d43e8`. The requested percentage, adjustment presets and Apply fit. Historical round Printer browser replay JPEG SHA-256 `ecb75e91b63d90aabadf3e79eaecbd4c727147a97f6a5ab16a86b651ba9b5a2a`. The draft and both adjustment presets fit above Apply.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../../../docs/research/screen-reviews/prusa/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-adjust.yaml: # Prusa override adjust ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/adjust-feed.md). SHA-256 `ea8a09d8b8a4c5034b5c1b9aa7815d07f3ad7a3b3b11bfa6e531d0197ac7e4c1`. Alternate states and interactions need separate evidence. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `308f8ca8a598ef4f591d2a78b2c93a187fa26aad949d77f276f59a0ef2aeb53f`). The editor presents the requested percentage, symmetric decrement and increment, and a separate dimmed Apply control. More readouts follow in the scroller. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `923498a2adecee6324aae4e338c6699e453d000b908527c8f7c1a826cf4edf9f` for prusa. The requested percentage, 100 value, both adjustments and Apply fit above the scroll cue and fixed footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../../../docs/research/screen-reviews/smoothie-glcd/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-adjust.yaml: # Smoothie Glcd override adjust ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/adjust-feed.md). SHA-256 `ea8a09d8b8a4c5034b5c1b9aa7815d07f3ad7a3b3b11bfa6e531d0197ac7e4c1`. Alternate states and interactions need separate evidence. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4743903a8545c7f3e832f3ef8592109d2732dbf1511a2ac8ed4ec38bcc798fc3`). The editor presents the requested percentage, symmetric decrement and increment, and a separate dimmed Apply control. More readouts follow in the scroller. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c8bbfeb972648fac4d8085173c67a9976fcdd10428b7a9100da823972c49f382` for smoothie-glcd. The requested percentage, 100 value, both adjustments and Apply fit above the scroll cue and fixed footer. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
