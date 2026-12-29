# Extra settings — screen design history

**Source:** [z_surface_extra.yaml](z_surface_extra.yaml) · ID `probe-z-surface-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `97cc0dcde88653c65d3f0a4758a011d4da0c2b3a1edd909ef726022a0ebfb9c3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_z_surface_double ?? false`, `session.p_z_surface_slow ?? 30`, `session.p_z_surface_reads ?? 1`, `session.p_z_surface_spread ?? 0.02`, `session.p_z_surface_progressive ?? true`, `session.p_z_surface_protected ?? true`, `session.p_z_surface_measure ?? false`, `session.p_z_surface_check ?? false`, `session.p_z_surface_target ?? 0`, `session.p_z_surface_tolerance ?? 0.05`, `session.p_z_surface_history ?? true`, `session.p_z_surface_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [z_surface.md](z_surface.md).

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

Catalogue case 645. Extra settings and Back occupy only the upper portion of each 800×480, 640×172, 256×144 and 360 round view. Neither the intended Z-surface context nor any options are visible. Seven switches and five exact inputs exist in the excerpts. The acceptance Target is separate from the parent's X/Y spot drafts, and the persistence state is not proof that a target was applied to a controller. Proposal 1: heading · revise | root_0 | Use Z surface · Extra settings on wide roots and a measured Z surface options heading on narrow/round roots, centered on the upper chord. Preserve the parent's actual route and distinguish Z plate. | Surface options alone could refer to surface mapping or inclination. The axis must remain visible, not just accessible. Proposal 2: scroll_area · accept | double | Investigate the hidden or zero-height body. Restore all seven authored switch rows, five exact inputs, storage and recovery controls inside a labeled vertical fill area. Keep Back fixed outside; pair sampling and acceptance groups horizontally on 800×480 within the same scroller and stack on 360 round and 144p. | Makes the first option and later persistence state reachable while avoiding pages or clipped touch targets. Proposal 3: fieldset · accept | check | Group check, p_z_surface_target and p_z_surface_tolerance using a plain compact legend naming the verified checked quantity. Keep the signed target and ± exact acceptance amount, resolve their units and datum from the controller contract, and preserve inactive drafts. | Prevents confusing a tolerance target with either parent location coordinate. Proposal 4: alert · revise | retry_save | Use a nonclosable warning only for settings.probe.retry == true. Provide one Retry save action writing session.probe_retry=true, retain complete wrapping storage_status detail as necessary and preserve the Session only fallback. Do not synthesize acknowledgment. | A warning alert cannot safely replace the full possibly long storage text because of its six-line and 200-character limits. Proposal 5: sheet · revise | restore_defaults | Check the consumer before naming affected settings. Use a local open_key, Cancel and Restore in the actions slot, preserving host guards. Only Restore writes session.probe_reset=true; all other paths close without mutation and return focus to restore_defaults. | The common reset flag may affect the parent's position or other routines. A sheet alone offers no guarantee about scope or transaction success. Checks/uncertainties: Check direct and z_surface.yaml pushed entry, all size selectors and zero, partial and full eligibility. Inspect the 640×172 fixed exit, 144p first complete row and round switch hit bounds. | Exercise all seven defaults and stored opposites, readings 1–5, slow feed 5–100 by 5, spread 0–1 at hundredths, signed target, zero and maximum tolerance. Preserve inactive values and parent X/Y and system. | Test swipe versus tap, wheel, physical focus through history, Retry and Restore, resize and Back restoration. Verify failure, retry denial and confirmed store response with no machine request. | Simulate interruption and changed controller state; retain only valid context and do not replay pending actions. | No verified target datum or units, reset scope, store acknowledgment or populated render is supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
