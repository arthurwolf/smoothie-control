# Override adjustment — screen design history

**Source:** [override-adjust.yaml](override-adjust.yaml) · ID `universal-override-adjust` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `02fcf3e6ee02a7e601264c078d27aee508468b2572b918fa4013c2fea0151b2a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Change one running override (feed, flow or laser speed, chosen by parameter) in steps.

- Root kind: `container`.
- Component/node kinds in current source: `button` (126), `set_state` (81), `container` (72), `navigate` (49), `text` (49), `icon` (36), `machine_request` (21), `number_input` (21), `set_override` (21), `slider` (18), `back` (14).
- Current visible labels from authored roots (sample, not a render): `Override adjustment`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Now · no reading`, `5%`, `Requested percentage`, `Feed %`, `Flow %`, `Speed %`, `Presets`, `Set request from preset`, `Apply`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed %") : (parameters.override == "flow") ? ("Flow %") : ("Laser %")`, `session.operator_feed_percent ?? 100`, `session.operator_flow_percent ?? 100`, `session.operator_speed_percent ?? 100`, `range_operator_feed_percent`, `range_operator_flow_percent`, `range_operator_speed_percent`, `(parameters.override == "feed") ? ("Set feed %") : (parameters.override == "flow") ? ("Set flow %") : ("Set laser %")`.
- Current variant roots: 13 selector records, including: `{"priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))", "shape": "round"`; `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))`; `{"min_height": 160, "max_height": 240, "priority": 25, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.over`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))", "priority": 1}`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment
- Machine dashboard > [Job] Job > [Turning monitor] Turning monitor > [Adjust feed] Override adjustment
- Machine dashboard > [Job] Job > [Drawing monitor] Drawing monitor > [Adjust feed] Override adjustment

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `override-presets.yaml`.

Direct incoming source references (3, not a reachability claim): [override-overview.md](override-overview.md), [override-presets.md](override-presets.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2850/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4959/−1729).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+101/−303).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+29/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+36/−25).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1853/−520).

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

