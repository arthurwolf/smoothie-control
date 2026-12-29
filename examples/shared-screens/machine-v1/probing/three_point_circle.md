# Three-point circle — screen design history

**Source:** [three_point_circle.yaml](three_point_circle.yaml) · ID `probe-three-point-circle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e67921715460c863b5d6f0a51208c9dc834b12c0ca06b05a7cec433362ce34e7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Three-point circle”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Three-point circle`, `Diameter · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_three_point_circle_outer ?? 22`, `session.p_three_point_circle_ball ?? 1`, `session.p_three_point_circle_travel ?? 15`, `session.p_three_point_circle_feed ?? 60`, `session.p_three_point_circle_retract ?? 2`, `session.p_three_point_circle_safe_z ?? 0`, `session.p_three_point_circle_depth ?? 4`, `session.p_three_point_circle_error ?? 3`, `session.p_three_point_circle_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/three_point_circle_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 627. Three-point circle appears as a two-line title on the 360 panel and a single line in the three rectangular images, each above an empty body and bottom Back. Diameter and Ball radius are not visible, nor are motion values or the draft frame. The projection is a proposal; the word three does not establish recorded contacts. A heatmap, histogram or progress_steps would wrongly suggest actual sampling or phase completion. Proposal 1: scroll_area · accept | p_three_point_circle_outer | Resolve the effective routine entry and actual selected body guards and bounds. Restore the eligible nine labeled fields and Extra settings in a single vertical fill scroll_area with a continuation cue, preserving exact input events, existing numeric constraints and contrasting editable fills. On 256×144 show Diameter first; on round center within safe chords. | Ensures all parameters are reachable without reducing legibility or paging. Proposal 2: panel · accept | probe_preview | At 800×480 place the editor viewport and fit-meet drawing in independently sized columns of a growing plain row panel. Protect the first field and action rail at 640×172; stack the planned drawing after the form on narrow or round roots. Retain all layer bounds checks. | Allows comparing geometry with the plan without having a blank canvas suppress the editor. Proposal 3: stack · revise | p_three_point_circle_ball | Use Circle diameter · mm or retain Diameter pending the operation contract, alongside Probe ball radius · mm. Keep the 1–500 by 0.1 and 0.01–50 by 0.01 exact editors and their separate session keys in equal growing shells where both fit; stack on smaller roots. | The supplied caption says Diameter, not specifically an external workpiece diameter. The name of the routine cannot establish inside/outside measurement semantics. Proposal 4: select · revise | p_three_point_circle_system | Keep p_three_point_circle_system as a direct integer editor. Only offer a filled Draft work system select for a known supported set of literal G54–G59 items. Use a distinct local string bind and text(session.p_three_point_circle_system ?? 54), with guarded numeric changes and explicit invalid-target feedback. Never issue an active-frame request. | Select does not accept a dynamic list, numeric controlled value or editable numeric text. Invalid nonempty choices have no matching label. Proposal 5: empty_state · accept | probe_preview | Use a small local Preview unavailable replacement for a confirmed undrawable geometry state. Keep optional drawing layers independent and never invent three contact locations or a measured diameter. | Makes missing drawing data understandable without misrepresenting a successful probe. Proposal 6: footer · revise | root_1_0_19 | Use a named fixed footer with measured button minima on 800×480. Put the original navigation actions in a right column on 640×172 and leave body-end Review with lower Back on constrained or round layouts. Keep the separate Extra settings push. | The footer's trailing actions do not automatically share width and may consume the first usable field on 144p. Checks/uncertainties: Compare real initialized routine entry with direct entry for all eligible consumers; inspect selected body bounds and full first field, including long translated captions. | Test diameter/radius extremes independently, Search minimum 0.01 versus step 0.1, signed clearance, zero uncertainty and each supported G54–G59 target. Check invalid restored values without silently changing them. | Test touch, wheel and physical traversal to initially offscreen Work system, three_point_circle_extra.yaml and review.yaml; retain focus, scroll and drafts through return and resize. | Check valid projected contacts, partial, absent, malformed and stale arrays, both themes and no fabricated measurements. Navigation sends no request; changed machine context requires new review. | The exact diameter interpretation, supported work-system set and projection generation are not established by the idle examples.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
