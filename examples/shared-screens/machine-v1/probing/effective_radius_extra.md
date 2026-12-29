# Extra settings — screen design history

**Source:** [effective_radius_extra.yaml](effective_radius_extra.yaml) · ID `probe-effective-radius-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9a979e80809da1f55998a9a9a4af5e007381908264726413f206cd0f367e7fa8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_effective_radius_double ?? false`, `session.p_effective_radius_slow ?? 30`, `session.p_effective_radius_reads ?? 1`, `session.p_effective_radius_spread ?? 0.02`, `session.p_effective_radius_progressive ?? true`, `session.p_effective_radius_protected ?? true`, `session.p_effective_radius_measure ?? false`, `session.p_effective_radius_check ?? false`, `session.p_effective_radius_target ?? 0`, `session.p_effective_radius_tolerance ?? 0.05`, `session.p_effective_radius_history ?? true`, `session.p_effective_radius_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [effective_radius.md](effective_radius.md).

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

Catalogue case 569. Extra settings leaves only Back beneath the heading at 800×480, 640×172, 256×144 and 360 round. None of the effective-radius preferences or normal Session only fallback appears. A populated root is needed before judging horizontal density. The operator edits repeat, positioning and evaluation policy, not a reported calibration value. Proposal 1: heading · accept | root_0 | Name Effective radius with Extra settings context; use a compact combined title on short rectangles and a centered two-line heading only when the round chord permits. | Prevents confusing this calibration with eccentricity settings. Proposal 2: scroll_area · accept | double | Trace the missing selected body and allocate remaining height to one labeled vertical viewport. Preserve the original switch handlers, number_input IDs, reset and retry paths. Move Back outside the list at the bottom or in the short bar's right column. | Restores full-size settings rows without pagination or scroll inside a button. Proposal 3: section · accept | progressive | Use noncollapsible Sampling, Positioning and Results sections with small gaps. Pair Double touch with Slow feed, then Readings with Maximum spread. On 800×480 share available width between related groups when translated labels fit. | Separates acquisition controls from evaluating the result without introducing extra reveal gestures. Proposal 4: fieldset · accept | check | Put Tolerance check, Target and Tolerance ± in one plain group. Include verified units and evaluation quantity, retain signed Target and both 0.01 increments; do not assume that checking off should erase or disable the pair. | Distinguishes accepted deviation from Maximum spread · mm. Proposal 5: alert · revise | retry_save | Use a small nonclosable warning only with the existing retry predicate, literal action_text 'Retry save' and events.action setting session.probe_retry=true. Bind storage text with a truthful fallback and retain the original wrapping row/button presentation when limits would hide information. | The alert has a 200-character, six-line limit and no guaranteed full-size action target. A missing report must not be interpreted as a saved or failed calibration. Proposal 6: sheet · revise | restore_defaults | Confirm affected settings before authoring a titled sheet with a screen open_key. Cancel and dismissal close only; Restore alone sets probe_reset=true and closes. Measure both nonshrinking action buttons and verify physical Back and focus return on the smallest panels. | The host reset is shared and the proposed UI must not suggest it affects only effective radius without evidence. Checks/uncertainties: Compare Calibration → Effective radius → Extra settings and direct entry. Measure the first Double touch hit, Protected positioning label, final Restore and bar rail at all sizes. | Exercise seven switches in both states, count 1–5, slow feed 5–100 by 5, spread 0–1 mm, signed Target ±9999 and tolerance 0–999 by hundredths. Verify no unintended change to ring or ball drafts. | Test swipe from the switch label, wheel, keyboard, joystick, encoder and two-button focus. Check reset cancellation, failed save, pending if provided, retry denial and unknown outcome, then return and resize with retained context. | No ancestor guards, evaluation units, persistence lifecycle, modal behavior or reset breadth are demonstrated by the idle views.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
