# Probe length — screen design history

**Source:** [probe_length.yaml](probe_length.yaml) · ID `probe-probe-length` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b0ba89d148742e44ed4b58b15c2894eb79382b0eeb18fe0ca15df9254be7c7b0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Probe length”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Probe length`, `Datum · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_probe_length_datum ?? 0`, `session.p_probe_length_ball ?? 1`, `session.p_probe_length_travel ?? 15`, `session.p_probe_length_feed ?? 60`, `session.p_probe_length_retract ?? 2`, `session.p_probe_length_safe_z ?? 0`, `session.p_probe_length_depth ?? 4`, `session.p_probe_length_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/probe_length_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [calibration.md](calibration.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 598. Probe length has a readable title and bottom Back on all four sizes but no Datum, Ball radius, six other numeric settings or navigation. The wide rectangle and round center have no painted task content. The signed datum is an editable calibration reference, not a live Z reading, proposed movement button or already determined length. Proposal 1: panel · accept | p_probe_length_datum | Inspect selected layout and gating through populated entry. Restore a plain growing body with editors left and fit-meet probe_preview right at 800×480. On the bar reserve a right action column; on round and micro stack the form before the diagram. Keep original number_input IDs, exact ranges, session updates and mm/min versus mm labels. | Prioritizes the reference used by the routine while retaining the diagram. Proposal 2: section · revise | p_probe_length_ball | Use noncollapsible Reference and Probe motion sections with gap small and rule false where grouping helps. Keep the two reference rows directly under the task title at micro size if the extra heading displaces Datum. Retain mm, mm/min, signs and any confirmed reference identity. | A noncollapsing section still generates a header, default rule and content gap. At 256×144 a Reference heading plus padding can leave no complete first editor. Proposal 3: scroll_area · revise | p_probe_length_error | Use a vertical fill scroll_area with an explicit 'Probe length settings' a11y.label, nonshrinking input rows, measured end clearance or fade false, and a visible scroll cue. Retain root_1_0_16 and its push after the eight editors. | The fixed 20-pixel fade may obscure Start uncertainty or Extra settings in the short layout. Proposal 4: footer · accept | root_1_0_17 | Place existing Back and Review actions in a fixed footer on roomy rectangles. Use a separate right action column on short bars and keep only Back at the narrow round bottom, with Review in the reachable body. Keep both original push targets and history semantics. | Makes the next decision distinct from editing and from execution. Proposal 5: empty_state · accept | probe_preview | Provide a small preview-only fallback when geometry is unavailable. Independently replace an actually filtered-out form with 'Probe length unavailable' and a confirmed reason. | Makes missing context diagnosable without inventing measurement data. Checks/uncertainties: Check Calibration's probe_length assignment before pushing probe_length.yaml, versus direct and mismatched context. Inspect the body and clipping geometry at 800×480, 640×172, 360 round and 256×144. | Exercise signed Datum −9999 to 9999 in hundredths, Ball radius 0.01–50, Search minimum 0.01 versus 0.1 adjustment, Feed 1–10000, Retract 0.1–100, signed Clearance Z, Depth and zero uncertainty. Preserve exact and canceled edits. | Check physical and keyboard navigation, swipe and wheel to initially offscreen fields, controlled return from probe_length_extra.yaml and review.yaml, resize and recovery. Review must navigate once, with no calibration or motion request. | Compare valid plan, absent projection and malformed/stale layers; distinguish unavailable calibration from missing artwork and verify necessary field names survive in both themes. | Datum frame, producer requirements, exact ancestor conditions and downstream denial/confirmation behavior are not supplied. The historical probe/leveling chart proposals lack measured data here.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
