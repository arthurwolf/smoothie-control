# Two-hole alignment — screen design history

**Source:** [two_hole_alignment.yaml](two_hole_alignment.yaml) · ID `probe-two-hole-alignment` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9e705ca9d303f258a46cb88d81dad6f5a4823b71ac1acd6bfd956d3f3cd7b23e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Two-hole alignment”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Two-hole alignment`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_two_hole_alignment_ball ?? 1`, `session.p_two_hole_alignment_travel ?? 15`, `session.p_two_hole_alignment_feed ?? 60`, `session.p_two_hole_alignment_retract ?? 2`, `session.p_two_hole_alignment_safe_z ?? 0`, `session.p_two_hole_alignment_depth ?? 4`, `session.p_two_hole_alignment_error ?? 3`, `session.p_two_hole_alignment_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/two_hole_alignment_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [two_hole_alignment_geometry.md](two_hole_alignment_geometry.md).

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

Catalogue case 635. The 800×480 workspace shows only Two-hole alignment and bottom Back. The title wraps over two lines on the 360 circle; on 256×144 and 640×172 no radius or target field is visible. This matches the predecessor's shell despite a distinct eight-field setup task. The geometry inputs are available upstream, but the projection does not prove alignment, measured offsets or a selected active frame. Proposal 1: heading · accept | root_0 | Make arrival read Two-hole alignment · Probe settings on wide roots and Two-hole probe on compact roots. Center the round title and retain the geometry page's forward route. | Differentiates two consecutive sources that currently paint the same image. Proposal 2: panel · accept | probe_preview | After resolving visibility and parent sizing, use a plain growing two-column body at 800×480, stretching an editor pane beside the 120:100 fit-meet preview. At 640×172 reserve measured width for actions and preview only if the editor still fits; stack on round and 144p. | Uses space for checking hole geometry without replacing exact entries. Proposal 3: scroll_area · accept | p_two_hole_alignment_ball | Keep one vertically scrolling fill region for labeled radius, search, feed, retract, clearance, depth, uncertainty, work system and Extra settings. Preserve numeric ranges and session actions. Group each contrasting centered field with its units; keep Back outside. | Makes the first field and all later settings reachable without paging. Proposal 4: select · revise | p_two_hole_alignment_system | Keep p_two_hole_alignment_system as the exact 54–59 integer editor. Pilot a filled select only for a verified fixed option set, with a unique local string bind, controlled text(session.p_two_hole_alignment_system ?? 54), literal G54–G59 captions and explicitly checked numeric updates. Show unsupported stored values locally without coercion; never activate a controller frame. | The select template cannot populate live items or validate changing per-item support; unknown nonempty controlled values can leave a blank field. It cannot supply exact numeric entry. Proposal 5: empty_state · accept | probe_preview | Conditionally substitute a small Alignment preview unavailable state when the drawing producer provides no usable geometry. Do not supply example holes as operational data. | Separates an unavailable illustration from a missing configuration form. Proposal 6: footer · accept | root_1_0_17 | Use a fixed labeled footer with Back and Review on 800×480. Keep only Back in the lower round chord, Review in the body where necessary, and a right action column on the short bar. Preserve both existing push destinations. | Keeps review discoverable without making it a run command. Proposal 7: key_value · additional | probe_preview | Beside the wide preview show Draft pattern with the validated effective pitch diameter, hole diameter and signed first angle from p_two_hole_alignment_pitch, p_two_hole_alignment_hole and p_two_hole_alignment_first_angle. Use separate bounded pairs or stacked layout if the combined value cannot fit. Use defaults only for a valid initialized plan. | Allows checking the three upstream quantities before Review without confusing the two diameters or deriving an unreported alignment result. Checks/uncertainties: Compare the geometry push and direct entry for each caller and inspect selected root, body visibility and actual pane bounds. Check different pitch/hole values and signed angles, including zero. | Exercise radius 0.01–50, Search minimum 0.01 against step 0.1, feed units, negative clearance, zero uncertainty and each supported target. Check exact cancellation and restored invalid IDs. | Check 800×480 footer and 640×172 column, usable first field at 144p and safe circle chords with long text and physical hints. Exercise swipe, wheel, keyboard, rotary, joystick and two-button navigation to offscreen actions. | Verify two_hole_alignment_extra.yaml and review.yaml remain separate pushes, no request on selection, complete return context and renewed review after a controller change. | Check optional and malformed projection layers, stale pattern data and planned-hole contrast without fabricating measurements. | The actual alignment projection, frame support and availability predicates are absent; the screenshots do not establish why the body did not paint.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
