# Extra settings — screen design history

**Source:** [length_compensation_extra.yaml](length_compensation_extra.yaml) · ID `probe-length-compensation-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8e5ed9ca79d9b3ab1fe2d3fbbd6f65c70ac5f722cef97538a72d12206519f394` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_length_compensation_double ?? false`, `session.p_length_compensation_slow ?? 30`, `session.p_length_compensation_reads ?? 1`, `session.p_length_compensation_spread ?? 0.02`, `session.p_length_compensation_progressive ?? true`, `session.p_length_compensation_protected ?? true`, `session.p_length_compensation_measure ?? false`, `session.p_length_compensation_check ?? false`, `session.p_length_compensation_target ?? 0`, `session.p_length_compensation_tolerance ?? 0.05`, `session.p_length_compensation_history ?? true`, `session.p_length_compensation_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [length_compensation.md](length_compensation.md).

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

Catalogue case 582. The only visible elements are Extra settings and Back near the top on 800×480, 360 round, 256×144 and 640×172. The title gives no indication these are length-compensation options. Even the ordinary storage status is missing. The Tool identifier belongs to the parent; none of these controls is a tool-change or calibration command. Proposal 1: heading · accept | root_0 | Use Extra settings with a concise Length compensation subtitle on roomy panels; use a compact task-specific heading on short panels and a centered two-line version within the round chord. Preserve the route and Back. | Prevents editing the wrong routine's similar-looking options. Proposal 2: scroll_area · revise | double | Use one named vertical fill viewport with small gaps and full-row switch hits. Preserve all five number_input draft handlers and seven controlled switches. Keep Back separate and use fade false if the bottom affordance masks content. | The unconditional 20-pixel fade can obscure a reset target or the last switch on very shallow panels. Proposal 3: section · accept | check | Create noncollapsible small-gap groups for sampling, positioning/mode, tolerance and recorded results; arrange related groups side by side at 800×480 only if they fit in one scrolling body. Keep Target and Tolerance ± with check, preserving signed limits, zero and exact entry. Confirm their units before adding them. Do not infer dependencies from switch names. | Makes high-consequence flags and their associated inputs easier to inspect than an accordion. Proposal 4: alert · revise | storage_status | Bind the actual status text with a neutral fallback, set literal action_text 'Retry save', and use events.action setting probe_retry=true under the existing predicate. Preserve the original wrapping status/button arrangement for long or inaccessible cases, without a second retry. | The alert has restricted message length and no explicit minimum touch height on its generated action. Proposal 5: sheet · revise | restore_defaults | Use a dedicated screen open_key and verified scope. Author Cancel first and Restore second in actions, explicitly closing the sheet on both; only Restore sets session.probe_reset=true. Require input containment, trigger focus restoration and repeat prevention. | Sheet presentation alone does not guarantee safe initial focus, Back handling or the scope of a shared reset. Checks/uncertainties: Follow length_compensation_extra.yaml with tools 1 and 999 and nondefault lengths. Check all size roots, including long title on round and readable first micro switch. | Verify explicit false overrides, slow feed 5–100 by 5, readings 1–5, spread 0–1 mm, Target ±9999, tolerance 0–999 and hundredths. Retain tool and length through unrelated edits. | Exercise swipe versus toggle, wheel, physical controls and keyboard through retry/reset, cancellation, resize and Back. Check storage denied, unknown and confirmed outcomes; no automatic request on reconnect. | No populated form, controller criterion, reset ownership or storage acknowledgement contract is available.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
