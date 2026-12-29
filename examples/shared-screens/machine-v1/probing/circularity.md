# Circularity — screen design history

**Source:** [circularity.yaml](circularity.yaml) · ID `probe-circularity` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a70e90283d7036a41f9b9aab10b666a364c49971709eb175ff8210f3ed773152` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Circularity”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `text` (8), `number_input` (7), `set_state` (7), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Circularity`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_circularity_ball ?? 1`, `session.p_circularity_travel ?? 15`, `session.p_circularity_feed ?? 60`, `session.p_circularity_retract ?? 2`, `session.p_circularity_safe_z ?? 0`, `session.p_circularity_depth ?? 4`, `session.p_circularity_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/circularity_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [circularity_geometry.md](circularity_geometry.md).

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

Catalogue case 555. Circularity has a bottom Back button and an entirely blank body on 800×480, 640×172 and 256×144; the 360-round view also leaves the central band empty. Unlike the group menus, body space appears reserved. Missing screen.preview data could explain an empty drawing, not by itself seven absent fields and both links. This is the settings stage after geometry. Proposal 1: panel · accept | probe_preview | Check the circularity geometry → probe settings push, selected root and guards. Allocate a growing form pane and fit-meet canvas pane side by side at 800×480. On the short bar reserve right-side Back/Review when measured fit allows; stack preview after rows on round and micro. Retain the title with a short probe-settings qualifier and do not gate the editor on drawing arrays. | Restores the editor and keeps the visual plan available for comparison where practical. Proposal 2: key_value · revise | probe_preview | Use a literal 'Planned geometry' key_value label and bindings.value summarizing the validated diameter and sample count with the same effective defaults as the geometry editor only in an established circularity flow. Keep invalid or unestablished context explicit. Place beside the preview on wide panels and after the primary fields on short panels. | The geometry editor supplies binding fallbacks of 22 mm and 8 samples, but its push does not explicitly initialize either session key. A null key alone cannot distinguish an untouched default from missing workflow context. Proposal 3: scroll_area · accept | p_circularity_ball | Use one labeled vertical fill region with readable centered exact fields and permanent units, preserving all seven state updates. Keep Extra settings and Review separate and reachable without hidden gestures. Fix Back outside overflow. | Makes the full form traversable and retains the original review-first workflow. Proposal 4: empty_state · revise | probe_preview | Determine the producer's required projection data and draft association. Use a small actionless empty_state only in the preview region when no usable current plan exists; distinguish pending from unavailable if supported. Preserve all repeat guards and suppress misleading partial or stale output. | The guards independently skip malformed drawing arrays and carry no proof of plan completeness or freshness. Proposal 5: footer · additional | root_1_0_15 | At 800×480 retain the original Review and Back buttons in a labeled medium footer actions slot outside the form. Keep Extra settings in flow. Preserve separate labeled side actions on the bar and one chord-safe Back on the circle. | Makes the forward decision visible without converting Review into execution or adding wizard navigation. Checks/uncertainties: Follow Inspection → circularity_geometry → circularity, including untouched defaults and edited 8/12/16 samples. Check whether the 48-number path cap suppresses a path longer than 12 segments independently of contacts. | Exercise radius 0.01–50, Search 0.01–500 with 0.1 increments, Feed 1–10000, signed Z and zero uncertainty. Verify exact draft handoff. | Test swipe, physical focus, keyboard entry, resize and return from circularity_extra.yaml and review.yaml. Check changed controller context requires renewed review and no request is replayed. | No usable projection fixture, provider freshness contract, selected body layout or Review implementation is supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
