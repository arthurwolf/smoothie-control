# Extra settings — screen design history

**Source:** [three_point_circle_extra.yaml](three_point_circle_extra.yaml) · ID `probe-three-point-circle-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ba468ebaf862d29d6f307c824b919a8637ae3734685d573bd6b96d07bbccbf99` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_three_point_circle_double ?? false`, `session.p_three_point_circle_slow ?? 30`, `session.p_three_point_circle_reads ?? 1`, `session.p_three_point_circle_spread ?? 0.02`, `session.p_three_point_circle_progressive ?? true`, `session.p_three_point_circle_protected ?? true`, `session.p_three_point_circle_measure ?? false`, `session.p_three_point_circle_check ?? false`, `session.p_three_point_circle_target ?? 0`, `session.p_three_point_circle_tolerance ?? 0.05`, `session.p_three_point_circle_history ?? true`, `session.p_three_point_circle_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [three_point_circle.md](three_point_circle.md).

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

Catalogue case 628. At 800×480 and 640×172 Back appears directly below Extra settings rather than after an accessible body. The 256×144 and 360 round views also expose no options or storage feedback. The seven switches and five exact numbers belong to the three-point-circle plan; Readings is a separate 1–5 setting and must not be interpreted as changing the geometric number of contacts. Proposal 1: scroll_area · accept | double | Resolve the parent three_point_circle_extra push, selected guards and body bounds. Restore all settings and storage actions in a vertical fill scroll_area with small gaps, switch labels sharing the full hit row and contrasting exact editors. Pair sampling and approach groups on 800×480; use one column on round and 144p, and a right Back rail on the bar. Avoid hiding rows based on presumed dependencies. | Restores a complete usable option list without making the exit the only action. Proposal 2: heading · revise | root_0 | Keep Three-point circle as the visible context and Extra settings as subtitle where possible. On compact roots use a measured Three-point options or Three-point circle heading with full accessible task identity and matching entry terminology. | Circle options could refer to other circle routines. The accessible name alone will not distinguish them visually. Proposal 3: fieldset · accept | check | Use a plain small-gap check fieldset with Target and Tolerance ± immediately adjacent to their switch. Confirm which circle quantity is checked and its unit before labeling. Keep the signed target and nonnegative tolerance at their authored 0.01 resolution; leave spread separate. | Avoids assuming that a target is necessarily diameter or that spread is the acceptance band. Proposal 4: alert · accept | storage_status | For a true settings.probe.retry condition show a persistent warning with the actual reason and Retry save action setting session.probe_retry=true. Retain full wrapping text for long reasons and Session only for missing status. Do not treat the retry flag as a save acknowledgement. | Makes the status actionable without losing the draft or relying on a timeout. Proposal 5: sheet · revise | restore_defaults | Verify the actual consumer, then use a local open_key, short scope-specific consequence and explicit Cancel/Restore buttons. Only Restore sets session.probe_reset=true; Back, scrim and Cancel dismiss without altering drafts. Preserve authorization and focus return, and verify the smallest action-row fit. | The common probe_reset flag has no documented local scope here. An overlay cannot guarantee safe cancellation or an accurate success indication. Proposal 6: divider · additional | storage_status | Separate the actual store status/retry block from Keep history and Show uncertainty with a small horizontal divider, without a secondary instruction or action. | Prevents the local history preference from reading as a successful save acknowledgment. Checks/uncertainties: Trace the push from three_point_circle.yaml and direct route with populated, partial and genuinely unavailable profiles. Inspect every size's first switch and last action bounds. | Test true-default flags explicitly set false, Slow feed 5–100 by 5, Readings 1–5, spread 0–1 in hundredths, Target ±9999 and Tolerance ± 0–999. Check that the parent geometry and frame do not change during normal edits. | Verify touch swipe cancellation, wheel, keyboard, joystick, rotary and two-button traversal, focus after retry visibility changes, and scroll/draft retention after Back and resize. | Exercise missing storage status, denial, pending and confirmed persistence, repeated reset and cancellation. No measurement or offset request may result. | The acceptance criterion and units, reset scope, storage lifecycle and populated display are unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
