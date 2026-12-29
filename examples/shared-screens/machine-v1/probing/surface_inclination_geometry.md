# Surface inclination — screen design history

**Source:** [surface_inclination_geometry.yaml](surface_inclination_geometry.yaml) · ID `probe-surface-inclination-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4a8c320dc608790c3975b124c35ae08a9312556082d5dc647950113ece0fa477` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Surface inclination”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `container` (3), `line` (3), `text` (3), `button` (2), `number_input` (2), `set_state` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Surface inclination`, `Grid x · mm`, `Grid y · mm`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_surface_inclination_grid_x ?? 32`, `session.p_surface_inclination_grid_y ?? 24`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/surface_inclination.yaml`.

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

Catalogue case 619. At all four sizes Surface inclination is visible with bottom Back, but neither Grid x nor Grid y appears. The title occupies two lines on the 360 circle; 256×144 has little vertical space between title and exit, while 800×480 has ample room for a measured editor/preview split. The two independent positive millimetre drafts justify the screen even though Probe settings is its sole onward action. The plan is not a leveling mesh. Proposal 1: panel · accept | probe_preview | Trace the actual geometry entry and eligibility with a populated inclination fixture. For eligible 800×480 roots use a growing plain row panel with a measured editor column and fit-meet preview column; center the two-field group when it fits. At 640×172 allocate editor space before the drawing and a right Back rail. Keep the Probe settings button in the editor group, preserving its push to surface_inclination.yaml. | Makes geometry and destination visible together; avoids treating a missing drawing as an unavailable form. Proposal 2: stack · accept | p_surface_inclination_grid_x | Place labeled X and Y exact number_input pairs in a row stack with equal grow 1, basis 0 on their shells and a small gap where measured widths allow. Use a column on insufficient chords. Keep persistent Grid X · mm and Grid Y · mm labels, contrasting centered fields and the existing separate session bindings and 0.01 step. | Enables direct X/Y comparison and prevents accidentally swapping values without extra controls. Proposal 3: scroll_area · revise | root_1_0_4 | Use a labeled vertical fill scroll_area with small gaps on overflowing roots, retaining the two field pairs and Probe settings. Fit the schematic in a measured region of the same flow without a nested scroller; verify physical reading access beyond the last focus stop or place the diagram before the forward button. Disable fade when it obscures content. | The 20 px fade is unconditional and can cover the final drawing edge; a passive canvas after the last button may also be unreachable to focus-only input. Proposal 4: heading · accept | root_0 | Identify the geometry task as Inclination grid, retaining Surface inclination as full routine context where space permits. Center the short version on round; distinguish the following Probe settings heading. | Makes each step recognizable without a wizard bar. Proposal 5: empty_state · accept | probe_preview | Use a small Preview unavailable fallback only for a confirmed undrawable preview; retain the guarded triangle, path and contact logic and do not infer a measured surface. Keep valid editors present in either state. | Explains missing geometry without inventing grid points or losing inputs. Proposal 6: label · additional | probe_preview | Where a usable projection exists, place a concise Planned grid caption above it and give the canvas an accessible name identifying the inclination proposal. Do not add an indicator for measured heights. | The same generic canvas vocabulary is used by several probing routines; a short caption distinguishes the proposed grid from actual readings. Checks/uncertainties: Compare route initialization with direct entry across the shared profiles. Inspect the actual expanded panel.content and cell bounds, not merely the growing outer node. | Test Grid X and Grid Y independently at 0.01, 9999, unequal decimals and rejected zero. Preserve fallbacks 32/24 and separate screen.draft_p_surface_inclination_grid_x/y writes. | At 800×480 check aligned peers and the 120:100 fit-meet drawing. At 640×172 protect the first complete editor beside Back. At 256×144 and 360 round check labels, unit and digit fit, chord clearance and scroll reachability. | Exercise touch drag, wheel, real keyboard entry and rotary, joystick and two-button selection of Probe settings; verify one push to surface_inclination.yaml, correct return focus and no request. | Compare empty, partial, stale, malformed and valid supplied projection layers in both themes. | The input defaults are documented, but their propagation, the projected grid origin and the actual cause of the blank body are not demonstrated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
