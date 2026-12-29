# Extra settings — screen design history

**Source:** [surface_map_extra.yaml](surface_map_extra.yaml) · ID `probe-surface-map-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ea732b115a33359d5e4a4e085ef5f843f5e8fb3cf53866e8f9077e6ea3648c96` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_surface_map_double ?? false`, `session.p_surface_map_slow ?? 30`, `session.p_surface_map_reads ?? 1`, `session.p_surface_map_spread ?? 0.02`, `session.p_surface_map_progressive ?? true`, `session.p_surface_map_protected ?? true`, `session.p_surface_map_measure ?? false`, `session.p_surface_map_check ?? false`, `session.p_surface_map_target ?? 0`, `session.p_surface_map_tolerance ?? 0.05`, `session.p_surface_map_history ?? true`, `session.p_surface_map_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [surface_map.md](surface_map.md).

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

Catalogue case 621. At 800×480 the generic title and Back occupy roughly the first 80 px. The same top-loaded arrangement on 640×172 and 256×144, and the blank central area of the 360 circle, expose no editable rows. The map's 1–5 Readings value is separate from the 3/5/7 grid selector. Keep history is a local setting and does not supply a height history or prove storage success. Proposal 1: scroll_area · accept | double | Resolve surface_map_extra body selection, guard and allocated height through the parent push. Restore all editable rows in a vertical fill scroll_area with small gaps and a visible continuation cue. On 800×480 try two columns of related groups in one viewport; stack on round and 144p, and move existing Back to a fixed right rail on the bar. Preserve exact decimal editors and distinct full-label switch targets. | Restores access to the actual options and storage controls without paging or tiny targets. Proposal 2: heading · accept | root_0 | Use Extra settings with Surface map context; choose a short centered Map options heading on tight chords with the full task accessible name. | Prevents editing the wrong routine in the family of generic extra pages. Proposal 3: fieldset · accept | check | Use a plain, small-gap Map tolerance fieldset for check, Target and Tolerance ±. Expose verified measurement identity and units; preserve existing check defaults, signed target and nonnegative tolerance with 0.01 increments. Do not hide or reset values without a documented dependency. | Separates acceptance settings from sampling spread without a new route. Proposal 4: segmented_control · revise | p_surface_map_reads | Pilot only on a measured roomy layout with a visible Readings caption, a unique local bind key, literal string keys '1'–'5', and controlled value text(session.p_surface_map_reads ?? 1). Guard each numeric mapping on change. Preserve exact editing and prevent concurrent unsynchronized edits. Use exact entry alone on smaller roots and reject a silent fallback for invalid imported values. | Five segments are supported, but the component's label is not visible, each item is a separate focus stop and a controlled choice can diverge from unfinished exact entry. Five labels plus the original editor should not be assumed to fit the wide half-column. Proposal 5: alert · accept | retry_save | Condition an inline nonclosable storage warning on settings.probe.retry==true. Bind to the reported reason, preserve complete storage_status and its Session only fallback, and wire Retry save only to the existing session.probe_retry flag. | Associates a persistent problem with the corrective action without claiming a successful save. Proposal 6: sheet · revise | restore_defaults | Use sheet with a named local open_key, concise confirmed scope, Cancel and Restore in actions. Restore alone sets session.probe_reset=true; other dismissal paths clear the local open state only. Verify cancellation, focus containment, resumed context and actual store response before adopting. | Reset affects an unspecified shared consumer; local modal closure alone does not establish that settings were restored. Proposal 7: stack · additional | p_surface_map_spread | Keep the Readings editor, its visible caption and Maximum spread · mm together using stretched small-gap shells, with Double touch and Slow feed immediately above; leave the map grid untouched. | Separates the sampling criterion from both grid geometry and tolerance acceptance. Checks/uncertainties: Compare pushed and direct map options, profile eligibility and all four size roots; ensure at least one full switch on 144p and reachable fixed Back on the bar. | Check seven switches, explicit false overrides and all numeric endpoints, including zero spread and tolerance, signed Target and slow feed by 5. Confirm no change to p_surface_map_grid. | Test swipe through the switch hit region without toggling; use rotary, keyboard, joystick and buttons through Retry/Restore. Reopen and resize while preserving drafts, selection and scroll. | Test store failure with long status, missing status, pending, denial and actual success; confirm no automatic retry or machine action. | The actual map acceptance quantity, reset scope, storage lifecycle and populated layout are not shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
