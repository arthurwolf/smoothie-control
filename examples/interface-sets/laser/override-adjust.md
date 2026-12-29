# Override adjustment — screen design history

**Source:** [override-adjust.yaml](override-adjust.yaml) · ID `laser-override-adjust` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ace73051b301413ac2fb77dbfe33fbb568fba8f6405770708bcdeab5ff0d895c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Change one running override (feed, flow or laser speed, chosen by parameter) in steps.

- Root kind: `container`.
- Component/node kinds in current source: `button` (112), `set_state` (81), `container` (72), `text` (49), `icon` (36), `navigate` (35), `machine_request` (21), `number_input` (21), `set_override` (21), `slider` (18), `back` (14).
- Current visible labels from authored roots (sample, not a render): `Override adjustment`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Now · no reading`, `5%`, `Requested percentage`, `Feed %`, `Flow %`, `Speed %`, `Presets`, `Set request from preset`, `Apply`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed %") : (parameters.override == "flow") ? ("Flow %") : ("Laser %")`, `session.operator_feed_percent ?? 100`, `session.operator_flow_percent ?? 100`, `session.operator_speed_percent ?? 100`, `range_operator_feed_percent`, `range_operator_flow_percent`, `range_operator_speed_percent`, `(parameters.override == "feed") ? ("Set feed %") : (parameters.override == "flow") ? ("Set flow %") : ("Set laser %")`.
- Current variant roots: 13 selector records, including: `{"priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")", "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"min_height": 160, "max_height": 240, "priority": 25, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")", "priority": 1}`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")) ?? false)"}`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")) ?? false)"}`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")", "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment
- Laser workflow > [Job] Job > [Laser monitor] Laser monitor > [Adjust laser scale] Override adjustment
- Laser workflow > [Job] Job > [Tune] Tune job > [Presets] Override presets > [Review draft] Override adjustment

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `override-presets.yaml`.

Direct incoming source references (3, not a reachability claim): [override-overview.md](override-overview.md), [override-presets.md](override-presets.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2703/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4526/−1545).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+89/−291).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+29/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+34/−23).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1782/−517).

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

