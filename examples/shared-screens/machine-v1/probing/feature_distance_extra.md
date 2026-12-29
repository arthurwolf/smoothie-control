# Extra settings — screen design history

**Source:** [feature_distance_extra.yaml](feature_distance_extra.yaml) · ID `probe-feature-distance-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ca4c75f5b2a641aedde2df1d36b2385270d7cd2f30fc5856d684dd75927bf925` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_feature_distance_double ?? false`, `session.p_feature_distance_slow ?? 30`, `session.p_feature_distance_reads ?? 1`, `session.p_feature_distance_spread ?? 0.02`, `session.p_feature_distance_progressive ?? true`, `session.p_feature_distance_protected ?? true`, `session.p_feature_distance_measure ?? false`, `session.p_feature_distance_check ?? false`, `session.p_feature_distance_target ?? 0`, `session.p_feature_distance_tolerance ?? 0.05`, `session.p_feature_distance_history ?? true`, `session.p_feature_distance_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [feature_distance.md](feature_distance.md).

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

Catalogue case 571. The 800×480 and 640×172 previews show the same high Back strip as the 256×144 layout, with no authored body visible. The circle also has only Extra settings and Back near the top. Feature distance should remain identifiable while editing its repeat count and thresholds; these are not the two incoming diameters or reported measurements. Proposal 1: heading · accept | root_0 | Identify Feature distance and Extra settings in one compact heading treatment. Measure the round chord and allow a centered two-line form rather than truncating the task name. | Makes the selected routine clear without a separate instruction page. Proposal 2: scroll_area · accept | double | Trace and restore the eligible settings body with one vertical fill viewport and a visible scroll cue. Retain original draft handlers and switch bindings; place Back outside scrolling, using a right column on the bar. | Makes all settings reachable and preserves numeric input target size. Proposal 3: section · accept | progressive | Use noncollapsible small-gap Sampling, Positioning and Results groups, pairing Double touch with Slow feed and Readings with Maximum spread. At 800×480 try two related columns before scrolling; use one column on constrained layouts. | Separates sample repetition from outcome checking without an accordion. Proposal 4: fieldset · accept | check | Group Tolerance check, signed Target and Tolerance ±. State the verified distance quantity and unit; retain the existing 0.01 steps and current values when check is off. Keep the sample spread threshold distinct. | Reduces confusion between geometry dimensions, repeatability and acceptance criteria. Proposal 5: alert · revise | storage_status | Use a conditional nonclosable warning with literal Retry save action_text and events.action setting probe_retry=true, binding only the reported message. Provide a neutral missing-status fallback, checking six-line and 200-character limits. Otherwise retain storage_status and one measured original retry button. | A bounded alert cannot always preserve the wrapping status. Keep history is independent from saving settings, and a retry flag is not confirmation. Proposal 6: sheet · revise | restore_defaults | Confirm scope first, use a separate screen open_key and a compact consequence. Put Cancel and Restore in actions, close locally on cancellation and dispatch probe_reset once only on Restore. Verify loss of context cancels the open confirmation. | The reset action has no routine argument and the sheet's generated close handlers do not prove physical cancellation or initial safe focus. Checks/uncertainties: Confirm parent push and actual root, including direct entry, missing context, supported and excluded profiles. Inspect full switch-label hits on micro, round and the bar, and paired group widths at 800×480. | Verify explicit false values, slow feed 5–100 mm/min, Readings 1–5, spread 0–1 mm by hundredths and signed target/nonnegative tolerance limits. Preserve pitch, hole and first-angle drafts when toggling check. | Exercise swipes without inversion, wheel, keyboard, encoder, buttons and joystick through conditional retry and Restore. Verify reset refusal, unknown storage and authoritative success, return and resize without automatic probing. | The checked quantity, eligibility gates, host storage statuses and exact reset scope are not visible or defined here.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
