# Feature distance — screen design history

**Source:** [feature_distance.yaml](feature_distance.yaml) · ID `probe-feature-distance` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e2feaa90130f0cea7e136b05a8db028babe56797e2d701383aaf97aba88552c4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Feature distance”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `text` (8), `number_input` (7), `set_state` (7), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Feature distance`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_feature_distance_ball ?? 1`, `session.p_feature_distance_travel ?? 15`, `session.p_feature_distance_feed ?? 60`, `session.p_feature_distance_retract ?? 2`, `session.p_feature_distance_safe_z ?? 0`, `session.p_feature_distance_depth ?? 4`, `session.p_feature_distance_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/feature_distance_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [feature_distance_geometry.md](feature_distance_geometry.md).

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

Catalogue case 570. Feature distance is readable but wraps onto two left-aligned lines on the 360 circle. The 800×480, 640×172 and 256×144 rectangles show a single title and bottom Back, with no settings, drawing or Review. The upstream geometry route supplies proposed pattern dimensions, not a measured distance or proof that a part exists. Proposal 1: heading · accept | root_0 | Retain Feature distance context and identify Probe settings. On 360 round center the measured two-line title or use a compact level that fits the chord; do not add a separate introductory heading. | Distinguishes settings from the preceding geometry view while recovering usable height. Proposal 2: key_value · revise | probe_preview | In verified feature_distance context use three literal key_value labels and bindings.value derived from the same resolved p_feature_distance_pitch, p_feature_distance_hole and p_feature_distance_first_angle settings, with appropriate precision and units. Mark unestablished or invalid geometry explicitly. Keep the summary by the preview on wide panels, after essential inputs on micro. | The geometry fields' fallbacks of 24 mm, 9 mm and 8° may be displayed without ever writing session values. A readout based only on raw session presence could misreport both defaults and direct entry. Proposal 3: panel · accept | probe_preview | Inspect the body eligibility and selected layout. Restore the form independently of the canvas; use a growing editor and meet-fit illustration side by side on 800×480, and short-bar right actions. Put illustration in flow after form on round/micro. | Reclaims the empty center for the actual setup rather than a blank graphic. Proposal 4: scroll_area · accept | p_feature_distance_ball | Use one labeled vertical fill viewport for the existing exact Ball radius through Start uncertainty fields and Extra settings. Provide distinct input fill, persistent unit labels and centered signed numbers, with a visible overflow cue. | Maintains exact entry and keeps all fields reachable on 144-pixel and round panels. Proposal 5: empty_state · accept | probe_preview | Use a small local 'Preview unavailable' state when the producer yields no usable illustration; keep existing guard limits. Show a separate verified eligibility reason only if the entire task is unavailable. | Avoids implying the operation itself is impossible because its preview is missing. Proposal 6: footer · accept | root_1_0_15 | On the large rectangle put Back and Review in a fixed footer; on short bars use the side region, and on round/micro keep Back outside the list with Review after Extra settings if both cannot fit. | Provides a visible forward path without a floating action obscuring the form. Checks/uncertainties: Trace Inspection → feature_distance_geometry.yaml → feature_distance.yaml with untouched and changed values. Verify the normal routine key and that denied or missing context cannot reuse another routine's geometry. | Compare actual form and drawing bounds, first reachable Ball radius on 256×144, two-line round heading, 640×172 right-side actions, and 800×480 parallel groups. | Check radius 0.01–50 mm, Search 0.01–500 at step 0.1, Feed 1–10000 mm/min, positive retract and depth, negative Z and zero uncertainty. Exercise invalid entry, keyboard input, cancel, swipe, wheel and physical navigation. | Verify feature_distance_extra.yaml and review.yaml push once, Back restores focus and draft, and recovery requires new review after context changes. Test valid holes and contacts, incomplete paths and stale projections without showing a result. | The drawing producer, context-validity mechanism, actual eligibility and Review behavior are not supplied. No series or measured feature dataset supports chart adoption.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
