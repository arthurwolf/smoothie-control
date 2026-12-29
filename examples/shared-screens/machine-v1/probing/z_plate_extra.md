# Extra settings — screen design history

**Source:** [z_plate_extra.yaml](z_plate_extra.yaml) · ID `probe-z-plate-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0180f79f57e269f8686e31a452e09e96c4b50c2a4cc8a602f0544b2796d34945` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_z_plate_double ?? false`, `session.p_z_plate_slow ?? 30`, `session.p_z_plate_reads ?? 1`, `session.p_z_plate_spread ?? 0.02`, `session.p_z_plate_progressive ?? true`, `session.p_z_plate_protected ?? true`, `session.p_z_plate_measure ?? false`, `session.p_z_plate_check ?? false`, `session.p_z_plate_target ?? 0`, `session.p_z_plate_tolerance ?? 0.05`, `session.p_z_plate_history ?? true`, `session.p_z_plate_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [z_plate.md](z_plate.md).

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

Catalogue case 643. Extra settings and a top-loaded Back are visible at 800×480 and on the two short rectangles. On 360 round the exit is high, with no settings in the center. None of the seven switches, five numbers or storage feedback is painted. These are Z-plate options, not the Z-surface spot editor or a plate-thickness measurement; the distinction should remain visible during editing. Proposal 1: heading · accept | root_0 | Use Z plate · Extra settings on wide variants and Z plate options on small and round variants, centered on the top chord. | Distinguishes plate probing from direct surface probing with no additional heading row. Proposal 2: scroll_area · accept | double | Trace the missing parent conditions, restore a labeled growing viewport and keep Back outside. Place sampling beside positioning and acceptance on 800×480, one column on round and compact roots, and a fixed right Back strip on the short bar if it fits. Keep all seven original switches and numeric handlers. | Provides continuous settings access with enough height for real touch targets. Proposal 3: fieldset · accept | p_z_plate_slow | Group Double touch, Slow feed, Readings and Maximum spread under a compact Sampling legend. Preserve 5–100 by 5 mm/min and 0–1 by 0.01 mm. Keep tolerance fields next to check, with their actual quantity and units resolved before adding labels. Do not infer dependencies. | Separates repeatability settings from the tolerance for the eventual measurement. Proposal 4: alert · revise | retry_save | When settings.probe.retry == true use a nonclosable compact warning with a short supported status and one Retry save action writing session.probe_retry=true. Keep complete wrapping detail when needed and the ordinary settings.probe.status ?? 'Session only' fallback. Avoid duplicated actions. | The alert message is limited to 200 characters and six lines; a host reason may be longer, and the retry flag is not a successful save. Proposal 5: sheet · revise | restore_defaults | Confirm the reset consumer's affected set, then use a named local sheet open_key and explicit Cancel and Restore actions. Restore alone writes session.probe_reset=true. Preserve the store's checks, close without writes on dismissal and ensure the smallest layout can display the consequence and controls. | Only the shared reset flag is shown, not a verified plate-specific reset scope or a modal transaction. Proposal 6: empty_state · additional | double | If the established final visibility predicates genuinely remove all options, use a small neutral Z plate options unavailable state with the actual short cause; retain Back and separately applicable storage recovery. | Prevents a missing fixture or layout failure from being mistaken for a valid empty settings screen. Checks/uncertainties: Trace z_plate.yaml's push and compare direct opening, selected bounds and nonempty fixtures per host. Verify wide grouping, short-bar exit, full first switch at 144p and safe circle chords. | Test independent Double touch and Slow feed 5–100 by 5, Readings 1–5, spread 0/0.02/1, signed target and tolerance 0–999. Check true defaults overridden by false and no loss of dormant values. | Swipe over switch labels; traverse to conditional Retry/Restore by wheel, keyboard, encoder, joystick and buttons. Preserve parent thickness, lift and frame after ordinary edits, Back and resize. | Test reset scope, failure and cancellation, provider acknowledgment and no automatic probe request. | The actual target definition, reset scope, storage lifecycle and populated rendering are missing.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
