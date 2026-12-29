# Extra settings — screen design history

**Source:** [edge_angle_extra.yaml](edge_angle_extra.yaml) · ID `probe-edge-angle-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0c973f5e62e3ec9fd084d8d0fd0c1cc5b8ab6d5ca04811d17bbdd5bdbc50323f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_edge_angle_double ?? false`, `session.p_edge_angle_slow ?? 30`, `session.p_edge_angle_reads ?? 1`, `session.p_edge_angle_spread ?? 0.02`, `session.p_edge_angle_progressive ?? true`, `session.p_edge_angle_protected ?? true`, `session.p_edge_angle_measure ?? false`, `session.p_edge_angle_check ?? false`, `session.p_edge_angle_target ?? 0`, `session.p_edge_angle_tolerance ?? 0.05`, `session.p_edge_angle_history ?? true`, `session.p_edge_angle_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [edge_angle.md](edge_angle.md).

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

Catalogue case 566. The 800×480 and 640×172 views show only Extra settings and a high Back button, with the same absence on the 360 circle and 256×144. The visible heading cannot distinguish this task from another probe routine. The supplied fields include a linear Maximum spread in mm, but neither Target nor Tolerance identifies an angular quantity. Proposal 1: heading · accept | root_0 | Use Edge angle with compact Extra settings context. Keep the task name visible on round and micro variants without a decorative second title. | Distinguishes this routine's settings from displacement or hole-centre options. Proposal 2: scroll_area · accept | double | Resolve the body visibility issue before sizing. Use a vertical fill area with a trailing affordance, preserving original session keys and exact number_input paths. Pair Double touch with Slow feed and Readings with Maximum spread; keep positioning switches together. Use two balanced related groups at 800×480, stacked at 256×144 and round; reserve a right Back strip on the bar. | Makes all options reachable without hiding them in accordion panels. Proposal 3: fieldset · accept | check | Use a plain small-gap evaluation fieldset around the check switch, Target and Tolerance ±. State the actual evaluated quantity and units once verified; retain Maximum spread · mm outside it. Preserve original limits and steps even when checking is off unless the controller contract says otherwise. | Avoids confusing linear repeatability and the quantity being tested. Proposal 4: alert · revise | storage_status | Set action_text literally to 'Retry save', bind only text to settings.probe.status with a truthful pending/missing fallback, and attach events.action setting session.probe_retry=true under settings.probe.retry == true. Retain original wrapping status and one full-size button if content exceeds alert limits. | action_text is a decode-time literal, not a bindable alert property. The small alert's message and action can also outgrow the viewport. Proposal 5: sheet · revise | restore_defaults | Use a dedicated screen open_key and a verified scope summary, with Cancel and Restore in actions. Only confirmed Restore raises session.probe_reset and closes. Verify overlay input containment, scrim dismissal, physical Back and trigger focus restoration before use. | A confirmation is warranted, but the generic reset flag does not establish the affected routine and sheet expansion alone does not intercept Back. Checks/uncertainties: Check the normal Edge angle extra push, direct entry, root selection and missing versus excluded profile. Measure paired 800×480 sections, compact first switch, round chord and bar exit. | Test each original switch, including default-true protection, and read count 1–5. Check slow feed 5–100 by 5, spread 0 and 1, signed Target ±9999 and tolerance 0–999 by 0.01. | Verify the angle and line-span drafts survive switching modes, editing, Back and resize. Test swipe versus switch activation, keyboard, encoder, joystick and buttons through storage actions. No probe request or inferred save success. | The actual edge evaluation criterion, reset ownership, host status vocabulary and reason the body did not paint are unknown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
