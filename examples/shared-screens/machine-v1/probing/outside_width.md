# Outside width — screen design history

**Source:** [outside_width.yaml](outside_width.yaml) · ID `probe-outside-width` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `263d513b008fc5ca039e15b97e5dda3dffb4b84cb63bfb8d0771c71168a894d8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Outside width”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `line` (13), `circle` (11), `set_state` (11), `text` (11), `number_input` (9), `repeat` (8), `button` (5), `container` (5), `rect` (4), `canvas` (3), `navigate` (2), `back` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Outside width`, `Across`, `(session.p_outside_width_across ?? 0) == 0 ? "✓ X" : "X"`, `box`, `(session.p_outside_width_across ?? 0) == 1 ? "✓ Y" : "Y"`, `Spacing · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`.
- Addressable binding references (sample): `(session.p_outside_width_across ?? 0) == 0 ? "✓ X" : "X"`, `(session.p_outside_width_across ?? 0) == 1 ? "✓ Y" : "Y"`, `session.p_outside_width_spacing ?? 10`, `session.p_outside_width_ball ?? 1`, `session.p_outside_width_travel ?? 15`, `session.p_outside_width_feed ?? 60`, `session.p_outside_width_retract ?? 2`, `session.p_outside_width_safe_z ?? 0`, `session.p_outside_width_depth ?? 4`, `session.p_outside_width_error ?? 3`, `session.p_outside_width_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/outside_width_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 588. Outside width shows only the title and bottom Back across 800×480, 640×172, 256×144 and 360 round. Source provides an Across X/Y decision, Spacing, seven general numeric parameters and a proposed work system. The two small drawings differ only in tip position, not an explicit width axis. They should not determine axis meaning. Proposal 1: panel · accept | probe_preview | Resolve parent visibility and actual variant with populated width context. At 800×480 allocate growing form and guarded preview columns; at 640×172 preserve width for the axis/spacing pair and a right exit strip. Stack content inside the 360 chord and 256×144 viewport. Keep the form independent of preview data. | Restores the essential first choice before secondary controls and visualization. Proposal 2: segmented_control · revise | Across | Keep the visible Across caption. Use literal X and Y items, a dedicated screen bind, controlled value mapping only numeric 0/1 to the corresponding keys, with default 0 only when absent, and guarded change actions storing the matching integer. Handle invalid restored choices explicitly. Retain the original diagrammed controls if a separate verified illustration cannot convey both axes or selection contrast is insufficient. | The segmented label is not painted. Empty selection defaults to the first segment, and the template cannot host the existing canvases or prove a particular axis is available. Proposal 3: select · revise | p_outside_width_system | Keep the original 54–59 integer editor with a visible G prefix and Proposed work system label. Offer a controlled select only if the supported set is proven, using explicit valid-key mappings and avoiding conflicting active edits. Do not infer the active system. | The static selector duplicates an exact numeric identifier and does not provide dynamic per-option eligibility. Proposal 4: scroll_area · revise | Review | Use a named fill viewport with full-height rows, unobscured end cues and reserved Back. Keep original outside_width_extra.yaml and review.yaml pushes, with Review fixed only where measured fit allows. | The 20-pixel fade can mask a lower field on the 144-pixel panel. Proposal 5: empty_state · accept | probe_preview | Show a compact actionless Preview unavailable state only for missing or invalid drawable width geometry. Keep the existing stride guards and do not display stale imagery for the other axis. | Distinguishes missing visualization from validated width measurement data. Checks/uncertainties: Follow Centres → outside_width.yaml. Check X, Y, missing, invalid and unsupported axes without silently substituting Y or dispatching motion. | Test every spacing value and default 10, radius, Search 0.01, signed clearance and numeric G54–G59. Confirm correct draft preview and Review handoff. | Check touch, wheel, keyboard and physical selection versus focus, round signs, micro labels, bar actions, Back/resize restoration and interrupted recovery with no automatic request. | The source of axis-specific geometry, active WCS, controller restrictions and actual form visibility are not supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
