# Stock envelope — screen design history

**Source:** [stock_envelope.yaml](stock_envelope.yaml) · ID `probe-stock-envelope` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `644a6ebf1621905b23744939aecd8cb85e31f6ddc8d7c79cacb8336a35c88044` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Stock envelope”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Stock envelope`, `Spacing · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_stock_envelope_spacing ?? 10`, `session.p_stock_envelope_ball ?? 1`, `session.p_stock_envelope_travel ?? 15`, `session.p_stock_envelope_feed ?? 60`, `session.p_stock_envelope_retract ?? 2`, `session.p_stock_envelope_safe_z ?? 0`, `session.p_stock_envelope_depth ?? 4`, `session.p_stock_envelope_error ?? 3`, `session.p_stock_envelope_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/stock_envelope_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 615. Stock envelope and bottom Back are the only visible controls across the 800×480 workspace, 360 circle, 256×144 micro and 640×172 bar. Spacing should be the first editable decision, not a blank panel. The nine authored inputs include a draft work system; the projection is not a measured stock envelope. A table, histogram or range slider would neither preserve exact editing nor have the necessary measured series. Proposal 1: scroll_area · revise | p_stock_envelope_spacing | Use an accessible vertical fill scroll_area with gap small and fade false wherever it obscures content. Give each original number_input and persistent unit caption a nonshrinking shell, retain all draft handlers and keep a visible scroll cue. Diagnose the missing eligible body before reflow. | The vertical viewport is appropriate, but its unconditional 20 px fade can cover the last field or Extra settings and consumes a material portion of 144p. Proposal 2: panel · accept | probe_preview | Use a plain growing row panel at 800×480 with separately bounded editor and fit-meet preview columns. At 640×172 reserve a right action rail and retain a drawing beside the form only if legible; otherwise put the drawing after the fields in the single viewport, as on compact and round roots. Never gate the editor on preview arrays. | Uses wide space for visual cross-checking while prioritizing editing on short panels. Proposal 3: select · revise | p_stock_envelope_system | Keep p_stock_envelope_system exact entry 54–59. Offer a filled Draft work system picker only for a verified fixed set. Bind its string value to text(session.p_stock_envelope_system ?? 54), use a unique local bind and guarded numeric mappings, and show invalid stored IDs rather than silently falling back. | The item list is not live-bindable, and select has no numeric text-entry mode or invalid-key display. Proposal 4: stepper_input · revise | p_stock_envelope_spacing | On a measured wide row only, trial a stepper with bind stock_spacing_pick, controlled session.p_stock_envelope_spacing ?? 10, min 5, max 12, step 1, decimals 0, unit ' mm', wrap false. Copy a valid local count on change and do not let it invalidate an unfinished exact edit. Otherwise retain the original editor alone. | Two controls can disagree while an exact edit is in progress. The stepper operates through button activation, not a continuous encoder-adjust event. Proposal 5: empty_state · accept | probe_preview | Replace only an unavailable drawing region with a small title such as Preview unavailable when the preview producer confirms there is no usable drawing. Distinguish invalid data from an intentionally omitted optional layer. If eligibility removes the entire form, show the verified routine-specific reason instead. | Makes blank geometry distinguishable from a failed editor without fabricating a model. Proposal 6: footer · revise | root_1_0_19 | Use a labeled fixed footer with explicitly measured Back/Review hit sizes on roomy rectangles, preserving both activate handlers. On 144p keep one full editable row and use the body-end Review if necessary. Keep single Back on round and a fixed action column on the bar. | Footer.actions is a nonshrinking group and does not automatically grow two buttons to fill the available width. Checks/uncertainties: Compare initialized and direct stock entry on all consumers, checking selected roots and pane minima, themes and translations. | Exercise spacing 5–12, feed 1–10000 mm/min, Search minimum 0.01 and increment 0.1, negative clearance, zero uncertainty and every supported frame. | Check swipe and physical traversal to stock_envelope_extra.yaml and review.yaml, cancellation and Back/resize restoration. Verify no command on selection, and invalidate downstream review after controller identity changes. | No populated form, per-frame support, projection validity or evidence of simultaneous draft synchronization is supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
