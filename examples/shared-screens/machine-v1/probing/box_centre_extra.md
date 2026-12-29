# Extra settings — screen design history

**Source:** [box_centre_extra.yaml](box_centre_extra.yaml) · ID `probe-box-centre-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a12acfcdb29fb7148c26f1eb0e8a12a6860be697ce3b57294d96351d5eb866a6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_box_centre_double ?? false`, `session.p_box_centre_slow ?? 30`, `session.p_box_centre_reads ?? 1`, `session.p_box_centre_spread ?? 0.02`, `session.p_box_centre_progressive ?? true`, `session.p_box_centre_protected ?? true`, `session.p_box_centre_measure ?? false`, `session.p_box_centre_check ?? false`, `session.p_box_centre_target ?? 0`, `session.p_box_centre_tolerance ?? 0.05`, `session.p_box_centre_history ?? true`, `session.p_box_centre_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [box_centre.md](box_centre.md).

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

Catalogue case 550. The Box centre Extra settings page shows the generic Extra settings title with Back directly beneath it at every supplied size. No eligible switch or numeric field is visible, even at 800×480. On 360 round the top group fits but the middle remains empty; 256×144 and 640×172 also lack a first edit. This is not evidence that settings are genuinely unavailable. The original session-bound switches are appropriate for independent choices and should remain full-row targets. Tolerance and Maximum spread are distinct; the source does not establish that Target uses millimetres or that any field becomes inapplicable when a switch is off. Proposal 1: scroll_area · accept | double | Check resolved guards and body height via box_centre → Extra settings. Restore a growing vertical viewport between the compact routine-qualified title and Back, moving Back to a right column on the short bar. Use a single scroll flow with two related columns at 800×480 when measured widths permit. Keep switch labels on the switch surface and exact inputs visually distinct. | Makes the invisible preferences reachable without adding pages or sacrificing the return route. Proposal 2: fieldset · accept | check | Use a plain, small-gap tolerance fieldset with the existing check switch and exact Target and Tolerance ± inputs. Use a short legend that identifies the verified quantity and units. Do not disable or erase drafts just because check is off unless the existing contract requires it. | Separates the tolerance band from Maximum spread and the parent's spacing. Proposal 3: alert · revise | storage_status | Keep settings.probe.retry == true as the original eligibility guard. If the status is short and verified, use a nonclosable alert with action_text:Retry save and events.action setting session.probe_retry=true. Otherwise preserve full wrapping text and one separate existing Retry button. Do not infer persistence from issuing the flag. | Retry eligibility alone does not establish a failed transaction or bounded message. The alert action cannot independently follow a busy state. Proposal 4: sheet · revise | restore_defaults | Confirm the exact scope, then present Cancel and explicit Restore in a measured review surface; use inline review if the sheet cannot fit. Recheck routine context, clear only local review state on dismissal, and preserve the single probe_reset write on confirmation. | The shared probe_reset flag has unspecified scope. A small sheet's 70% width plus wide padding can leave insufficient room for two actions on the circle or micro root. Checks/uncertainties: Enter via box_centre.yaml and inspect actual visibility and body bounds in supported, filtered and missing context cases. | Test double, progressive, protected, measure, check, history and uncertainty with original defaults and keys. Verify slow feed 5–100/5, readings 1–5, spread 0–1/0.01, signed Target ±9999 and tolerance 0–999/0.01. | Check focus and touch reveal through storage, Retry and Restore on all four sizes, including long status, rotary/button/joystick navigation and valid draft retention on resize and Back. No machine command. | No populated body, verified tolerance quantity, saving protocol, reset scope or definitive explanation of the missing form is supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
