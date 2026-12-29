# Taper — screen design history

**Source:** [taper.yaml](taper.yaml) · ID `probe-taper` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d24516e35f8dd8c0c85ca26354ab6afb739b5ee2e782e85d6af69b8109002114` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Taper”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `text` (8), `number_input` (7), `set_state` (7), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Taper`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_taper_ball ?? 1`, `session.p_taper_travel ?? 15`, `session.p_taper_feed ?? 60`, `session.p_taper_retract ?? 2`, `session.p_taper_safe_z ?? 0`, `session.p_taper_depth ?? 4`, `session.p_taper_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/taper_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [taper_geometry.md](taper_geometry.md).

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

Catalogue case 624. Taper is a short single-line upper heading on all supplied views. Bottom Back remains visible, but the broad 800×480 center, round middle and short rectangular bodies contain neither radius nor the other six setup editors. The geometry route paints the same heading despite owning Diameter and Level separately. A draft Level is not the probe Depth, a calculated slope or a controller observation. Proposal 1: scroll_area · accept | p_taper_ball | Trace the taper_geometry Probe settings push and selected root with the required routine context. Restore eligible Ball radius, Search, Feed, Retract, Clearance Z, Depth, Start uncertainty and Extra settings in one vertical fill scroll_area, preserving exact editors and numeric draft bindings. Use persistent unit labels, contrasting centered entry fields, small gaps and a scroll cue. | Restores operator access rather than merely styling the empty shell; no field needs paging. Proposal 2: panel · accept | probe_preview | At 800×480 put the bounded form and fit-meet taper preview in a plain growing row panel, reserving a minimum editor width. At 640×172 prioritize editor and right-side actions; put the drawing in the scrolling content when necessary, as on round and 144p. Keep preview guards separate from form eligibility. | Allows visual comparison on wide workspaces without suppressing the form on compact ones. Proposal 3: heading · accept | root_0 | Use Taper probe settings or a compact centered Taper settings heading, corresponding to the parent Probe settings action; keep the geometry page distinct. | Clarifies arrival and avoids an apparently unchanged page when moving forward. Proposal 4: key_value · revise | probe_preview | Use bounded read-only Draft diameter and Draft level pairs from the validated p_taper_outer and p_taper_level values, retaining tenths and hundredths respectively. Use authored fallbacks only where upstream initialization confirms their use. Set layout_mode: stacked on narrow roots; show missing context explicitly without computing an angle. | The upstream numeric defaults are 22 and 4 mm. A same-routine plan can have valid effective defaults without materialized session keys. Key_value also has no stacked variant; stacking is selected by layout_mode. Proposal 5: empty_state · accept | probe_preview | Use a small Preview unavailable replacement for a verified unusable drawing, preserving the form and optional layers; provide the specific profile reason only if the entire task is actually unsupported. | Separates an absent plan drawing from an unavailable probe function. Proposal 6: footer · revise | root_1_0_15 | Use a labeled fixed footer with measured individual Back and Review targets where they fit. Use a right action column on 640×172 and body-end Review with fixed Back on 360 and constrained 144p. Retain the original push to review.yaml and the separate taper_extra.yaml push. | The footer actions group does not share spare space automatically; at micro width a paired footer may leave the first editor unusable. Proposal 7: stack · additional | p_taper_safe_z | Align Clearance Z · mm and Depth · mm in independent stretched field shells, with equal growing widths only where the full signed clearance fits, and a small gap above Start uncertainty. | Prevents a positive depth from being mistaken for a signed reference coordinate. Checks/uncertainties: Trace taper_geometry.yaml → taper.yaml and direct entry across profiles, including lathe-specific axis configurations. Check selected ancestor guards and actual first-row bounds at the four supplied sizes. | Exercise effective diameter and level defaults and changed values, radius 0.01–50, Search 0.01 minimum and 0.1 step, negative clearance, positive depth, zero uncertainty and 1–10000 mm/min feed. | Check legible planned projection with real supplied layers, empty and malformed arrays and stale geometry after editing. Do not infer measurement or motion. | Test swipe, wheel, keyboard, rotary, joystick and buttons through the last field and both pushes. Confirm Back and resize preserve drafts and scroll, no request is sent and downstream review is renewed after context changes. | The taper Level reference, actual diagram contract, profile requirements and populated form are not visible.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
