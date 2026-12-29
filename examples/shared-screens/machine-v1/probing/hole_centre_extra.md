# Extra settings — screen design history

**Source:** [hole_centre_extra.yaml](hole_centre_extra.yaml) · ID `probe-hole-centre-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9c119096c8c5ae4f569761b660c18ac74d93ff981e032e36c0047de0c523958b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_hole_centre_double ?? false`, `session.p_hole_centre_slow ?? 30`, `session.p_hole_centre_reads ?? 1`, `session.p_hole_centre_spread ?? 0.02`, `session.p_hole_centre_progressive ?? true`, `session.p_hole_centre_protected ?? true`, `session.p_hole_centre_measure ?? false`, `session.p_hole_centre_check ?? false`, `session.p_hole_centre_target ?? 0`, `session.p_hole_centre_tolerance ?? 0.05`, `session.p_hole_centre_history ?? true`, `session.p_hole_centre_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [hole_centre.md](hole_centre.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 576. The 800×480, 640×172, 256×144 and 360-round examples all show the generic Extra settings title and immediate Back button. No modes or storage information paint. Hole centre's Measure only and Protected positioning choices deserve direct access, but their session values must not be described as confirmed controller protection or a completed bore measurement. Proposal 1: heading · accept | root_0 | Use Hole centre with a compact Extra settings stage label. Center the round heading and retain a short readable version on micro and bar screens. | Identifies the affected routine without adding an explanatory page. Proposal 2: scroll_area · accept | double | Trace the missing parent body and create a vertical fill viewport for all authored switches, numeric rows and storage actions. Reserve Back separately below or in a right column on the short landscape bar. | Restores usable preference access without reducing target heights. Proposal 3: section · accept | measure | Use noncollapsing groups for Sampling, Positioning and Results. Keep Protected positioning and Measure only clearly labeled and visible before optional history settings. Pair Slow feed with Double touch and Readings with Maximum spread. Use two balanced groups across 800×480 when they fit. | Makes potentially consequential modes easy to find without implying protection has been applied on the machine. Proposal 4: fieldset · accept | check | Group the Tolerance check switch with Target and Tolerance ±, retaining both 0.01 increments and signed target bounds. Name the actual checked hole quantity and unit after confirming the contract, distinct from sample spread. | Prevents assuming that tolerance applies to bore diameter or center coordinates without evidence. Proposal 5: alert · revise | retry_save | Use bindings.text for the available storage status with a neutral missing-status fallback, literal action_text 'Retry save' and events.action raising session.probe_retry=true only when settings.probe.retry == true. Keep original wrapping status and button instead if needed for fit. Retain a single recovery action. | The alert's message has a six-line cap and its action is placed below it. A small warning is not guaranteed to preserve the existing retry target or full text. Proposal 6: sheet · revise | restore_defaults | Use a scoped confirmation only after checking the handler. Open via a dedicated screen open_key; put Cancel first and Restore second in actions. Restore alone sets probe_reset and closes. Require scrim, close and physical Back to dismiss without mutation and focus to return safely. | The shared probe_reset flag may affect the parent bore or work-system draft; its scope and modal input semantics need confirmation. Checks/uncertainties: Compare normal hole_centre_extra.yaml entry with direct entry, missing context and filtered profiles. Inspect full Double touch and last action bounds, the 640×172 side exit, round switches and micro signed digits. | Exercise all seven controlled switch inversions, including false overriding true defaults. Check slow feed 5–100, readings 1–5, spread 0–1 mm, Target ±9999 and tolerance 0–999 in hundredths. | Verify the parent G54–G59 draft stays unchanged on preference edits. Test swipe versus tap, wheel, physical navigation, keyboard cancellation and resize. Confirm retry/reset outcome reporting and no automatic probe or WCS request. | The actual checked hole quantity, units, effect of Measure only, reset breadth and preference service acknowledgement are not supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
