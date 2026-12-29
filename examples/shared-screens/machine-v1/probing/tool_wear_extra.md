# Extra settings — screen design history

**Source:** [tool_wear_extra.yaml](tool_wear_extra.yaml) · ID `probe-tool-wear-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ff8da80ef1dcb18572d1cbf83863fb602926d7282d2886083a9660a5dd0d8b6d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_tool_wear_double ?? false`, `session.p_tool_wear_slow ?? 30`, `session.p_tool_wear_reads ?? 1`, `session.p_tool_wear_spread ?? 0.02`, `session.p_tool_wear_progressive ?? true`, `session.p_tool_wear_protected ?? true`, `session.p_tool_wear_measure ?? false`, `session.p_tool_wear_check ?? false`, `session.p_tool_wear_target ?? 0`, `session.p_tool_wear_tolerance ?? 0.05`, `session.p_tool_wear_history ?? true`, `session.p_tool_wear_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [tool_wear.md](tool_wear.md).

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

Catalogue case 634. At 800×480 the generic Extra settings title and Back leave nearly all available height unused. On 360 round the widest region is blank and both 256×144 and 640×172 lack any first setting. The separate Wear loss limit belongs to the parent; this screen carries a signed Target, symmetric tolerance and Maximum spread. Treating these as one threshold or a measured wear chart would misstate the data. Proposal 1: heading · accept | root_0 | Use Tool wear · Extra settings on roomy panels and Wear options on compact roots, with consistent entry naming and centered round alignment. | Identifies the draft being changed rather than relying on navigation memory. Proposal 2: scroll_area · accept | double | Investigate missing parent visibility and height. Allocate a labeled fill viewport between heading and fixed Back. Use two aligned groups side by side within the same viewport at 800×480, single-column elsewhere, and a right exit on 640×172. Keep switch labels and tracks on one row, all existing session bindings and exact fields. | Recovers the settings and puts storage and reset within continuous reach instead of leaving Back at the top. Proposal 3: fieldset · accept | check | Use a plain small-gap tolerance group containing check, p_tool_wear_target and p_tool_wear_tolerance. Name the measured quantity and units only after confirming the wear contract. Keep numeric values intact when toggling; gate fields only if the contract requires it. | Associates the criterion with its controlling option without inventing a tolerance interval. Proposal 4: segmented_control · revise | p_tool_wear_reads | Only trial on a measured wide layout with a visible Readings caption, unique local string bind and controlled text(session.p_tool_wear_reads ?? 1). Map only recognized keys to numeric 1–5 on change. Retain exact entry, use it alone on compact roots, and omit the alternate picker if draft cancellation or reset synchronization is unreliable. | A 1–5 segmented control fits the item limit but its label is not drawn, five controls add focus cost, and a second editor can compete with an uncommitted exact draft. Proposal 5: alert · revise | retry_save | Show a nonclosable warning only on settings.probe.retry == true, with a concise reported reason, full wrapping detail when needed and one Retry save action setting session.probe_retry=true. Preserve the normal Session only fallback and wait for provider status. | The alert cannot guarantee complete storage error text, and retry=true does not establish persistence failure details. Proposal 6: sheet · revise | restore_defaults | Verify actual reset scope. Choose a sheet size and action layout that fit both controls, using a named local open_key and a short consequence. Only Restore writes session.probe_reset=true. Dismiss safely without writes; retain host guards and focus restoration. | A small sheet uses 70% width, capped at 220 px, with wide padding and nonshrinking actions. It may not fit Cancel and Restore on micro or round. Proposal 7: key_value · additional | root_0 | On roomy roots add Draft tool with the validated tool-wear target number, not a mounted-tool claim. Keep the same effective context as the parent and avoid duplicating an unknown value. | Helps prevent applying criteria to a different intended tool after a detour. Checks/uncertainties: Test all sizes with actual tool_wear parent context, seven independent switch changes, signed Target ±9999, zero tolerance/spread, precise limits and the parent loss limit remaining distinct. | Check all readings choices, default/reset, exact cancellation, switch swipe versus activation and wheel/keyboard/rotary/joystick/button focus to the last action. | Test absent status, retry denial, pending and confirmed outcomes, reset cancellation and shared effects. No probe requests; preserve scroll and draft on return. | The actual storage/reset consumer, acceptance units, target validity and populated layout are unseen.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
