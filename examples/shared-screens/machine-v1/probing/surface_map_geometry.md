# Surface map — screen design history

**Source:** [surface_map_geometry.yaml](surface_map_geometry.yaml) · ID `probe-surface-map-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4ba2a20400e8a3979cf3e90a44e04fdfcc9e46b01240cd89008092dacd430c21` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Surface map”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `container` (3), `line` (3), `set_state` (3), `text` (3), `button` (2), `number_input` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `segmented_control` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Surface map`, `Grid x · mm`, `Grid y · mm`, `Grid`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_surface_map_grid_x ?? 32`, `session.p_surface_map_grid_y ?? 24`, `choice`, `text(session.p_surface_map_grid ?? 5)`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/surface_map.yaml`.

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

Catalogue case 622. Surface map and lower Back are the only visible elements at 800×480, 360 round, 256×144 and 640×172. The two dimensions and Grid selector distinguish this stage from the subsequent setup screen but are absent from every capture. Three short 3/5/7 choices suit the existing segmented_control better than a dropdown or numeric sweep. No sampled heights exist in the excerpts to justify a histogram or leveling_heatmap; retain the plan projection. Proposal 1: panel · accept | probe_preview | Resolve the body selector and routine initialization before reflow. On eligible 800×480 roots use a plain growing row panel with an editor column and a separate labeled fit-meet canvas. On 640×172 protect the first editor and right Back rail before sizing the preview. Keep the child push to surface_map.yaml and do not condition editing on screen.preview. | Restores the map definition and lets operators compare the planned drawing without mistaking it for measured results. Proposal 2: stack · accept | grid | Use an equal-growth X/Y field row above the full-width segmented Grid control, switching to a column at measured narrow widths. Preserve centered contrasting number_input fields and the 0.01–9999 mm range. Retain choice and text(session.p_surface_map_grid ?? 5); guard the change mapping explicitly for 3, 5 and 7 rather than treating every unexpected key as 7. | Keeps all three decisions together and prevents an unrecognized selection becoming a different plan. Proposal 3: scroll_area · revise | root_1_0_5 | Use a labeled vertical fill viewport on compact roots with a visible overflow cue, measured canvas height and fixed Back. Verify physical scrolling beyond Probe settings or place the drawing before the final forward action. Use fade false if its bottom overlay masks the drawing or selected segment. | The last passive diagram follows the last focusable button; physical traversal to that button alone does not prove the diagram is readable. A fade is not a reliable end-of-list cue. Proposal 4: heading · accept | root_0 | Use Surface map grid as the geometry heading, centered on round, with a measured compact role on short roots. Keep the following page identified as Probe settings. | Makes the geometry-to-settings transition discernible without introducing a wizard. Proposal 5: empty_state · accept | probe_preview | When no validated drawing is available, show a small Planned preview unavailable message in the preview area alone. Keep valid optional layers drawable and never generate a zero-height mesh from the grid selection. | Explains the blank drawing honestly while preserving editing. Proposal 6: label · additional | grid | Retain the segmented_control's accessible label Grid and add a visible Grid caption above its full-width row. Keep literal item keys, text(session.p_surface_map_grid ?? 5) and the existing choice bind; apply only recognized numeric changes. | The expansion draws the three buttons and highlight but no group caption. A visible label distinguishes the numeric choice from X/Y dimensions. Checks/uncertainties: Check intended entry and direct entry with matching, missing and stale routine context across all eleven consumers. Inspect actual selected roots and both panel layers before attributing the blank body to clipping. | Test Grid X/Y defaults 32/24, independent 0.01–9999 mm edits, zero rejection and unequal dimensions. Exercise all selector keys, default 5, invalid restored states, reselect and change without a catch-all conversion. | At 800×480 check field alignment and preview. At 640×172 reserve the first action and Back. Check 144p and round focus reveal, translations, hints and selection versus focus in both themes. | Test touch swipes, wheel, keyboard, rotary, joystick and buttons; push surface_map.yaml and return with the same choice, drafts and scroll. No command on selection or navigation. | Inspect partial, absent, malformed and oversized projected contact, path and face arrays, never a synthetic flat mesh. | The physical meaning of the grid identifier, initialization/refresh of the preview and actual painted body bounds remain unknown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
