# Feature distance — screen design history

**Source:** [feature_distance_geometry.yaml](feature_distance_geometry.yaml) · ID `probe-feature-distance-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `938629fa3f7584443fc8b2dbee1d50b37e9cfd90461779d4450776c9ee671046` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Feature distance”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `text` (4), `container` (3), `line` (3), `number_input` (3), `set_state` (3), `button` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Feature distance`, `Pitch diameter · mm`, `Hole diameter · mm`, `First angle · °`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_feature_distance_pitch ?? 24`, `session.p_feature_distance_hole ?? 9`, `session.p_feature_distance_first_angle ?? 8`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/feature_distance.yaml`.

Direct incoming source references (1, not a reachability claim): [inspection.md](inspection.md).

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

Catalogue case 572. The current Feature distance geometry and settings views are visually indistinguishable: heading and bottom Back only on 800×480, 640×172, 256×144 and 360 round. The round heading already consumes two lines. The authored task is entering two different diameters and a signed starting angle before navigating, not selecting or measuring a stored pattern. Proposal 1: heading · accept | root_0 | Use a stage-specific Feature distance geometry heading; on round center the title within measured chords and use a compact distinct Geometry subtitle only if it fits. Keep the bar title short. | Clarifies which fields belong here versus the next settings route. Proposal 2: panel · accept | probe_preview | Trace why the body is absent. Allocate a growing editor column beside the meet-fit illustration on 800×480. At 640×172 try compact geometry rows and right actions. On circle and micro place the editable values before the preview. | Uses wide space for the hole pattern while prioritizing exact dimensions everywhere. Proposal 3: fieldset · accept | p_feature_distance_pitch | Use a plain small-gap Diameters group containing the original Pitch diameter · mm and Hole diameter · mm fields. Give equal width when readable, stack otherwise; retain 6–200 and 1–30 respectively at 0.1 mm. Keep First angle · ° separate. | Prevents confusing hole dimensions with pitch while avoiding an invented ordering rule. Proposal 4: scroll_area · revise | root_1_0_6 | Use a labeled vertical fill viewport within a bounded column, with nonshrinking editor rows, then Probe settings and the passive preview. Keep Back outside; avoid the fixed fade over the last control. Reserve enough height for the two-line round title without another introductory legend on micro. | Using content sizing for the entire constrained form can leave the body dependent on natural canvas and row measurement rather than available height. Proposal 5: empty_state · accept | probe_preview | Show a local small Preview unavailable state if the feature preview has no valid drawable content. Keep size/divisibility checks and avoid generating fictitious holes or contacts. | Distinguishes missing illustration from unavailable geometry entry. Checks/uncertainties: Check Inspection's feature_distance initialization followed by the geometry push, then the original feature_distance.yaml push once. The forward action must not measure, alter a coordinate system or skip Review. | Test pitch 6, 24 and 200 mm and hole 1, 9 and 30 mm, both at 0.1; test first angle −360, 0, 8 and 360 without normalization. Compare mixed extremes against established validation only. | Inspect 800×480 paired fields and illustration, 640×172 rail and first pair, and micro/round continuous focus reveal. Test touch scroll, wheel, arrows, joystick, encoder, two buttons and keyboard entry; restore each draft and focus after Back and resizing. | Verify valid current pattern data, optional empty layers, malformed holes and out-of-date contacts after diameter changes. Do not infer hole count from a menu schematic. | The input defaults are known, but cross-field constraints, actual projection validity and selected parent layout are not.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
