# Override adjustment — screen design history

**Source:** [override-adjust.yaml](override-adjust.yaml) · ID `universal-small-override-adjust` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `436d263f4818e145a71b061ca730c16cf3cc898dcca195e3b262e3f5f3d280e0` (working-tree version; may differ from Git).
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

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `override-presets.yaml`.

Direct incoming source references (3, not a reachability claim): [override-overview.md](override-overview.md), [override-presets.md](override-presets.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2856/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4989/−1765).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+89/−291).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+29/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+40/−29).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1844/−511).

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

Catalogue case 430. The simulated Feed % view presents 100 very prominently while the small line says Now · no reading and Choose a value. That 100 is the editor fallback, not a report or necessarily an initialized session draft. At 800×480 Presets and disabled Apply are nearly as tall as the editing row; the 360 root keeps the slider and exact entry in a tight but complete composition. The 256×144 root omits the visible slider and retains all essential controls; the 640×172 one has space for a clearer label/value relationship. The direct input, ±5% actions and slider are complementary. A knob or numeric_keypad would neither resolve draft identity nor preserve the compact exact-input workflow. Proposal 1: key_value · revise | override-now-next | Use a literal Reported pair bound to the selected known, non-null override or Stale/No reading. Use a separate Draft pair only if it fits; otherwise keep an explicit draft label and adjacent exact field. Preserve an unset draft and numeric zero distinctly; do not write 100 merely on entry. | Two key_value instances have nonshrinking captions and no compact sizing; duplicating Draft above an already labeled editor can waste micro space. Proposal 2: fieldset · revise | operator_feed_percent, operator_flow_percent, operator_speed_percent | Use a small-gap fieldset only on measured roomy roots. Retain a compact existing row and persistent Draft % caption elsewhere, with a separately verified passive edit symbol if space permits. Check real range validation, preserve exact 1% entry and bounded ±5 changes and do not infer editing state from keyboard presence. | fieldset adds medium padding even in plain style, and no supported editing or trailing-icon property is established. The two existing step buttons must continue their own ±5 behavior. Proposal 3: slider · accept | range_operator_feed_percent, range_operator_flow_percent, range_operator_speed_percent | On 800 and 640 place the target-specific label and track at left and the existing exact input as a contrasting readout at right, about one quarter width, spanning both lines; retain the separate signed step pair. Bind both views to the same corresponding session draft and keep change draft-only. On round retain the current stacked placement if the combined row cannot fit; keep the micro no-slider layout when necessary. Use verified bounds and 1% resolution, not the example library range. | Links coarse changes to the exact proposed amount without adding a second numeric value or applying during drag. Proposal 4: panel · accept | n10–n18, n23–n28 | Use a growing plain editor area with measured minimum controls. On 800 allocate more prominence to the reported/draft comparison and less to decorative Presets height; on 640 refit action and sign icons together using available width. Keep Presets and Apply separated and equal where both present, without growing a lone helper over the editor. | Makes the comparison and edit the primary task, preserving well-separated command and navigation targets. Proposal 5: alert · revise | override-blocked / n7 / n26–n28 | Derive a bounded nonclosable blocker from general and target capabilities plus the existing opposite-capability exclusion for flow and speed. Keep missing draft, pending and delivery feedback separate. Show denial only if reported. Retain all Apply guards and require renewed review for changed controller context. | The current override-blocked predicate omits the flow/speed conflict. Availability, host denial and uncertain delivery are different states, and a warning cannot substitute for the request gate. Proposal 6: label · revise | n6, n7 | Keep distinct Feed % and Flow %; use the existing neutral Laser scale wording until controller semantics are verified consistently across overview, presets and monitor. Bind delivery to the explicit allowlisted target's session channel and label pending or accepted as request facts. | The source is inconsistent: speed is called Laser %, Speed % and Laser power scale elsewhere. The target name alone does not certify physical semantics. Proposal 7: empty_state · revise | unavailable-reason, Available tools, Machine configuration | Use mutually exclusive small empty_state instances with appropriate static actions, error pushing discovery.yaml and other branches extensions.yaml. Retain the target heading, compact fallback labels and exits. | One empty_state has only a literal action_text and cannot accept two alternative action labels by binding. Proposal 8: scroll_area · accept | Override adjustment body | When validation or delivery content exceeds the available body, use one continuous vertical viewport with an affordance, keeping global exits and Apply available outside it where measured to fit. Separate vertical scrolling from horizontal slider editing. | Prevents condition text from causing clipped controls while leaving the normal four layouts compact. Checks/uncertainties: Test feed, flow and speed separately, including both conflict capabilities, zero/100/200, absent or invalid draft, pending, accepted, not_sent and uncertain. Check each target's actual allowed range. | Inspect capture for exactly one correctly targeted set_override on Apply only. Presets retains its argument and original extruder/laser gates. Verify no cross-target draft reuse, no reconnect replay and no uncommitted input sent. | Compare touch drag and scroll, encoder detents, keyboard entry/cancel, two-button focus, compact geometry and return. | Only feed is pictured. The 0–200 controller range for each quantity, meaning of override.speed, draft lifetime and host denial reporting need verification.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/override-adjust.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/override-adjust.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/override-adjust.yaml 2 53.6 x 3.8

### Historical comparison or proposal — panel-changes.html #ranked-03
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-03). Historic evidence; reconcile actual current revision before acting.

Flow override: Drag to set the draft or type the exact value. Apply still sends the request.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal small · Flow override: Drag to set the draft or type the exact value. Apply still sends the request.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../docs/research/screen-reviews/universal-small/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

# Feed % Historical round browser first frame at 360×360 with the synthetic profile (JPEG `9f23f5b7c1ecbdef510496e9b851d8e41f1522ac71b028e1b7c0f6a8c2a0cd3c`). The compact density exposes both separate reported and requested values as well as the editor. The explanatory copy continues below the scroll marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `f8817309530252771dbf0da6de07720e151c88b6a34b0b046c912c044a631415` for universal-small. The requested percentage, both adjustment buttons, highlighted Apply, two status readings and preset links fit. The reported and requested readings show missing values. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `da9dbe2e65656f2c038e74ae2ec4002c427aa8846aebe7bd32fd10e0d1b067ea` for universal-small. The value, signed adjustments and Apply fit above the scroll cue. Back and Stop stay visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
