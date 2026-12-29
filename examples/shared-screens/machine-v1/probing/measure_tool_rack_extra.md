# Extra settings — screen design history

**Source:** [measure_tool_rack_extra.yaml](measure_tool_rack_extra.yaml) · ID `probe-measure-tool-rack-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `972d460ef2c44cdbd8f3ae412f512383e73589f94d9dcd2bcd74100406922ce9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_measure_tool_rack_double ?? false`, `session.p_measure_tool_rack_slow ?? 30`, `session.p_measure_tool_rack_reads ?? 1`, `session.p_measure_tool_rack_spread ?? 0.02`, `session.p_measure_tool_rack_progressive ?? true`, `session.p_measure_tool_rack_protected ?? true`, `session.p_measure_tool_rack_measure ?? false`, `session.p_measure_tool_rack_check ?? false`, `session.p_measure_tool_rack_target ?? 0`, `session.p_measure_tool_rack_tolerance ?? 0.05`, `session.p_measure_tool_rack_history ?? true`, `session.p_measure_tool_rack_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [measure_tool_rack.md](measure_tool_rack.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 584. All four idle views show only Extra settings and an upper Back button. The 800×480 body has ample unused room, while 256×144 and 640×172 need careful heading/exit reservation. No rack-specific status, settings or error is painted. Readings is a repeat count, not the number of tools or progress through the rack. Proposal 1: heading · accept | Extra settings | Name the parent explicitly, for example Tool rack · Extra settings, with a compact centered two-line heading on the circle and a measured short role on 256×144. Keep the parent route unchanged. | Reduces the likelihood of changing another probing routine's saved policy. Proposal 2: scroll_area · revise | double | First inspect the actual rack entry and effective visibility. Use a named fill viewport with small gaps, nonshrinking full-width switch roots and measured labels, one or two group columns by available width and an unobscured end cue. Keep Back outside with the bar exit at right. | The proposed fade has a fixed 20-pixel footprint; a full-width row does not enlarge a switch's track, and a growing viewport alone does not repair a hidden ancestor. Proposal 3: fieldset · accept | check | Group check, Target and Tolerance ± under a compact plain tolerance legend. Keep signed Target −9999–9999 and nonnegative Tolerance 0–999 at 0.01 precision with persistent labels and contrasting edit fields. Add units only after verifying the rack criterion. Keep current availability unless verified semantics justify a dependency. | Associates the acceptance rule with its proposed values rather than presenting unexplained numbers. Proposal 4: alert · revise | retry_save | Use a conditional nonclosable warning with literal Retry save action_text, actual status binding and events.action setting session.probe_retry=true. Retain wrapping text and the original single retry button if the full status or usable target does not fit. | Alert content can truncate and retry is an intent, not an acknowledgement. Proposal 5: sheet · revise | restore_defaults | Use a dedicated screen open_key, confirmed scope and a measured Cancel/Restore action row. Cancel, scrim and Back close only. Restore writes probe_reset=true once and closes, with no action attached to dismissal. | The shared reset flag has no rack identifier. Scope, default focus and physical dismissal must be verified. Checks/uncertainties: Check all seven Boolean controls independently and slow feed 5–100 by 5, reads 1–5, spread 0–1 by 0.01, signed Target and nonnegative tolerance. Keep the two rack endpoints unchanged unless explicitly in reset scope. | Check round switches, short-bar rail and micro first/last rows with translated labels. Exercise swipe, wheel, encoder, joystick, buttons and keyboard editing, cancellation and resize. | Verify storage denial, retry and uncertain outcome, shared reset effects and no batch execution or automatic replay. | The criterion's per-tool versus batch semantics, actual reset keys, setting-provider lifecycle and body visibility are unresolved.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
