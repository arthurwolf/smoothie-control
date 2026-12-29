# Extra settings — screen design history

**Source:** [inside_corner_extra.yaml](inside_corner_extra.yaml) · ID `probe-inside-corner-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f6bdf52d1774b76443dda84e2653912978f56fe861bd0525d9ceec38d2b7c3c0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_inside_corner_double ?? false`, `session.p_inside_corner_slow ?? 30`, `session.p_inside_corner_reads ?? 1`, `session.p_inside_corner_spread ?? 0.02`, `session.p_inside_corner_progressive ?? true`, `session.p_inside_corner_protected ?? true`, `session.p_inside_corner_measure ?? false`, `session.p_inside_corner_check ?? false`, `session.p_inside_corner_target ?? 0`, `session.p_inside_corner_tolerance ?? 0.05`, `session.p_inside_corner_history ?? true`, `session.p_inside_corner_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [inside_corner.md](inside_corner.md).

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

Catalogue case 578. Only Extra settings and a high Back strip appear at all four sizes. The 360 circle leaves its largest chord unused; 800×480 shows no paired settings and neither short rectangle shows a first editable row. The inside-corner approach and proposed work system are parent context, while the extra page's seven switches and five numeric fields are session preferences. Proposal 1: heading · accept | root_0 | Use Inside corner as task context with compact Extra settings identification. Center on round and preserve a short title with room for the first row on 256×144. | Prevents editing the wrong corner routine without adding a navigation step. Proposal 2: scroll_area · accept | double | Inspect the selected parent conditions and body bounds before restoring a growing vertical viewport. Keep all original session bindings, exact numeric editors and save/reset actions, with a visible overflow affordance and Back outside the list. Try a right Back region on 640×172. | Makes the missing preferences reachable without compressing fields or paginating. Proposal 3: section · accept | protected | Use compact noncollapsing Sampling, Positioning and Results groups. Present Progressive search and Protected positioning together, followed by Measure only; pair Double touch with Slow feed and the count with Maximum spread. Use two measured columns on 800×480, one on constrained panels. | Makes important modes easier to inspect without implying the machine has already applied them. Proposal 4: fieldset · accept | check | Place check, Target and Tolerance ± in one small-gap evaluation group. Name the verified corner quantity and unit rather than guessing an axis or distance. Preserve the signed target range, nonnegative tolerance and 0.01 steps, retaining drafts with check off. | Distinguishes acceptance criteria from acquisition spread and active work coordinates. Proposal 5: alert · revise | storage_status | Use the original retry predicate, a warning alert with closable false, bindings.text from storage status with a truthful fallback, and literal action_text 'Retry save'. Wire events.action to session.probe_retry=true. Preserve the original wrapping text and button if the alert would hide important status or reduce the hit target. | Retry availability does not guarantee a short valid status message. An alert's body is capped and its action has no separately authored dimensions. Proposal 6: sheet · revise | restore_defaults | Verify the reset's true scope, then open a dedicated screen-keyed sheet with Cancel first and Restore second. Cancel, scrim and Back close locally; Restore alone emits the existing flag assignment once. Require focus return to restore_defaults and no replay on recovery. | The generic reset signal cannot establish an inside-corner-specific consequence. The sheet scrim and close action do not alone prove safe physical Back handling. Checks/uncertainties: Follow inside_corner.yaml → Extra settings and compare uninitialized, eligible and excluded cases. Check first Double touch and final Restore visibility on 256×144, 640×172 side Back and both round chord limits. | Verify protection, search, measurement and reporting switches independently, slow feed 5–100 by 5, spread 0–1 mm, signed Target and nonnegative tolerance to hundredths. Check off/on retains values. | Test swipe initiation over labels, wheel, arrows, keyboard, encoder, joystick and two-button traversal. Preserve width, height, quadrant, work system, scroll and draft through return, resizing, denied retry and recovery. No machine request. | The evaluation criterion, underlying body filter, modal focus behavior, settings persistence and reset extent are not established.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
