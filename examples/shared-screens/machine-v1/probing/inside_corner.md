# Inside corner — screen design history

**Source:** [inside_corner.yaml](inside_corner.yaml) · ID `probe-inside-corner` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d18499beff8c5928b622fe83d39603fa16792c28460297d5bdea679deccddd0b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Inside corner”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Inside corner`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_inside_corner_ball ?? 1`, `session.p_inside_corner_travel ?? 15`, `session.p_inside_corner_feed ?? 60`, `session.p_inside_corner_retract ?? 2`, `session.p_inside_corner_safe_z ?? 0`, `session.p_inside_corner_depth ?? 4`, `session.p_inside_corner_error ?? 3`, `session.p_inside_corner_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/inside_corner_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [inside_corner_geometry.md](inside_corner_geometry.md).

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

Catalogue case 577. Inside corner and bottom Back are visible but the 800×480 central region, 360-round middle and short 256×144 and 640×172 bodies contain no form. From Corners the source routes first to geometry, so width, height and chosen approach are relevant context. The eight settings here include a target work system; they do not themselves change it. Proposal 1: panel · accept | probe_preview | Trace why the selected body is absent. Restore a growing plain editor region and a separate meet-fit corner preview at 800×480. Reserve a right action area on 640×172; put fields and essential routes ahead of the drawing in one column on micro and round. | Uses the empty space for both parameter editing and geometric context without tying editor availability to drawing data. Proposal 2: scroll_area · accept | p_inside_corner_ball | Provide a labeled vertical fill viewport with a visible scroll affordance for original numeric rows, target choice and Extra settings. Preserve steps, exact editing, session keys and contrasting centered fields. | Ensures all eight settings remain reachable with usable hit boxes. Proposal 3: select · revise | p_inside_corner_system | Retain p_inside_corner_system and its current 54–59 integer change handler. Label it Proposed work system and show the G prefix clearly. Trial a separately keyed controlled select only for verified fixed supported sets, explicitly mapping each valid key back to an integer with conditional change actions. Keep invalid values explicit and cancel without overwriting the numeric draft. | The six-item select uses a separate string choice and static option flags. It cannot automatically preserve exact numeric editing, handle arbitrary profile filtering or render an invalid nonmatching key as a useful message. Proposal 4: key_value · revise | p_inside_corner_system | Use a literal Active work system pair only with an independently verified live binding. Distinguish stale and missing values in place; never seed the active display from session.p_inside_corner_system or its default. | Active work-system telemetry and freshness are not demonstrated by these nodes. Proposal 5: fieldset · accept | p_inside_corner_safe_z | Use a plain compact Z settings group retaining the signed Clearance Z · mm input and positive Depth · mm input with their separate limits. Specify coordinate frame only after confirming it. | Clarifies that clearing and probing depth are different settings rather than a continuous range. Proposal 6: empty_state · accept | probe_preview | Use a small local Preview unavailable state when no usable corner drawing exists. Keep existing repeat guards and require the provider to supply the actual orientation rather than infer it from title or defaults. | Avoids a misleading blank or stale orientation display. Proposal 7: footer · accept | root_1_0_17 | Keep separate Back and Review footer actions where they fit; on the bar use the right action area and on round/micro retain Back outside the body with Review in flow after Extra settings if needed. | Makes the next decision accessible without displacing required inputs. Proposal 8: key_value · additional | probe_preview | In established inside_corner context use an Approach pair mapping the validated p_inside_corner_side 0–3 to the original signed X/Y labels. Keep it by the wide preview or before the in-flow drawing on small panels. Leave invalid context explicit. | Preserves the chosen direction across the geometry-to-settings transition even when the illustration is unavailable. Checks/uncertainties: Test four approaches and different width/height values carried from inside_corner_geometry.yaml. Ensure the diagram matches the selected internal approach and is not recycled from outside corner. | Check radius, minimum Search, feed units, Clearance Z ±9999 and Depth 0.1–500; preserve signed edits and target through inside_corner_extra.yaml and review.yaml. | Check touch, wheel, keyboard, rotary, joystick and button focus reveal, bar rails and round chords. Verify no WCS activation, motion or automatic reactivation after controller changes. | Actual frame reference, WCS capabilities, projection currentness and populated ancestor layout remain unknown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
