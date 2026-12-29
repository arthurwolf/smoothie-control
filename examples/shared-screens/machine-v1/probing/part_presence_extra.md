# Extra settings — screen design history

**Source:** [part_presence_extra.yaml](part_presence_extra.yaml) · ID `probe-part-presence-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0132bb85b19b1fad2b9696f745eba2b0c00274769a6c8d21a38b75939709c208` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_part_presence_double ?? false`, `session.p_part_presence_slow ?? 30`, `session.p_part_presence_reads ?? 1`, `session.p_part_presence_spread ?? 0.02`, `session.p_part_presence_progressive ?? true`, `session.p_part_presence_protected ?? true`, `session.p_part_presence_measure ?? false`, `session.p_part_presence_check ?? false`, `session.p_part_presence_target ?? 0`, `session.p_part_presence_tolerance ?? 0.05`, `session.p_part_presence_history ?? true`, `session.p_part_presence_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [part_presence.md](part_presence.md).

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

Catalogue case 591. Part presence's Extra settings has no visible evidence of its parent task, only a generic heading and Back at the top of the 800×480, 640×172, 256×144 and round views. The body lacks even the storage-status fallback. Its acceptance Target and Tolerance must remain distinct from the parent's signed Datum and positive Window. Proposal 1: heading · accept | root_0 | Identify Part presence alongside Extra settings, with a compact heading on the short panels and centered two-line treatment on the round panel. Do not label this as a detection result. | Makes the policy's parent task recognizable after navigating from the spot form. Proposal 2: scroll_area · revise | double | Resolve the root and guard first. Use a labeled vertical fill viewport, separated nonshrinking rows, and an unobscured end affordance. Keep the two wide groups in the same logical order, single constrained flow and fixed Back, at right on the short bar. | A fixed 20-pixel fade is risky in the shallow viewport. The blank image does not prove that adding a viewport alone fixes the shared ancestor. Proposal 3: fieldset · accept | check | Group check with Target and Tolerance ± using a plain legend and small gap. Keep exact signed Target and nonnegative tolerance in their original domains and retain both drafts when check is off. Name the verified quantity and units and distinguish it from Datum/Window; do not assume equivalent criteria. | Prevents configuring the wrong detection threshold through ambiguous generic labels. Proposal 4: alert · revise | storage_status | Keep the existing retry condition and use literal action_text 'Retry save', bindings.text to reported storage state with a neutral fallback, and events.action for session.probe_retry=true. Preserve wrapping text and one measured button where the alert would truncate. | A storage warning may be absent or too long for the alert, and the generated action is not independently sized. Proposal 5: sheet · revise | restore_defaults | Use an isolated screen open_key and verified scope. Put Cancel then Restore in actions; close without mutation on dismissal. Only Restore sets the shared flag and closes. Verify no replay, and do not promise preservation of values that the real reset includes. | Sheet Back/focus behavior and the breadth of probe_reset require runtime and consumer evidence. Checks/uncertainties: Trace Inspection → Part presence → Extra settings with nonzero spot values; check direct entry and profile filtering. Inspect first and final targets and long switch names on all sizes. | Check each switch, false overrides, 5–100 slow feed, 0–1 spread, signed Target ±9999 and tolerance 0–999 by hundredths. Ensure check-off retains drafts and parent Datum/Window do not change. | Test swipe versus toggle, encoder, joystick, buttons, wheel and keyboard editing. Verify storage retry denial, pending if supported, unknown result and confirmed success without any part-detection request. | The evaluated quantity, actual persistence semantics, reset scope and missing-body cause remain unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
