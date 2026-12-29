# Box centre — screen design history

**Source:** [box_centre.yaml](box_centre.yaml) · ID `probe-box-centre` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5d183cd25401a51e5fb00890093683f6aa2b832050e3b813c457c727b96e5723` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Box centre”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Box centre`, `Spacing · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_box_centre_spacing ?? 10`, `session.p_box_centre_ball ?? 1`, `session.p_box_centre_travel ?? 15`, `session.p_box_centre_feed ?? 60`, `session.p_box_centre_retract ?? 2`, `session.p_box_centre_safe_z ?? 0`, `session.p_box_centre_depth ?? 4`, `session.p_box_centre_error ?? 3`, `session.p_box_centre_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/box_centre_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [centres.md](centres.md).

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

Catalogue case 549. At all four simulated geometries Box centre presents just its title and a bottom Back. The 800×480 body should accommodate a form/plan comparison, the 360 circle offers a useful central band, and both 256×144 and 640×172 need first-field priority. None shows Spacing or the other eight numeric settings. The source makes Spacing the box-specific decision, constrained to 5–12 mm with a default of 10. It must not be confused with probe ball radius, travel or an observed box size. The supplied diagram is an operation-specific planned projection, not a bed mesh or measured-center result. Proposal 1: panel · accept | probe_preview | Trace Centres → box_centre with session.probe_routine set before the push. Inspect body guards and measured bounds. Use a growing row panel at 800×480 with a form region and fit-meet preview; reserve a right Back/action column on 640×172 and stack the drawing after fields on round and micro variants. Do not require preview arrays for form visibility. | Restores the box-specific first edit and makes wide space useful for checking geometry. Proposal 2: scroll_area · accept | p_box_centre_spacing | Use one vertical fill viewport for all full-height labeled settings, keeping exact contrast-filled fields and original event bindings. Maintain direct Extra settings and Review pushes, fixed outside where practical; keep Back separate and fixed. | Provides an uninterrupted editing and return path without shrinking nine controls into one view. Proposal 3: stepper_input · revise | p_box_centre_spacing | Restore and measure the original exact p_box_centre_spacing field first. Trial a nonwrapping supplemental stepper only on a roomy root if it improves one-step corrections. Bind to the validated session value with default 10, use a separate numeric screen key and change action writing the same session field; avoid divergence during unfinished exact edits. | The exact Spacing input already offers step 1 and direct entry; stepper_input introduces a second draft display and clamps even an invalid external value. A benefit is not demonstrated by a blank render. Proposal 4: select · revise | p_box_centre_system | Preserve p_box_centre_system number_input, default 54 and bounds 54–59 step 1. If supplementing with a picker, give six literal G-prefixed choices, a controlled string key and explicit validated integer change mapping. Keep the active observation separate and never issue a coordinate-system command. | A select-only replacement loses required exact entry and changes numeric session semantics unless independently synchronized. Proposal 5: empty_state · accept | probe_preview | Use a small local Preview unavailable state for a confirmed absent box projection. Preserve the guarded canvas and show a separate task-specific empty state only if actual routine filtering removes all actions. | Separates missing visualization from missing capability instead of leaving only Back. Checks/uncertainties: Verify the actual Centres caller and routine assignment before the push. Check eligibility, rendered ancestor dimensions, available Back and a populated plan across all shared families. | Test spacing 5–12, radius 0.01–50, travel 0.01–500 step 0.1, feed 1–10000, retract, signed clearance, depth, zero uncertainty and every frame. Preserve all original keys and defaults. | Reach Extra settings and Review by swipe, wheel, joystick, encoder and buttons; retain valid draft, focus and scroll on Back, resize and controller recovery. | Validate canvas layer limits and correspondence to the current box draft, including missing decoration, malformed contacts and stale prior routine. No request on editing or navigation. | The entry path, actual provider filters, projected box requirements and the cause of absent controls are not evidenced.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
