# Extra settings — screen design history

**Source:** [round_boss_extra.yaml](round_boss_extra.yaml) · ID `probe-round-boss-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5ea63235766000b125b3ce4f95a93b11f7aa1cf6a8dd9be7c3eadd606e5685f3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_round_boss_double ?? false`, `session.p_round_boss_slow ?? 30`, `session.p_round_boss_reads ?? 1`, `session.p_round_boss_spread ?? 0.02`, `session.p_round_boss_progressive ?? true`, `session.p_round_boss_protected ?? true`, `session.p_round_boss_measure ?? false`, `session.p_round_boss_check ?? false`, `session.p_round_boss_target ?? 0`, `session.p_round_boss_tolerance ?? 0.05`, `session.p_round_boss_history ?? true`, `session.p_round_boss_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [round_boss.md](round_boss.md).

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

Catalogue case 609. Extra settings and Back sit at the top of every supplied idle capture, including a wide empty 800×480 body and a vacant 360 circle. On the 640×172 bar and 256×144 micro screen Back takes a full row before any editable parameter. No visible indication identifies the Round boss draft. Seven controlled switches already exist, so the task is to recover and organize their display rather than introduce another mode picker. Proposal 1: heading · accept | root_0 | Name 'Round boss' with an 'Extra settings' subtitle, or short 'Boss options' on constrained roots with corresponding entry terminology. | Keeps the external-feature routine identifiable during edits. Proposal 2: scroll_area · accept | double | Resolve the missing body before reflow. Provide a single growing vertical viewport; use adjacent related groups on 800×480, a right-hand Back control on the bar and a single column inside round and micro bounds. Keep the full labeled switch rows and session bindings. | Reclaims space beneath the top-only exit for working controls. Proposal 3: section · revise | protected | Use noncollapsible section groups with gap small and rule false on 800×480 where their structure helps scanning. On compact roots use lightweight field pairs and a small divider before storage. Keep all seven switches independent, with Tolerance check, Target and Tolerance ± together. Require verified quantity and units. | Four section headers, their default rules and nested column gaps are excessive on short roots. Measure only is a policy, not proof that positions are protected or offsets will not change. Proposal 4: alert · revise | storage_status | Use a single warning alert with closable false and action_text Retry save under settings.probe.retry == true. Wire events.action to session.probe_retry=true, preserve full wrapping storage_status and the Session only fallback where required, and retain truthful provider outcomes. | Retry permission is not the actual message, and alert truncation could conceal a detailed error. Proposal 5: sheet · revise | restore_defaults | Confirm the affected scope first. Use a local open_key and explicit Cancel and Restore in sheet.actions. Only Restore sets session.probe_reset=true; dismiss all other paths without writes. Preserve host authorization and focus return. | The common reset key's effect is not proven to be boss-only. Proposal 6: empty_state · accept | root_0 | For a genuinely empty filtered body show 'Boss options unavailable' with the known cause, retaining Back. | Prevents a blank page from masquerading as a completed setup. Checks/uncertainties: Trace the push from round_boss.yaml and check actual visibility, first accessible switch, long scrolling content and chord-safe hit areas at all four dimensions. | Check true-default false overrides, Double touch and Slow feed separately, readings 1/5, spread 0/1, Target ±9999 and tolerance 0/999 including hundredths; retain parent diameter and work system. | Test touch drag versus tap, wheel, keyboard, joystick, encoder and two-button traversal to conditional Retry and Restore. Verify return and resize do not write options. | Use simulated pending, denied and confirmed store responses; test cancel and scope-specific reset without machine requests. | The populated configuration, acceptance meaning, storage acknowledgment and reset boundaries cannot be established from these captures.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
