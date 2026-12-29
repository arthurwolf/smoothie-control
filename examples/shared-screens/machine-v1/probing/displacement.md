# Displacement — screen design history

**Source:** [displacement.yaml](displacement.yaml) · ID `probe-displacement` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c5d9a46f6b68c6ab2d7147f03b359f2e2e213ee29fe980ed9b4b5e7ba8779b79` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Displacement”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Displacement`, `Datum x · mm`, `Datum y · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_displacement_datum_x ?? 0`, `session.p_displacement_datum_y ?? 0`, `session.p_displacement_ball ?? 1`, `session.p_displacement_travel ?? 15`, `session.p_displacement_feed ?? 60`, `session.p_displacement_retract ?? 2`, `session.p_displacement_safe_z ?? 0`, `session.p_displacement_depth ?? 4`, `session.p_displacement_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/displacement_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 561. Displacement and bottom Back are visible in all four sizes, with an empty central area rather than a cut-off list. At 800×480 there is room to compare the two datum coordinates with a plan; at 256×144 the 48-pixel exit leaves little vertical room. The source has nine proposed numeric settings, not live axis readouts or jog commands. Proposal 1: panel · accept | probe_preview | Trace the selected body and visibility conditions before changing geometry. Restore the eligible form in a growing plain panel; at 800×480 use a stretched row with a larger editor pane and a bounded 120:100 meet canvas. At 640×172 reserve a right action column; at 256×144 and round put the preview after the inputs in the same flow. Do not condition editor visibility on preview arrays. | Restores a first actionable field and makes wide space useful without requiring a movable splitter. Proposal 2: scroll_area · revise | p_displacement_datum_x | Use a labeled vertical fill area, gap small, nonshrinking input rows and fade false where it obscures the end. Use the runtime scroll affordance or measured trailing clearance. Preserve all nine original IDs and draft handlers, with one scroll owner. | The scroll_area fade is an unconditional 20-pixel lower overlay when enabled; it can obscure the final editor or Extra settings rather than indicate actual remaining overflow. Proposal 3: fieldset · accept | p_displacement_datum_x | Use a plain small-gap Datum fieldset containing both existing inputs with X · mm and Y · mm; share width equally where signed values fit and stack otherwise. Identify the coordinate frame only from a verified contract. | Makes X/Y comparison easier without presenting a jog pad. Proposal 4: label · revise | p_displacement_travel | Keep existing wrapping text where necessary; use foreground label only for measured single-line captions. Center the original number_input inside its distinct themed field surface with a separately reserved noninteractive edit cue. Keep mm and mm/min visible once. | The label expansion has no explicit word-wrap or text-alignment prop and no trailing edit slot. Replacing wrapping labels indiscriminately risks losing long units. Proposal 5: footer · accept | root_1_0_19 | On the roomy rectangle put existing Back and Review actions in a labeled footer, retaining their typed back and push actions. Keep one Back on the lower round chord and Review at the end of the scroll body where two actions will not fit; use the reserved side column on bars. | Makes review reachable without obscuring fields; narrower variants trade persistent Review for readable targets. Proposal 6: empty_state · accept | probe_preview | Replace only an intentionally empty preview region with a small 'Preview unavailable' state after validating the actual geometry producer. If the whole form is ineligible, show a separate displacement-specific reason from verified eligibility, not a fabricated connection message. | Distinguishes missing illustration from unavailable operation. Checks/uncertainties: Follow Inspection's displacement assignment and push. Compare direct entry and excluded profiles, checking the body and clipping rectangles separately from preview contents. | Exercise unequal signed Datum X/Y through ±9999 by 0.01; check Search minimum 0.01 against its 0.1 step, Feed 10000, clearance zero/negative and uncertainty zero. No datum-setting or motion request. | Test rapid datum changes, stale or malformed projection, and genuine plan output. Verify touch drag, keyboard edit, joystick, encoder and two-button focus through displacement_extra.yaml and review.yaml, with one Back and retained scroll/drafts. | Check 360 lower chord, bar action widths and footer action fit in native and Wasm geometry; preserve downstream guards after recovery. | Datum frame, full eligibility conditions, preview validity signal and downstream review semantics cannot be established from these views.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
