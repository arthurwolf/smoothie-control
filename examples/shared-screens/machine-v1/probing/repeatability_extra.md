# Extra settings — screen design history

**Source:** [repeatability_extra.yaml](repeatability_extra.yaml) · ID `probe-repeatability-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4a49dad2611de165af0f0d91c87bdc2b99066eebadbbffb64f45686475b47d77` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_repeatability_double ?? false`, `session.p_repeatability_slow ?? 30`, `session.p_repeatability_reads ?? 1`, `session.p_repeatability_spread ?? 0.02`, `session.p_repeatability_progressive ?? true`, `session.p_repeatability_protected ?? true`, `session.p_repeatability_measure ?? false`, `session.p_repeatability_check ?? false`, `session.p_repeatability_target ?? 0`, `session.p_repeatability_tolerance ?? 0.05`, `session.p_repeatability_history ?? true`, `session.p_repeatability_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [repeatability.md](repeatability.md).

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

Catalogue case 603. Only Extra settings and a high Back are visible at 800×480 and 640×172; 256×144 has the same two elements and the 360 circle leaves its widest band unused. There is no visible Double touch, Readings, spread or storage outcome. The additional 1–5 Readings setting is independently authored from the parent's 8/12/16 Samples. Combining these controls or showing a calculated total would be unjustified. Proposal 1: heading · revise | root_0 | Use heading text Repeatability with subtitle Extra settings on roomy layouts. Use a measured Repeatability options or Repeatability heading on constrained roots, center on the circle and retain the full accessible task name. | Test options is not distinctive among probe tests. Proposal 2: scroll_area · accept | double | Investigate the missing selected body before changing composition. Use one growing vertical viewport, aligned switch rows, contrasting exact editors and fixed Back. Allow paired acquisition and checking groups on 800×480 and a right Back column on 640×172; single column on the circle and micro. | Makes all options accessible without unrelated navigation gestures. Proposal 3: fieldset · accept | p_repeatability_spread | Group Readings and Maximum spread under a confirmed acquisition label. Keep the parent 8/12/16 Samples key distinct from the 1–5 Readings key; describe their relationship only after validating it. Keep separate Tolerance check, Target and ± fields with verified units. | Avoids conflating two potentially different counts or spread with tolerance. Proposal 4: alert · revise | storage_status | Use a nonclosable warning under settings.probe.retry == true with action_text Retry save and events.action writing only session.probe_retry=true. Preserve the full wrapping status independently where needed; use the original Session only fallback and no duplicate retry button. | Storage status may be absent or exceed alert's six-line display. The storage flag does not establish an outcome. Proposal 5: sheet · revise | restore_defaults | Confirm scope before choosing the sheet title and consequence. Open through a local state key, provide Cancel and Restore, and write session.probe_reset=true only in Restore's activation. Cancel, Back and scrim must only dismiss. Check the narrow sheet's action-row fit. | The shared reset's actual affected values and overlay input behavior are not established. Proposal 6: empty_state · accept | root_0 | Use a compact, verified reason for unavailable repeatability options only when the final filtered body is empty. | Explains a genuinely unusable page without hiding a working form. Proposal 7: stack · additional | p_repeatability_reads | Keep Readings and its exact field adjacent to Maximum spread in a stretched small-gap grouping. Preserve session.p_repeatability_reads ?? 1 and session.p_repeatability_spread ?? 0.02 independently. | Makes the count and spread distinguishable from the parent sample selector without inferring their mathematical relationship. Checks/uncertainties: Check parent push and direct entry, effective root, visibility and full-height viewport across all consumers; confirm Back remains reachable outside it. | Exercise Samples 8/12/16 against Readings 1–5, Slow feed 5–100, zero spread, signed Target and zero tolerance. Check toggle defaults and false overrides. | Test switch-row swipes, rotary/joystick/button/keyboard traversal, restored edits and reset flag consumption including parent effects, denial and recovery without probe requests. | The acquisition relationship, acceptance units, reset extent, storage response and populated layout are unknown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
