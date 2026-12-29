# Extra settings — screen design history

**Source:** [outside_width_extra.yaml](outside_width_extra.yaml) · ID `probe-outside-width-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `43215bfaf432568d87cf4dfb2584d6abbc5dd4e140de81ac2dc8bc82305f080e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_outside_width_double ?? false`, `session.p_outside_width_slow ?? 30`, `session.p_outside_width_reads ?? 1`, `session.p_outside_width_spread ?? 0.02`, `session.p_outside_width_progressive ?? true`, `session.p_outside_width_protected ?? true`, `session.p_outside_width_measure ?? false`, `session.p_outside_width_check ?? false`, `session.p_outside_width_target ?? 0`, `session.p_outside_width_tolerance ?? 0.05`, `session.p_outside_width_history ?? true`, `session.p_outside_width_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [outside_width.md](outside_width.md).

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

Catalogue case 589. Only Extra settings with a top Back strip is painted at 800×480, 360 round, 256×144 and 640×172. The title is indistinguishable from outside-corner options. The parent axis and spacing are important context, but the extra screen's count and spread are proposed sampling preferences, not a width measurement or a setting-confirmation signal. Proposal 1: heading · accept | Extra settings | Use a task heading identifying Outside width and Extra settings. Keep the short identity on the 256×144 and 640×172 roots and center a measured two-line title on the round panel. Do not imply that the settings are already applied. | Differentiates outside-width settings from the nearly identical corner settings. Proposal 2: scroll_area · revise | double | Check normal entry and ancestor visibility; use one labeled vertical fill area with a measured scroll cue, nonshrinking full-width switch roots and exact fields. Disable fade if it covers the final target. Preserve the wide related groups, single round/micro flow and separate bar Back. | A fixed fade is not conditional on actual overflow and can conceal final controls. Proposal 3: section · accept | check | Use noncollapsible small-gap groups for sampling, positioning/mode, tolerance and recording. Keep Readings next to Maximum spread · mm; pair check with Target and Tolerance ±. Confirm the target definition and units before labeling. Preserve exact input, signed bounds, zeros and all existing availability conditions. | Separates repeatability criteria from the desired width criterion without hiding either. Proposal 4: alert · revise | storage_status | Use a nonclosable warning only under settings.probe.retry == true, binding text to known storage status with a neutral fallback, literal action_text 'Retry save' and events.action setting session.probe_retry=true. Keep the original wrapping status and one visible button if necessary. | The generated action and six-line message may reduce readability on constrained displays. Proposal 5: sheet · revise | restore_defaults | Use a screen-owned open_key with a verified consequence and measured Cancel/Restore action row. Close without preference writes on Cancel, Back, close or scrim; only Restore raises probe_reset once. Require containment and focus restoration. | The reset's true scope and device Back behavior are not implied by a sheet. Checks/uncertainties: Test X and Y parent drafts and spacing extremes before and after changing each of the seven switches. Confirm defaults can be overridden with false without affecting adjacent fields. | Check 5–100 mm/min slow feed, spread 0–1 mm, Target ±9999 and tolerance 0–999 by 0.01. Do not erase values when check is off. | Measure first and last rows, long translated protection labels and all four exit arrangements. Swipe without toggling; traverse by encoder, keyboard, joystick and buttons. Verify retry denial, unknown outcome, confirmed persistence and return/resize without replay or probing. | The evaluation target, unit, persistence flags' consumption and actual layout selection are not established.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
