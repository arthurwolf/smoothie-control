# Extra settings — screen design history

**Source:** [surface_inclination_extra.yaml](surface_inclination_extra.yaml) · ID `probe-surface-inclination-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e93ebbc982a1af05fe43183d20837056248e70a08c9a2982d29c8183c4d6ecb4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_surface_inclination_double ?? false`, `session.p_surface_inclination_slow ?? 30`, `session.p_surface_inclination_reads ?? 1`, `session.p_surface_inclination_spread ?? 0.02`, `session.p_surface_inclination_progressive ?? true`, `session.p_surface_inclination_protected ?? true`, `session.p_surface_inclination_measure ?? false`, `session.p_surface_inclination_check ?? false`, `session.p_surface_inclination_target ?? 0`, `session.p_surface_inclination_tolerance ?? 0.05`, `session.p_surface_inclination_history ?? true`, `session.p_surface_inclination_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [surface_inclination.md](surface_inclination.md).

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

Catalogue case 618. Extra settings and Back are clustered at the top on the 800×480 and both short rectangles and on the 360 circle. No sampling, tolerance or storage control is painted. The page should identify Surface inclination while keeping all five exact values and seven independent switches accessible. A degree symbol cannot be inferred for Target from the routine title; Maximum spread explicitly uses mm. Proposal 1: scroll_area · accept | double | Resolve the inclination parent push and selected body root before changing layout. In supported variants restore a vertical fill scroll_area of native labeled switch rows and exact editors. Keep Double touch near Slow feed, Readings near Maximum spread, and positioning options together. At 800×480 use two related columns inside one viewport; at 360 round and 256×144 stack; try a right Back rail at 640×172. Keep Back outside scrolling. | Makes actual settings available instead of an exit-only destination; avoids arbitrary pages. Proposal 2: heading · accept | root_0 | Use Extra settings with Surface inclination context; use a measured short centered variant such as Inclination options on narrow chords while preserving the accessible task name. | Reduces cross-routine editing errors with less overhead than a navigation path. Proposal 3: fieldset · accept | check | Use a plain small-gap acceptance fieldset around check, p_surface_inclination_target and p_surface_inclination_tolerance. Add the verified physical quantity and units to their labels; do not infer degrees from the title. Keep signed and nonnegative 0.01-step drafts distinct; show confirmed validation errors via error_text. | Makes the meaning of tolerance explicit without converting the draft into a range. Proposal 4: alert · revise | storage_status | Under settings.probe.retry == true show one nonclosable warning with a short accurate reason and action_text Retry save. events.action sets session.probe_retry=true. Preserve full wrapping status as detail only when needed and the ordinary Session only fallback. Keep recovery separate from reset. | An alert adjacent to storage_status can duplicate the same error and recovery action. The component's message is capped at 200 characters and six lines. Proposal 5: sheet · revise | restore_defaults | Determine the common reset consumer first. Use open_key with local state, a short verified affected-scope message and explicit Cancel/Restore actions; Restore alone writes session.probe_reset=true. Close without mutation on Back or scrim, invalidate stale confirmation and return focus to the trigger. | Sheet is a screen-local visual overlay and does not establish reset scope, rollback or host acknowledgment. Proposal 6: divider · additional | storage_status | Insert a small unlabeled separator before the persistence status and Retry/Restore block; keep it inside the single scroll viewport and omit the separator if that block is absent. | Stops a host storage message from appearing to be the result of measuring inclination. Checks/uncertainties: Compare surface_inclination.yaml → Extra settings with direct entry and eligible, partially filtered and unsupported profiles. Check the first switch at 144p and complete long switch labels inside round chords. | Test all seven Boolean overrides and independent exact changes: Slow feed 5–100 by 5, readings 1–5, spread 0–1 by 0.01, signed Target and nonnegative tolerance. | Exercise swipe cancellation, wheel and physical traversal through Show uncertainty, storage errors and Restore; check focus, draft and scroll retention, including the parent grid on resize and Back. | Check missing, retryable, denied and acknowledged storage states, one deliberate reset write, no inferred success and no machine request. | No populated capture, verified acceptance units, reset scope or confirmed store response is provided.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
