# Surface map — screen design history

**Source:** [surface_map.yaml](surface_map.yaml) · ID `probe-surface-map` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cd2cad6efc900709d519ef9d47d5f4a5752797fab26aa521273498a6271061a6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Surface map”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `text` (8), `number_input` (7), `set_state` (7), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Surface map`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_surface_map_ball ?? 1`, `session.p_surface_map_travel ?? 15`, `session.p_surface_map_feed ?? 60`, `session.p_surface_map_retract ?? 2`, `session.p_surface_map_safe_z ?? 0`, `session.p_surface_map_depth ?? 4`, `session.p_surface_map_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/surface_map_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [surface_map_geometry.md](surface_map_geometry.md).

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

Catalogue case 620. The simulated Surface map setup has only its heading and bottom Back on 800×480, 360 round, 256×144 and 640×172. Its appearance matches the geometry predecessor despite a different task. The authored motion inputs and both onward buttons are missing. A map label does not establish a measured mesh: the historical leveling_heatmap proposals require a flat height series, known orientation and dimensions. The preview contacts are projected XY pairs, not heights. Proposal 1: scroll_area · revise | p_surface_map_ball | Trace the surface_map_geometry.yaml push and resolve body visibility and bounds. Use a labeled vertical fill scroll_area with small gaps, nonshrinking labeled field shells and fade false wherever it compromises the last row. Preserve Ball radius through Start uncertainty, all draft handlers and surface_map_extra.yaml. | The default fade covers a fixed strip at the bottom and does not express whether content remains. Missing preview data should never suppress the seven exact inputs. Proposal 2: panel · accept | probe_preview | Use a growing plain row panel at 800×480 with editor and independently measured 120:100 fit-meet preview. At 640×172 reserve right-side actions, allowing a separate preview only when legible. At 256×144 and 360 round place the drawing after editors in the same scroll flow. Label it Planned map rather than measured results. | Shows planned coverage without compromising exact entry or implying completed probing. Proposal 3: key_value · revise | probe_preview | Use one or two bounded key_value pairs for Draft grid and Grid choice, using the validated same-routine effective dimensions in mm and the recognized 3/5/7 identifier. Use layout_mode stacked where needed. Mark missing context or invalid choices separately, with no inferred point count or fabricated result. | The upstream defaults 32, 24 and 5 may be effective without explicit session writes. Raw absence does not necessarily mean a missing grid. Proposal 4: heading · accept | root_0 | Use Probe settings as the step label with Surface map context, compact and centered on round. Keep the routine identifiable when unavailable. | Differentiates the transition from geometry without adding a multistep control. Proposal 5: empty_state · accept | probe_preview | When validated drawing data is unavailable, replace only the preview with Preview unavailable. Keep optional absent layers permissible; distinguish stale or invalid geometry from a supported empty plan using producer information. | Provides an honest explanation instead of a blank pane or a fabricated flat mesh. Proposal 6: footer · revise | root_1_0_15 | Use a labeled footer on fitting rectangles with explicit Back and Review hit minima and the original activate actions. Reserve a fixed right column on 640×172. On round and cramped 144p layouts keep Back separate and place Review at the end of the continuous body. | A fixed footer must be sized after its nonshrinking actions and padding expand; small width is not guaranteed by the component name. Checks/uncertainties: Check direct and geometry-origin entry at all sizes and across callers. Compare the selected root, first complete editor and actual diagram bounds with populated simulation data. | Exercise grid choices 3, 5, 7, missing defaults and invalid stored IDs, independent X/Y decimals, radius 0.01, Search minimum and step, signed clearance and zero uncertainty. | Test touch, wheel and physical offscreen focus, Extra settings and Review return, edit cancellation, resize and changed controller identity. No motion or check request on navigation. | Check malformed arrays, legitimate absent optional layers and stale map geometry; verify Planned map never appears as measured coverage. | No producer validity signal, map choice semantics beyond its numeric ID, populated form or actual controller result history is demonstrated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
