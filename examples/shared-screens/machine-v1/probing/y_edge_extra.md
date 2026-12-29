# Extra settings — screen design history

**Source:** [y_edge_extra.yaml](y_edge_extra.yaml) · ID `probe-y-edge-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `846961b94a871e46faad65dfef253aad1c7865f634af66d9d8d76b95a78e3201` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_y_edge_double ?? false`, `session.p_y_edge_slow ?? 30`, `session.p_y_edge_reads ?? 1`, `session.p_y_edge_spread ?? 0.02`, `session.p_y_edge_progressive ?? true`, `session.p_y_edge_protected ?? true`, `session.p_y_edge_measure ?? false`, `session.p_y_edge_check ?? false`, `session.p_y_edge_target ?? 0`, `session.p_y_edge_tolerance ?? 0.05`, `session.p_y_edge_history ?? true`, `session.p_y_edge_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [y_edge.md](y_edge.md).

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

Catalogue case 641. All four captures expose only Extra settings and Back immediately underneath it. The 800×480 body is nearly entirely vacant, while 256×144 and 640×172 lack Double touch, and the 360 circle's central band is empty. This is the Y-edge options route, with seven switches and five exact numbers. The desired interface should not diverge arbitrarily from X edge merely because a different count picker was proposed. Proposal 1: heading · accept | root_0 | Use Y edge · Extra settings on large roots and Y edge options on short or round panels, with centered round alignment and matched entry naming. | Keeps the routine identity visible when moving between similar axis tasks. Proposal 2: scroll_area · accept | double | Identify the missing parent condition or collapsed layout. Give a labeled vertical area all remaining height, with Back outside. On large panels use aligned sampling and acceptance columns within this single viewport; preserve full switch rows and all p_y_edge_* bindings. Use a compact right Back strip on the bar as space allows. | Restores continuous reach to all settings including the conditional save controls. Proposal 3: fieldset · revise | check | Keep check, p_y_edge_target and p_y_edge_tolerance in a plain small-gap Acceptance fieldset. Preserve signed Target −9999…9999 and nonnegative Tolerance ± 0…999, each at 0.01 precision. Retain existing change events and inactive values. Add only verified quantity, unit and reference labels. | The supplied numeric domains are not both signed, and no Y reference datum or unit for Target is established. Proposal 4: alert · revise | retry_save | Use a nonclosable inline warning under settings.probe.retry == true with one events.action writing session.probe_retry=true. Keep the full wrapping storage status and original Session only fallback when needed. Show success only from the provider. | An alert has a bounded message and a below-message action; it must not obscure long host details or create a duplicate retry target. Proposal 5: sheet · revise | restore_defaults | After identifying affected drafts, use a screen-local open_key, explicit Cancel/Restore and a brief consequence. Only Restore sets session.probe_reset=true. Back, Cancel and scrim preserve values, and a changed controlling context invalidates the prompt. | A visual sheet does not establish the scope or success of a common probe reset. Checks/uncertainties: Compare direct and y_edge.yaml entry, selected body layout and eligible versus empty fixtures on every supported host and all four displayed sizes. | Test the seven Boolean defaults and overrides, readings 1–5, Slow feed 5–100 by 5, spread 0–1 by 0.01 and target/tolerance boundaries. Preserve Y side, gap and system separately from X. | Test touch swipe versus toggle, wheel and physical traversal to the last settings action. Check Back, focus and scroll after resize and reopening. | Exercise denied, uncertain and confirmed storage outcomes and reset cancellation. No controller action on editing. | The actual acceptance contract, save/reset consumer, populated control fit and blank-body cause are unknown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
