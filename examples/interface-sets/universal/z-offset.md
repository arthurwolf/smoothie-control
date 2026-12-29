# Home Z offset — screen design history

**Source:** [z-offset.yaml](z-offset.yaml) · ID `universal-z-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cb639963fb7066eff963fba0ba453aea37113fea71da6c44c2230788733a71b5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the home Z offset, applied at the next homing.

- Root kind: `container`.
- Component/node kinds in current source: `container` (41), `button` (40), `text` (34), `navigate` (24), `back` (8), `machine_request` (8), `number_input` (8), `set_state` (8), `set_z_offset` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Home Z offset`, `Home Z offset unavailable`, `Home Z offset in millimetres`, `Apply home Z offset`, `Temporary · not saved`, `Set a work origin`, `Live Z adjustment`, `Back`, `Stop`, `0 mm`, `concat(text(session.z_offset ?? 0), " mm")`, `Draft home Z offset`, `Home Z`.
- Addressable binding references (sample): `session.z_offset ?? 0`, `concat(text(session.z_offset ?? 0), " mm")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 179, "priority": 20}`; `{"shape": "rect", "min_width": 540, "min_height": 160, "max_height": 220, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Z offset] Home Z offset
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Home Z offset] Home Z offset
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration > [Home Z offset] Home Z offset

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/work-offset.yaml`, `babystep.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-center.md](coordinate-center.md), [leveling.md](leveling.md), [motion.md](motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+541/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2291/−127).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+50/−157).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+62/−101).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+37/−31).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+138/−126).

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

Catalogue case 512. The simulated Home Z offset is unavailable on all four sizes, yet a centered 0 is displayed while Apply is disabled. That zero is the input fallback, not a reported offset or necessarily an entered draft. At 800×480 Live Z adjustment crosses the scroll boundary; the 360 circle fits both alternatives; 256×144 shows only the first alternative initially. The 640×172 split is efficient but repeats 0 mm and 0. This is a temporary offset for subsequent homing, not live babystepping, an origin change or a jog. z_control and an approximate slider would be inappropriate. Proposal 1: fieldset · revise | n7 / z_offset / Apply home Z offset | Keep the exact z_offset number_input, signed −50…50 mm, step 0.1 and its change write from screen.draft_z_offset to session.z_offset. Use a compact plain fieldset only where it fits. Distinguish unknown capability, confirmed unsupported and temporary readiness; do not change editability without an explicit policy. Retain every original Apply predicate and host check independently. | The current capability fallback conflates missing data with confirmed unsupported, and disabling the entire fieldset would newly prohibit editing. Its plain variant still adds medium padding and a legend. Proposal 2: key_value · revise | n9 (0 mm readout) / n7 | Keep the large centered bar readout, binding null to Not entered and explicit session values to a signed mm draft. Label the field persistently and avoid a second unqualified zero. Keep Temporary · not saved and Applies at next homing together; use the appropriate Apply ID in each root. | key_value is start-aligned in stacked mode with body-sized values. Substituting it for the bar's large centered metric would regress the requested emphasis. Proposal 3: alert · accept | n5 | Use a nonclosable small alert with a bound delivery-specific message for not_sent and uncertain. Keep pending and accepted as distinct in-flow status text. Describe acknowledgement as request accepted, not an observed applied offset. Retain the original delivery binding and do not clear a draft merely because the operator visited another task. | Prevents accidental reissue or treating acknowledgement as completed homing. Proposal 4: stack · accept | z_offset / n10 / n11 / n12 | On 800 use two related columns similar to the short bar: edit and Apply on the left, effect and alternative routes on the right. On round and 144p use measured vertical groups. Give the field a contrasting border/fill, trailing edit symbol and stable signed-value padding. Keep alternatives below or beside the main decision, not visually stronger than Apply. | Brings Live Z into reach on the larger view and distinguishes alternate workflows from the consequential request. Proposal 5: scroll_area · accept | Set a work origin / Live Z adjustment | Use one vertical viewport for genuinely overflowing content with fixed exits and primary Apply visible where practical. Preserve the alternative navigation targets and conditional printer guard. | Retains both exits to related work without shrinking exact entry on 144p. Checks/uncertainties: Test unsupported versus unresolved, Idle, running, paused, all excluded transitional job states, stale/missing Z and wrong units. Check the existing timestamp guard and capability separately from host permission. | Exercise exact signed input, incomplete edits, ±0.1, both limits, null versus intentional zero. Check one set_z_offset only on explicit enabled Apply; acknowledgment does not establish applied offset. | Trace the session reset-to-null action before changing retention. Verify valid drafts across both alternative pushes, Back and resize; printer-only Live Z stays conditional. | Check pending, not_sent, uncertain, denied and accepted feedback by touch and physical controls, blocked recovery and changed session/epoch without replay. | The reset lifecycle, editability policy when unsupported, actual controller offset readback and detailed delivery correlation have not been supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/z-offset.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/z-offset.yaml 6 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/z-offset.yaml 3 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #z-offset-0-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#z-offset-0-7). Historic evidence; reconcile actual current revision before acting.

Give Apply the full width of the offset: Now fully in view — Live Z adjustment On landscape bars, put the numeric field and Apply on separate full-width rows beneath the millimetre reading. The current split truncates the command and leaves little room for a signed decimal. Compact the adjacent status column so the alternatives have more room, retaining scrolling and the Back and Stop rail. Reduce excessive gaps on standard square, landscape and round layouts where the next action is obscured. On narrow portrait displays, give the editable value more height and separate the controls without stretching them across the entire screen. Leave the readable Universal Small round layout and micro landscape controls alone. The unsupported fixture cannot establish enabled editing, refresh, valid offset limits, focus reveal or whether zero is a genuine reading. Verify those states separately, including the unpictured compact round and intermediate landscape roots. The field still needs a persistent label and edit symbol, which require changes outside the permitted fields. Review the single onward destination on unsupported CNC and lathe screens, obtain companion frames for rail movement, and check Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #z-offset-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#z-offset-0-6). Historic evidence; reconcile actual current revision before acting.

Give Apply the full width of the offset: Now fully in view — Set a work origin, Live Z adjustment On landscape bars, put the numeric field and Apply on separate full-width rows beneath the millimetre reading. The current split truncates the command and leaves little room for a signed decimal. Compact the adjacent status column so the alternatives have more room, retaining scrolling and the Back and Stop rail. Reduce excessive gaps on standard square, landscape and round layouts where the next action is obscured. On narrow portrait displays, give the editable value more height and separate the controls without stretching them across the entire screen. Leave the readable Universal Small round layout and micro landscape controls alone. The unsupported fixture cannot establish enabled editing, refresh, valid offset limits, focus reveal or whether zero is a genuine reading. Verify those states separately, including the unpictured compact round and intermediate landscape roots. The field still needs a persistent label and edit symbol, which require changes outside the permitted fields. Review the single onward destination on unsupported CNC and lathe screens, obtain companion frames for rail movement, and check Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #z-offset-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#z-offset-0-2). Historic evidence; reconcile actual current revision before acting.

Give Apply the full width of the offset: Layout changes · gap, height On landscape bars, put the numeric field and Apply on separate full-width rows beneath the millimetre reading. The current split truncates the command and leaves little room for a signed decimal. Compact the adjacent status column so the alternatives have more room, retaining scrolling and the Back and Stop rail. Reduce excessive gaps on standard square, landscape and round layouts where the next action is obscured. On narrow portrait displays, give the editable value more height and separate the controls without stretching them across the entire screen. Leave the readable Universal Small round layout and micro landscape controls alone. The unsupported fixture cannot establish enabled editing, refresh, valid offset limits, focus reveal or whether zero is a genuine reading. Verify those states separately, including the unpictured compact round and intermediate landscape roots. The field still needs a persistent label and edit symbol, which require changes outside the permitted fields. Review the single onward destination on unsupported CNC and lathe screens, obtain companion frames for rail movement, and check Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../docs/research/screen-reviews/universal/z-offset.md). Historic evidence; reconcile actual current revision before acting.

# Z offset Source is `examples/interface-sets/universal/z-offset.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `a56601399c1f4f275ecaff23bba8839acc7b3f046011e009629c09cd3ee14a80`). The home-offset warning and draft value fit. Further controls require scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `7f23177154faf34b5b32008427b1e9159fdca3c2d7c33b6c2f093e954323d043`. Offset warning, draft and Apply fit; body lines are tight. Historical desktop Universal browser replay JPEG SHA-256 `db14baf086618d4c74c6b1a9f15b4f6141bae1ab8b1cfe53b85377a4ba238fac`. Offset notice wraps cleanly above field and Apply.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
