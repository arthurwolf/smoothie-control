# Pocket centre — screen design history

**Source:** [pocket_centre.yaml](pocket_centre.yaml) · ID `probe-pocket-centre` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bc34e46cdb196cea4efbf91f6b4df7f05512ede71bb31027e58f22ca31265a95` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Pocket centre”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Pocket centre`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_pocket_centre_ball ?? 1`, `session.p_pocket_centre_travel ?? 15`, `session.p_pocket_centre_feed ?? 60`, `session.p_pocket_centre_retract ?? 2`, `session.p_pocket_centre_safe_z ?? 0`, `session.p_pocket_centre_depth ?? 4`, `session.p_pocket_centre_error ?? 3`, `session.p_pocket_centre_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/pocket_centre_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [pocket_centre_geometry.md](pocket_centre_geometry.md).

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

Catalogue case 595. Pocket centre's seven general inputs and proposed G system are absent from all four examples. Only the title and bottom Back appear, including on the empty 800×480 workspace and the broad center of the 360 circle. The operator arrives from pocket geometry; the width and height of that proposal should not be confused with a measured center. Proposal 1: panel · accept | probe_preview | Check resolved body visibility and measurement with a populated pocket routine, keeping final capability guards intact. Use a growing plain editor pane beside the existing guarded preview at 800×480. At 640×172 use paired fields and a right exit/action strip; on 256×144 and round stack the settings before the preview. Keep the form available independently of drawing lists. | Restores the useful first entry without depending on a generated image. Proposal 2: fieldset · revise | p_pocket_centre_safe_z | Group only signed Clearance Z and positive Depth in a plain small-gap fieldset, keeping Start uncertainty immediately following with its own mm label. Preserve its 0–100 range, all three 0.1 steps, and original change handlers. Identify a reference frame only when verified. | Start uncertainty is not documented as a Z coordinate or a Z-only parameter. A single Z group can imply an unsupported relationship. Proposal 3: select · revise | p_pocket_centre_system | Retain the existing integer 54–59 field with a clear Proposed work system label and G prefix. Trial a separately keyed controlled select only for verified supported items, guarded integer mappings and safe cancellation. Do not infer Active from the proposed frame. | The select requires a fixed option list and independent screen string state. Dynamic eligibility and synchronization with an in-progress numeric draft are not established. Proposal 4: scroll_area · revise | Review | Use a named vertical fill viewport with small gaps and full row heights. Disable fade or supply sufficient end clearance, keeping the original pushes and an outside exit. Verify a complete focused row and its label on the shallow micro layout. | The fade cannot detect the end of the form and can obscure a final action. Proposal 5: empty_state · accept | probe_preview | Substitute a small Preview unavailable state only for absent or invalid drawable pocket geometry. Preserve bounds and optional arrays; do not report a found centre from the planned drawing. | Clarifies whether the operator has a visual reference without claiming measurement success. Proposal 6: key_value · additional | probe_preview | In established pocket_centre context display a read-only Proposed dimensions pair from the resolved p_pocket_centre_width and p_pocket_centre_height values at hundredth precision with mm, alongside the wide preview or after primary fields on narrow views. | Confirms geometry handoff without duplicating an editor or implying a found location. Checks/uncertainties: Check Centres → pocket_centre_geometry.yaml → pocket_centre.yaml with unequal dimensions, direct entry and changed profile. | Exercise Search 0.01 minimum, negative Z, 0.1 depth, zero uncertainty and all frame choices. Verify keyboard, swipe, joystick, encoder and button traversal through pocket_centre_extra.yaml and review.yaml, Back and resize. No motion, frame change or recovery replay. | Coordinate reference, active-frame observation, producer currentness and actual populated layout remain unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
