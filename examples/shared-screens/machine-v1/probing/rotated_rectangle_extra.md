# Extra settings — screen design history

**Source:** [rotated_rectangle_extra.yaml](rotated_rectangle_extra.yaml) · ID `probe-rotated-rectangle-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cb0eec3676a2feae5763aa2c5829fe246125c7fbdf8b43e8ff04864482cfb5ae` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_rotated_rectangle_double ?? false`, `session.p_rotated_rectangle_slow ?? 30`, `session.p_rotated_rectangle_reads ?? 1`, `session.p_rotated_rectangle_spread ?? 0.02`, `session.p_rotated_rectangle_progressive ?? true`, `session.p_rotated_rectangle_protected ?? true`, `session.p_rotated_rectangle_measure ?? false`, `session.p_rotated_rectangle_check ?? false`, `session.p_rotated_rectangle_target ?? 0`, `session.p_rotated_rectangle_tolerance ?? 0.05`, `session.p_rotated_rectangle_history ?? true`, `session.p_rotated_rectangle_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [rotated_rectangle.md](rotated_rectangle.md).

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

Catalogue case 606. At 800×480 the generic Extra settings title and Back occupy only the upper strip. At 640×172 and 256×144 the same placement leaves no visible controls; the circle's broad central band is blank. These views reveal neither the active rectangle context nor any storage state. The signed Target and Tolerance ± are not established as angular or linear just because the parent has both types of quantities. Proposal 1: heading · revise | root_0 | Use a heading with Rotated rectangle and Extra settings subtitle where space permits; use a compact Rotated rectangle options treatment or retain the routine title with full accessible context on the short roots. Match the originating link without renaming unrelated callers. | Rectangle options alone can lose the distinction between rotated and ordinary rectangle routines. Proposal 2: scroll_area · accept | double | Trace the empty body predicate and resolved bounds. Restore a labeled fill viewport with continuous switch and numeric rows. Use paired acquisition and tolerance columns at 800×480, single-column chord-aware rows on round and micro, and right Back on the bar. Preserve original p_rotated_rectangle_* session bindings. | Exposes the options while keeping the surrounding shell stationary. Proposal 3: fieldset · accept | check | Put Tolerance check, signed Target and Tolerance ± together. Establish the checked quantity from the routine before labeling mm or degrees. Keep exact hundredths, no automatic conversion, no hidden conditional clearing and only verified error_text. | Prevents mistaking a linear tolerance for an angular one. Proposal 4: alert · revise | retry_save | Under settings.probe.retry == true use one nonclosable warning with a concise real reason and events.action setting session.probe_retry=true. Retain full wrapping storage_status when needed; preserve Session only fallback and remove duplicate Retry controls. | A six-line, 200-character alert cannot be the sole carrier of arbitrary storage details. Proposal 5: sheet · revise | restore_defaults | Confirm the consumer's scope, then open a local-key sheet with a short exact consequence and explicit Cancel/Restore. Write session.probe_reset=true only on Restore. Test focus and Back dismissal; do not use a modal that cannot expose both actions on the smallest root. | The shared flag does not identify whether geometry, work system or other routines are reset. Proposal 6: empty_state · revise | root_0 | Use a small neutral state identifying rotated-rectangle options only when the actual final eligible option set is empty. Keep existing storage recovery if independently relevant and retain Back. | A generic Rectangle options unavailable message loses the routine distinction and cannot explain a layout or fixture fault. Checks/uncertainties: Enter from rotated_rectangle.yaml and directly; compare actual guards and measured body at all four sizes and across inherited themes. | Exercise seven true/false overrides, Slow feed 5–100 by 5, readings 1–5, spread 0–1, signed target ±9999 and tolerance 0–999 by 0.01. Preserve angle, dimensions and target work frame. | Test swipe cancellation over Protected positioning, keyboard, encoder, joystick and buttons through storage and reset; return and resize with focus and valid drafts. | Check retry and reset denial, repeated attempts and actual acknowledgment; no controller actuation. | Reset scope, persistence states, acceptance quantity and supported populated layout remain unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
