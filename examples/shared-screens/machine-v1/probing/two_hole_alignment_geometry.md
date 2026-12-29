# Two-hole alignment — screen design history

**Source:** [two_hole_alignment_geometry.yaml](two_hole_alignment_geometry.yaml) · ID `probe-two-hole-alignment-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `81947692eb94340fb185f9c7ceb5df195f82d2cf3988cc9103ae5ea4b6f28923` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Two-hole alignment”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `text` (4), `container` (3), `line` (3), `number_input` (3), `set_state` (3), `button` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Two-hole alignment`, `Pitch diameter · mm`, `Hole diameter · mm`, `First angle · °`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_two_hole_alignment_pitch ?? 24`, `session.p_two_hole_alignment_hole ?? 9`, `session.p_two_hole_alignment_first_angle ?? 8`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/two_hole_alignment.yaml`.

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

Catalogue case 637. Two-hole alignment and bottom Back are the only visible elements at 800×480, 640×172 and 256×144, with the same title split over two lines on round. This is indistinguishable from the following settings stage. Three separate exact inputs make this a genuine geometry task, even though there is one forward push. The signed First angle is not a periodic knob value; ±360° must survive unchanged. Proposal 1: heading · accept | root_0 | Name the stage Two-hole geometry, retaining full alignment context in the accessible heading and entry label. Use compact centered text on the round root. | Avoids a visually indistinguishable transition into the following probe editor. Proposal 2: panel · accept | probe_preview | Inspect parent guards and measured dimensions first. Create a growing plain row at 800×480 with the three-field editor beside a fit-meet preview, aligned and inset. Try the same arrangement on the 640×172 bar only if action and input minima remain. Stack on constrained roots. | Uses vacant space for a meaningful dimensional cross-check rather than unrelated content. Proposal 3: fieldset · revise | p_two_hole_alignment_pitch | On roomy roots use a plain Pattern fieldset with gap small and separately labeled exact inputs, grouping both diameters in equal-width shells where measured to fit. On micro and narrow chords retain the captions directly if the legend loses a complete field. Preserve 6–200 and 1–30 mm by 0.1 and −360…360° by 1. Use error_text only for actual verified pattern failures. | Pattern is a useful wide grouping but the plain fieldset still adds a legend, medium padding and a vertical layout. Repeating the heading on micro can hide Pitch diameter. Proposal 4: scroll_area · accept | p_two_hole_alignment_first_angle | Provide one vertical fill area where content overflows, with centered contrasting exact fields and persistent labels. Keep the angle, preview and next action reachable by focus and continuous scroll; no nested vertical scroller. | Keeps all three inputs usable on 144p without cutting the lower values or dividing the form into pages. Proposal 5: empty_state · accept | probe_preview | Show a small neutral Geometry preview unavailable message instead of a canvas with no usable primitives; retain all authored guard limits and valid editing access. | Eliminates ambiguity between an empty illustration and a blank configuration task. Proposal 6: footer · revise | root_1_0_6 | Use a labeled footer with explicitly sized Back and Probe settings on 800×480, a fixed right column on 640×172 and a single Back on the lower round chord. On 144p keep Probe settings in the full-height continuous form if a paired footer does not fit. Preserve the push to two_hole_alignment.yaml. | Footer.actions is nonshrinking and does not automatically distribute width. A fixed pair must not hide the forward caption or reduce the usable 144p reading area. Checks/uncertainties: Compare initialized and direct geometry entries across shared profiles and actual variant boundaries. Inspect final body allocation before attributing blankness to a missing preview. | Test default pitch 24, hole 9 and angle 8 independently, unequal diameters, fractional steps and signed angle extremes. Check actual controller validation without inventing a pitch relationship. | At each size check long captions, mm and degree glyphs, centered editable fills, first complete field, last action, focus hints and actual hit geometry. | Use swipe, wheel, keyboard entry, rotary, joystick and two-button activation; verify return restores all three drafts and scroll. No automatic motion, navigation or request. | Compare a valid projected two-hole plan with empty, partial, malformed and oversized arrays and stale results after geometry changes. | The angular reference, geometric restrictions, preview refresh and actual populated display are unknown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
