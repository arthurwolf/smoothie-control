# Round boss — screen design history

**Source:** [round_boss.yaml](round_boss.yaml) · ID `probe-round-boss` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a4d8382885bd7f1ca48ae03ed4615c0a26fa05f6951f184d6672c58ed51e81b3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Round boss”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Round boss`, `Diameter · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_round_boss_outer ?? 22`, `session.p_round_boss_ball ?? 1`, `session.p_round_boss_travel ?? 15`, `session.p_round_boss_feed ?? 60`, `session.p_round_boss_retract ?? 2`, `session.p_round_boss_safe_z ?? 0`, `session.p_round_boss_depth ?? 4`, `session.p_round_boss_error ?? 3`, `session.p_round_boss_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/round_boss_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [centres.md](centres.md).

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

Catalogue case 608. Round boss appears on one line at every supplied size. Back is centered on the lower chord at 360 round and spans the rectangular footers, including approximately one third of the 144p height. The otherwise blank 800×480 view shows neither Diameter nor its neighboring Ball radius. These are two proposed dimensions with different precision, not a measured outer diameter. No historical histogram or probe heatmap is justified by the projected geometry arrays. Proposal 1: panel · accept | probe_preview | Trace the populated routine entry and selected root. Restore an expanding plain body with form and fit-meet preview columns at 800×480; reserve a separate action column at 640×172 and stack the form before the diagram at 256×144 and on the safe round chord. Preserve all numeric change mappings and route pushes. | Uses the blank workspace for the actual plan rather than inflating Back or adding a chart. Proposal 2: fieldset · accept | p_round_boss_outer | Keep 'Boss diameter · mm' and 'Probe ball radius · mm' together in a compact plain fieldset above Search. Retain exact distinct ranges 1–500 by 0.1 and 0.01–50 by 0.01; centre each number on an editable surface. | Reduces radius-versus-diameter entry errors. Proposal 3: select · revise | p_round_boss_system | Keep the exact p_round_boss_system 54–59 editor. If a fixed supported set is established, add a labeled select only where it improves selection, bind its controlled string value to text(session.p_round_boss_system ?? 54), use a separate local choice key and map recognized changes to numeric session IDs. Explicitly identify invalid or unsupported stored targets. | The select's item list is static and invalid nonempty keys can leave its field blank. Replacing the exact number_input also risks losing adaptive keyboard entry. Proposal 4: scroll_area · revise | root_1_0_19 | Use one labeled vertical fill scroll_area, small gaps and nonshrinking rows. Disable the 20 px fade where necessary, preserve an unobstructed scroll cue and keep Extra settings and Review accessible without moving Back. | The default fade can mask the final action, particularly in the roughly 60 px micro body. Proposal 5: empty_state · revise | probe_preview | Use current boss-specific validated drawability to switch only the preview region to a small neutral empty_state. Preserve the existing form and session state. Use a separate verified prerequisite when the entire routine is unsupported. | The drawing template includes unrelated optional holes and sphere layers; counting their absence as failure would create false warnings. Proposal 6: key_value · additional | root_1_0_19 | On wide layouts with a distant work-system editor, show Draft work system beside Review, formatting only a validated target as G54–G59; do not duplicate it on compact layouts where the editor is already adjacent. | Allows a final target check without implying controller frame activation. Checks/uncertainties: Check all shared consumers with direct and initialized boss entry, including eligible versus genuinely unsupported profiles and actual body bounds. | Test diameter 1–500 by 0.1, probe radius 0.01–50 by 0.01, signed clearance, zero uncertainty and Search's nonaligned minimum. Compare with Review without conversion. | Exercise all supported frame choices, exact edit cancellation, swipe, wheel and physical offscreen focus to both pushes. Verify draft and scroll retention after return, resize and recovery; no motion or frame request. | Only the idle shell is visible. The profile's supported frames, projection freshness and real populated layout are unresolved.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