Catalogue case 491. The 800×480, round and bar examples show an enormous 100 between ±5% steps and a slider while Now · no reading and Choose a value appear together; 256×144 retains exact entry without the slider. This default is neither telemetry nor a selected draft. Keep the existing exact number_input, target-specific slider and Apply workflow. Historical numeric_keypad and knob suggestions would introduce clamping or commit semantics rather than solve the ambiguity. The critical hidden issue is reciprocal flow/speed exclusion and the unverified universal 0–200 range, particularly for laser speed versus power scale. Proposal 1: key_value · accept | override-now-next | Replace the concatenated Now/Next text with a foreground Reported pair bound only to the selected machine.overrides feed, flow or speed observation. Require known non-null valid telemetry, show Stale or No reading explicitly, retain zero, and keep the unit beside the value. | Separates what the controller reports from what the operator is considering without duplicating the editable number. Proposal 2: label · revise | operator_feed_percent / operator_flow_percent / operator_speed_percent | Place a persistent Draft % caption and a verified noninteractive edit mark adjacent to the existing contrasting field with sign, caret and key clearance. Identify the null fallback as an unselected 100% editing baseline; retain screen.draft_operator_* to its matching session key. Provide a verified deliberate way to accept 100 as a draft if unchanged edits do not emit change. Keep preset and step changes local and delivery per target. | A label cannot be inserted into number_input as a trailing slot, and a visible 100 fallback must not silently seed session state. The unchanged-100 case depends on actual number_input change behavior. Proposal 3: slider · accept | range_operator_feed_percent / range_operator_flow_percent / range_operator_speed_percent | On roots already showing the horizontal slider use its target-specific visible label, show_value:false and the existing number_input as the shared readout. Retain change-to-session behavior only; no request on commit. Validate each target's actual permitted range before retaining 0–200 and step 1 across slider, steps, exact entry and Apply. Keep 144p exact/step-only where space is insufficient. | Pairs coarse dragging with precise entry without adding a second numeric state or issuing requests per detent. Proposal 4: stack · accept | n10–n18 / Presets / Apply | On 800 and the bar place label/track on the left and the centered exact field in roughly the right quarter, with equal ±5% peers beneath. On the circle retain flanking steps if the track and exact field cannot fit together. Keep Presets and Apply separately bounded, distinguish disabled Apply with a visible themed outline, and leave shell targets unchanged. | Reduces the detached-slider effect and gives Apply a persistent boundary without enlarging a helper over the main task. Proposal 5: alert · revise | override-blocked / n7 / n26–n28 | Show a concise actual capability/conflict blocker separately from the matching delivery state. Preserve general and exact target capability, reciprocal exclusions, non-null bounds and pending guards on Apply. Use nonclosable alert variants for exceptional results when measured, otherwise wrapping text. Require readback/review after ambiguous delivery and changed controller context; do not infer authorization from telemetry. | The current override-blocked text checks general and target capability but misses the flow/speed conflict; session delivery evidence cannot alone establish host denial. The source blocks pending but exposes no demonstrated uncertainty reconciliation. Proposal 6: empty_state · revise | unavailable-reason | Use separate guarded error and non-error branches with the matching existing discovery or extensions push, and short Controller or Tools captions on constrained roots. Retain a bounded standalone button if needed. Explicitly reject undocumented targets rather than letting the title and delivery fall through to laser. | empty_state action_text is static and limited to 24 characters, with a minimum 44 px action. A compact root may not have room for a full label and status. Proposal 7: scroll_area · accept | Override adjustment | Where status expansion overflows, provide one vertical editor viewport with focus reveal; reserve Apply and navigation outside where practical. Keep drag gestures distinct from vertical scrolling. | Preserves exact entry and actionable explanations on short panels. Checks/uncertainties: Check feed/flow/speed independently, both flow and speed present, permitted ranges, zero/100/200, ±5 clamps, exact step 1, null, custom and stale drafts, changing observations and preset return. | Verify no request on change, slider commit, detent or scroll. One valid Apply must send exactly set_override with the reviewed target and session percentage. | Test drag versus vertical swipe, all physical controls, round track fit, micro input focus, delayed feedback, session/epoch recovery and no replay. | Only the feed/no-reading fixture is visible. Controller limits, laser interpretation, handling of unchanged edits and invalid-target admission are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-04
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-04). Historic evidence; reconcile actual current revision before acting.

Feed override: Drag to set the draft or type the exact value. Apply still sends the request.

### Historical comparison or proposal — astra-screen-design.html #override-adjust-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#override-adjust-0-1). Historic evidence; reconcile actual current revision before acting.

Center the proposed override and rescue the live reading: Presets · 60 × 288 → 166 × 137 px The operator needs to compare the proposed percentage with Now before applying it. Centering the editable number between equal steps makes that comparison easier across supported layouts. On the 172 × 640 portrait bar, Now visibly truncates 100% to 10… while the adjacent controls occupy almost the full height. Stack the reading, Presets and Apply vertically, giving the reading a dedicated full-width band and both actions equal remaining space. Keep the step controls inline and preserve the separate Back and Stop footer. Retain the compact landscape geometry and existing round margins. Center fallback explanations and large fallback tiles without changing their destinations. The unavailable states, compact round roots, alternate override parameters, focused cursor, longer values and unpictured sizes still need rendered verification. Check live observation refresh, valid preset limits, missing device coverage and companion navigation frames separately. Universal Large also needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. No behavior or eligibility changes are included.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal · Feed override: Drag to set the draft or type the exact value. Apply still sends the request.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../docs/research/screen-reviews/universal/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

# Universal override adjust ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../universal/adjust-feed.md). SHA-256 `1902558b03998cd654bde1111d0359bb339d5f97319904189cbae3e4ab162380`. Alternate states and interactions need separate evidence. Historical compact Universal browser replay JPEG SHA-256 `d28e39e37f0dc146510637108cfcbe7e0e21e5fd13c98f0d2f1d90732126e630`. The percentage draft, presets and Apply fit. Historical round Universal browser replay JPEG SHA-256 `17387a212efee2bcac14ad28c342e5b6aea31d5e19f27cacbc402e284decf54a`. Percentage draft, steppers and Apply fit; footer remains below the cue.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