Catalogue case 130. Feed % opens with Now · no reading, Choose a value and a prominent editable 100. At 800×480 that default dominates the page; the circle has good sign icons but a narrow center field. The 640×172 bar wastes width on tiny stacked ±5 captions, while 256×144 sensibly omits the slider. The visual fallback 100 must not become a selected draft or confirmed override. Feed, Flow and Laser scale are separate routes and channels; flow/speed exclusivity is essential. Proposal 1: slider · accept | range_operator_feed_percent / range_operator_flow_percent / range_operator_speed_percent | Keep separate target-specific bindings, step 1 and draft-only change events; validate each authored 0–200 range against controller limits before release. Use the corresponding exact input as the contrasting value box, label the track Draft %, and align speed terminology with Laser scale. Where no draft exists, identify 100 as an unselected starting value, never initialize session from the paint fallback. Keep the track absent at 144p if a usable track and exact field cannot coexist. | Preserves rapid coarse editing without confusing a thumb position with applied telemetry. Proposal 2: key_value · accept | override-now-next | Replace the concatenated Now/Next line with a strong Reported pair bound to the selected machine.overrides channel, checking known, non-null and verified percentage units. Show Stale separately. Keep the draft label at the input and show Choose a value until session has a valid selection. | Clarifies the prominent 100 without duplicating the draft in two competing readouts. Proposal 3: stack · accept | operator_feed_percent and peer inputs | On 800 and the bar, group label/track left and reserve about one quarter at right for centered exact number plus %. Place equal ±5 controls alongside or immediately above that pair; use the existing stacked round layout when width is insufficient. Retain signed accessible names and place amount before sign inline on the short bar. Give Presets and Apply bounded separate surfaces. | Uses width for the number and larger bar labels rather than another control. Proposal 4: alert · accept | override-blocked / n7 | Use nonclosable small warnings for unavailable capability, simultaneous flow/speed conflict and failed or uncertain requests. Retain visible pending and accepted-but-not-confirmed text. Preserve all target guards, numeric bounds and separate session delivery keys; revalidate authorization and context on Apply only. | Explains disabled Apply and prevents an acknowledgement being mistaken for an observed change. Proposal 5: empty_state · revise | unavailable-reason | Use mutually exclusive small empty states with bindings.title or description, literal action_text and events.action for the existing discovery or extensions push. Keep a compact independent button where 144p or translated text cannot fit. Preserve the override-specific title and distinguish loading/error/unsupported branches. | empty_state.action_text is a literal with a 24-character limit and its action has minimum height 44px plus wide padding. It cannot dynamically replace labels or icons via a binding. Checks/uncertainties: For override=feed, flow and speed check null draft, explicit 0, custom 97, 100, 200, boundaries and invalid input. Validate controller limits independently of the authored editor's 0–200 range and speed preset list. | Ensure each slider change updates only its own session.operator_*_percent via its screen bind key. Preserve the exact number_input change, unit step, bounded ±5 actions and sign accessibility. No dispatch on drag, release, keyboard edit or preset navigation. | Verify only Apply sends one set_override with matching target/percent after general and target capability, flow/speed exclusion, bounds, pending and authorization checks. Compare acceptance with independent telemetry and uncertain delivery with no automatic retry. | Exercise both preset entry routes, no Presets for flow, resize, Back, controller change and native versus Wasm edit focus. Inspect all four geometries and contrasting field surfaces. | Only Feed without a report is rendered. The actual percentage-unit and controller-limit contracts, availability of flow on the laser profile and target-specific delivery correlation require verification. Historical sliders suit this bounded draft, but a knob or stepper_input does not replace exact typing; numeric_keypad clamps on submit and cannot silently change validation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-01
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-01). Historic evidence; reconcile actual current revision before acting.

Laser power override: Drag to set the draft or type the exact value. Apply still sends the request.

### Historical comparison or proposal — astra-screen-design.html #override-adjust-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#override-adjust-3-1). Historic evidence; reconcile actual current revision before acting.

Center the proposed override and rescue the live reading: Presets · 60 × 288 → 166 × 137 px The operator needs to compare the proposed percentage with Now before applying it. Centering the editable number between equal steps makes that comparison easier across supported layouts. On the 172 × 640 portrait bar, Now visibly truncates 100% to 10… while the adjacent controls occupy almost the full height. Stack the reading, Presets and Apply vertically, giving the reading a dedicated full-width band and both actions equal remaining space. Keep the step controls inline and preserve the separate Back and Stop footer. Retain the compact landscape geometry and existing round margins. Center fallback explanations and large fallback tiles without changing their destinations. The unavailable states, compact round roots, alternate override parameters, focused cursor, longer values and unpictured sizes still need rendered verification. Check live observation refresh, valid preset limits, missing device coverage and companion navigation frames separately. Universal Large also needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. No behavior or eligibility changes are included.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Laser · Laser power override: Drag to set the draft or type the exact value. Apply still sends the request.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../docs/research/screen-reviews/laser/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

# Laser override adjust ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/adjust-feed.md). SHA-256 `ea8a09d8b8a4c5034b5c1b9aa7815d07f3ad7a3b3b11bfa6e531d0197ac7e4c1`. Alternate states and interactions need separate evidence. Historical compact Laser browser replay JPEG SHA-256 `e63d98af715ff3a580810c476b31a2fd164b689cbef6e302047abebef2f72e2d`. The requested percentage, both presets and Apply fit above the fixed footer. Historical round Laser browser replay JPEG SHA-256 `743b86960a87973f7d650c3298cba963c0bb07763d11c5463b95f615775fed6b`. The requested value, both percent presets and Apply fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
