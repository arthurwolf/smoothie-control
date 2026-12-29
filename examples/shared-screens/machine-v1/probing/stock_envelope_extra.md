# Extra settings — screen design history

**Source:** [stock_envelope_extra.yaml](stock_envelope_extra.yaml) · ID `probe-stock-envelope-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f4bffb1a30618846f9121c8e545988991add0145fe8e006b96a58ac38d6a71ef` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_stock_envelope_double ?? false`, `session.p_stock_envelope_slow ?? 30`, `session.p_stock_envelope_reads ?? 1`, `session.p_stock_envelope_spread ?? 0.02`, `session.p_stock_envelope_progressive ?? true`, `session.p_stock_envelope_protected ?? true`, `session.p_stock_envelope_measure ?? false`, `session.p_stock_envelope_check ?? false`, `session.p_stock_envelope_target ?? 0`, `session.p_stock_envelope_tolerance ?? 0.05`, `session.p_stock_envelope_history ?? true`, `session.p_stock_envelope_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [stock_envelope.md](stock_envelope.md).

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

Catalogue case 616. Extra settings and a top-positioned Back are visible on all four simulated roots. The 800×480 screen is almost entirely unused, the 360 circle has no options in its middle band, and neither short rectangle exposes Double touch. Seven switches already use independent session flags. Keep history and Show uncertainty are preferences, not evidence of saved configuration or completed stock readings. Proposal 1: scroll_area · revise | double | Use the controlled switch rows in one accessible fill scroll_area after tracing the stock parent and ancestor bounds. Lay out sampling and positioning groups side by side on 800×480, stack on 360 and 144p and reserve right Back on 640×172. Where genuinely needed, add a passive sibling text readout bound to the same effective Boolean; keep the full switch hit area clear and avoid fade over the last action. | Switch has no On/Off-text property, its literal label is not bindable and the transparent hit button covers the entire component. A second status overlay must not intercept the switch. Proposal 2: heading · accept | root_0 | Use Extra settings as the heading with Stock envelope as routine context; on constrained chords use a centered short stock-specific heading with the full accessible task name. | Distinguishes the draft being edited with less overhead than a new app bar. Proposal 3: fieldset · accept | check | Group check, p_stock_envelope_target and p_stock_envelope_tolerance in a plain small-gap stock tolerance fieldset. Label the actual checked quantity and unit after confirming the contract. Preserve signed target, nonnegative tolerance, 0.01 steps and existing visibility; bind error_text only to validated errors. | Prevents mistaking Maximum spread for the acceptance tolerance; adds a short legend. Proposal 4: alert · accept | retry_save | When settings.probe.retry is true, show a nonclosable warning alert with the reported storage reason and Retry save action setting session.probe_retry=true. Keep the full wrapping status when necessary and the Session only fallback outside error states. Do not infer completion from the flag. | Puts recovery beside its cause rather than relying on a transient message. Proposal 5: sheet · revise | restore_defaults | Verify the store consumer and affected drafts first. Use a local open_key and an explicit consequence with Cancel and Restore in the actions slot. Only Restore writes session.probe_reset=true. Ensure safe initial focus, Back/scrim dismissal, focus restoration and no hidden duplicate reset; retain authorization and an alternate fitting confirmation presentation if necessary. | The shared probe_reset flag has no demonstrated scope, and the sheet's scrim is itself a focusable button. Proposal 6: empty_state · additional | double | If final profile filtering demonstrably removes all stock options, replace only the missing form with a small Stock options unavailable state and verified reason, retaining the normal exit and independently valid recovery actions. | Distinguishes a genuine lack of settings from a collapsed body or absent review fixture. Checks/uncertainties: Inspect the actual stock_envelope.yaml push, each selected size root and the first complete switch. Compare empty, partial and full cases across shared hosts. | Test false overrides of true defaults, Slow feed 5–100 by 5, readings 1–5, spread 0–1, target ±9999 and tolerance 0–999 at 0.01. Preserve parent spacing and frame. | Test touch scroll versus switch activation, keyboard, wheel, encoder, joystick and two-button traversal to Retry and Restore, return and resize. | Verify one retry flag per allowed activation, host denial/pending/acknowledgment, and no reset on dismissal or machine action from editing. | The storage provider, reset scope, stock acceptance quantity and populated layout cannot be verified here.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
