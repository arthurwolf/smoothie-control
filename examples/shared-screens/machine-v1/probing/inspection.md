# Inspection — screen design history

**Source:** [inspection.yaml](inspection.yaml) · ID `probe-inspection` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a8c35d4a371b9b63cdf38fba24f7e3d3bf192ba2a931a3a7ea5c87d18aa9ac8c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Inspection”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (30), `line` (29), `container` (12), `button` (11), `canvas` (10), `navigate` (10), `set_state` (10), `back` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Inspection`, `Feature distance`, `pattern`, `Three-point circle`, `boss`, `Partial arc`, `arc`, `Bolt circle`, `Circularity`, `Taper`, `taper`, `Surface map`, `grid`, `Stock envelope`, `box`, `Part presence`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/feature_distance_geometry.yaml`, `shared/machine-v1/probing/three_point_circle.yaml`, `shared/machine-v1/probing/partial_arc_geometry.yaml`, `shared/machine-v1/probing/bolt_circle_geometry.yaml`, `shared/machine-v1/probing/circularity_geometry.yaml`, `shared/machine-v1/probing/taper_geometry.yaml`, `shared/machine-v1/probing/surface_map_geometry.yaml`, `shared/machine-v1/probing/stock_envelope.yaml`, `shared/machine-v1/probing/part_presence.yaml`, `shared/machine-v1/probing/displacement.yaml`.

Direct incoming source references (1, not a reachability claim): [groups.md](groups.md).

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

Catalogue case 580. Inspection and top Back are the only visible controls on 800×480, 360 round, 256×144 and 640×172. None of ten authored destinations appears. The source includes several ring-like schematics whose differences matter: Three-point circle has no three explicit contacts, while Feature distance depicts four marks. These are navigation illustrations, not sampled inspection results. Proposal 1: panel · accept | Feature distance | Inspect the actual routine-menu parent and final capability filters, not just the merged button facts. Give the eligible body positive growth and small padding. At 800×480 try five equal rows of two choices; at 640×172 use two columns with a fixed right Back strip. Use one column at 256×144 and inside the 360 round safe area. Reserve Back outside the list. | Makes the first useful decision visible and uses the otherwise empty width without inventing destinations. Proposal 2: stack · revise | picture_feature_distance | Use measured row stacks for caption and 52:44 trailing picture with a clearly defined full-action hit layer or a bounded visible button whose separate picture is unequivocally passive. Keep accessible names and one focus stop. Verify distinct drawings for Three-point circle, Partial arc, Bolt circle and Circularity rather than reusing a generic ring. | A stack only places siblings. It does not enlarge the button over its canvas, and a passive picture on an apparently shared tile can create an unexpected dead area. Proposal 3: scroll_area · revise | Displacement | Use one vertical fill viewport with a11y.label 'Inspection routines', nonshrinking rows, an unobscured end cue and the original ordered set_state and push action pairs. Use fade false if the 20-pixel gradient hides the final choice. | A fixed fade can obscure Displacement at the end and the original routine keys and route suffixes cannot safely be inferred from captions. Proposal 4: empty_state · accept | Inspection | Replace the menu only when the final eligible set is truly empty, using a compact No inspection routines title and a verified profile-specific reason where available. Retain Inspection and Back. Do not use the blank screenshot alone as the predicate. | Distinguishes deliberate unavailability from a broken layout. Checks/uncertainties: Check the incoming probing.inspection predicate, remaining body filters, and zero, one, odd and ten routes on each actual selected layout. A sole-link bypass must preserve initialization and return history. | Check feature_distance, partial_arc, bolt_circle, circularity, taper and surface_map push their *_geometry.yaml destinations; three_point_circle, stock_envelope, part_presence and displacement use direct matching YAMLs. Each sets probe_routine first and sends no probe request. | Measure five wide rows, bar columns and translated Three-point circle with hint gutters. Exercise swipe versus tap, wheel, keyboard, encoder, joystick and buttons to Displacement; restore focus and scroll on return. | Do not substitute a heatmap or histogram for Surface map navigation: no mesh or binned result data is supplied. | The inner eligibility predicates, actual painted diagram bounds and absent artwork for some destinations cannot be verified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
