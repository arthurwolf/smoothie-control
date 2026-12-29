# Extra settings — screen design history

**Source:** [outside_corner_extra.yaml](outside_corner_extra.yaml) · ID `probe-outside-corner-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `85f5a77c3b1c504a74984dc79d8def9ee9c615b5ae2fa33464c72d7a669839f5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_outside_corner_double ?? false`, `session.p_outside_corner_slow ?? 30`, `session.p_outside_corner_reads ?? 1`, `session.p_outside_corner_spread ?? 0.02`, `session.p_outside_corner_progressive ?? true`, `session.p_outside_corner_protected ?? true`, `session.p_outside_corner_measure ?? false`, `session.p_outside_corner_check ?? false`, `session.p_outside_corner_target ?? 0`, `session.p_outside_corner_tolerance ?? 0.05`, `session.p_outside_corner_history ?? true`, `session.p_outside_corner_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [outside_corner.md](outside_corner.md).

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

Catalogue case 587. The same generic Extra settings title and upper Back appear on all four simulated sizes. The 800×480 blank region cannot be explained solely by crowding; there is no visible preference even at the 360 middle chord. Outside corner's approach and proposed G system must survive this detour. The source has seven switches plus five exact numeric fields, not seven total settings. Proposal 1: heading · accept | root_0 | Add Outside corner to the existing Extra settings heading, using a short two-line centered variant on the circle and compact role on the short rectangles. Keep the settings name recognizable from its parent. | Identifies the correct routine without relying on a generic title or hidden tooltip. Proposal 2: scroll_area · revise | double | Trace the original outside_corner_extra.yaml push and ancestor conditions. Use one named vertical fill area with nonshrinking rows and an unobscured end cue. Put paired groups in a common wide flow, measured single-column rows on micro/round and Back in a separate bar column. Retain all twelve preference handlers. | A fixed fade can obscure Restore defaults and a grouped wide form must not disrupt the authored physical-control sequence. Proposal 3: fieldset · accept | check | Place Tolerance check, the signed Target and Tolerance ± in a small-gap plain fieldset. Keep zero and hundredth precision, persistent labels, distinct editor fills and original session draft handlers. Add the verified criterion and units; do not guess X, Y or frame from the routine name or hide fields on check-off without consumer evidence. | Reduces ambiguity over what a corner tolerance applies to while preserving exact input. Proposal 4: alert · revise | retry_save | Use literal action_text 'Retry save', bindings.text from the actual provider with a neutral absent-status fallback and events.action raising probe_retry under the original predicate. Retain the existing wrapping status/button pair where an alert cannot fit. | The alert's bounded message and generated action may not preserve full storage information and touch size. Proposal 5: sheet · revise | restore_defaults | Verify scope, open a dedicated screen-keyed sheet and place Cancel before Restore in actions. Close locally on cancel, scrim or Back; set probe_reset once only on deliberate Restore and close. Verify return focus and interruption cancellation. | The stated reset consequence and modal Back behavior are not established by the shared Boolean flag or expansion. Checks/uncertainties: Check X/Y signs, Gap, unequal steps and work-system values before and after preference editing. Exercise all seven switches in both states and explicit false overrides. | Verify slow feed 5–100, spread 0–1 mm, negative and zero Target, zero tolerance, invalid exact entry and cancellation. Preserve existing availability on check-off. | Inspect micro first row, round chord, bar exit, wide grouping and both themes. Test swipe, wheel, keyboard, joystick, encoder and buttons to retry/reset. Verify denial, uncertain outcome and no automatic probing or replay. | Evaluation units, reset breadth, host feedback and actual selected body geometry remain unknown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
