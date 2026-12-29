# Angled slot — screen design history

**Source:** [angled_slot_geometry.yaml](angled_slot_geometry.yaml) · ID `probe-angled-slot-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `08cc21de089199f2c4c55a1b87d9d53bd0d51b519dda4f9d21c33a65b339326d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Angled slot”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `text` (4), `container` (3), `line` (3), `number_input` (3), `set_state` (3), `button` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Angled slot`, `Angle · °`, `Slot size · mm`, `Line span · mm`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_angled_slot_angle ?? 0`, `session.p_angled_slot_slot_size ?? 12`, `session.p_angled_slot_line_span ?? 20`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/angled_slot.yaml`.

Direct incoming source references (1, not a reachability claim): [alignment.md](alignment.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 545. Only Angled slot and Back paint at 800×480, 360 round, 256×144 and 640×172. The large vacant center does not prove unused space: the source contains three exact geometry inputs, a forward Probe settings action and a fitted projection. The confirmed Alignment action writes probe_routine=angled_slot before the geometry push. The required decision is orientation, slot size and line span, not measurement results or generated motion. Preserve exact values rather than visual selection from a knob or slider; the two dimensions need 0.01 mm precision across a very wide range. Proposal 1: panel · accept | probe_preview | Resolve the populated angled_slot geometry route and check ancestor visibility and bounds. Allocate a growing plain row panel with approximately equal form and canvas regions on 800×480; reserve the right edge for Back on 640×172. Stack fields before a fit-meet canvas on 256×144 and round. Keep form eligibility independent of drawing arrays. | Allows visual comparison of orientation and dimensions without letting an empty preview suppress the task. Proposal 2: fieldset · accept | p_angled_slot_angle | Place the original three number_inputs in a plain small-gap fieldset with Geometry legend. Keep degrees and mm permanently visible; center signed and decimal values on contrasting fields. Preserve the existing draft-to-session events and original ranges. Keep Probe settings as a distinct labeled push after the group. | Clarifies the otherwise identical Angled slot stage and avoids unsupported angle presets. Proposal 3: scroll_area · accept | p_angled_slot_slot_size | Provide a single vertical fill viewport for overflowing content with a visible scroll affordance and first edit at the top. Keep Back fixed and reveal complete focused field-label pairs and the Probe settings button. | Supports small displays without fragmenting geometry into a wizard. Proposal 4: empty_state · revise | probe_preview | Keep the projection's 120×100 fit:meet canvas and existing count/divisibility guards. Use Preview unavailable only for a confirmed missing or invalid current angled-slot plan. Do not let optional decorations suppress valid geometry or let absent preview hide Angle, Slot size, Line span or Probe settings. Show a whole-form blocker only from verified eligibility. | The canvas handles malformed individual arrays by drawing zero of that layer. That is not a reliable overall invalidity signal, and a surviving previous projection could still satisfy all length checks. Checks/uncertainties: Trace actual angled_slot selection through geometry into angled_slot.yaml; inspect the selected root, ancestor bounds and visibility with populated and direct entry across all shared hosts. | Check angle default 0, signed −360…360 step 1 without normalization; slot size default 12 and line span default 20, each 0.01–9999 mm step 0.01. Test invalid/intermediate drafts and exact session updates. | On 800 compare form/diagram proportions; on 640 compare a right Back column with minimum useful preview size. At 256 and round keep the first field above flowing details and verify lower-chord clearance. | Traverse by swipe, wheel, keyboard, joystick, buttons and encoder. Check complete field-label reveal, Back restoration, resizing during entry, no unintended probe request, and no old slot projection after changing dimensions. | Confirm supported reference direction before refining labels; inspect drawing contrast and contact placement independently from the entered values. | No populated geometry, verified reference direction, projection version or explanation for the invisible editable body is supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
