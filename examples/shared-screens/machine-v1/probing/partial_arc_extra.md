# Extra settings — screen design history

**Source:** [partial_arc_extra.yaml](partial_arc_extra.yaml) · ID `probe-partial-arc-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e0dc99fa6e01be60a98617d78798e57bbc0a266924613a1b6a0d092ea1b0caa3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_partial_arc_double ?? false`, `session.p_partial_arc_slow ?? 30`, `session.p_partial_arc_reads ?? 1`, `session.p_partial_arc_spread ?? 0.02`, `session.p_partial_arc_progressive ?? true`, `session.p_partial_arc_protected ?? true`, `session.p_partial_arc_measure ?? false`, `session.p_partial_arc_check ?? false`, `session.p_partial_arc_target ?? 0`, `session.p_partial_arc_tolerance ?? 0.05`, `session.p_partial_arc_history ?? true`, `session.p_partial_arc_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [partial_arc.md](partial_arc.md).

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

Catalogue case 593. Extra settings and Back are the only visible elements at all four sizes, with the exit unusually high even at 800×480 and on the circle. The authored controls are for Partial arc's repeatability and evaluation preferences, not for changing the geometry sweep or reporting results. A full settings body must be established before choosing secondary input controls. Proposal 1: heading · accept | Extra settings | Include Partial arc as the task identity with Extra settings, using a compact role at 256×144 and 640×172 and centered text within the 360 top chord. Keep the parent link and title terminology consistent. | Confirms that edits apply to the intended arc routine rather than another inspection type. Proposal 2: scroll_area · revise | double | Use a labeled fill viewport with nonshrinking rows and measured end clearance or fade false. Keep a visible runtime scroll affordance, a single column on 256×144 and round, related groups across 800×480, and a separate right exit on 640×172. | The scroll_area fade is a constant lower overlay, not an overflow-sensitive scroll indicator. Proposal 3: section · accept | check | Use noncollapsible sections with small gaps for sampling, positioning/mode, tolerance and recording. Retain Slow feed · mm/min, Maximum spread · mm and signed Target/Tolerance exact editors. Associate check with both acceptance values; establish the actual criterion and units before naming them, not assuming degrees from Arc. | Separates geometric sweep from tolerance policy and avoids hidden safety-relevant flags. Proposal 4: alert · revise | retry_save | Render the nonclosable warning only when settings.probe.retry == true. Bind its text to storage status with a truthful missing-status fallback, set literal Retry save action_text and wire events.action to session.probe_retry=true. Retain the original text/button where necessary to preserve full content. | An alert may ellipsize a long status or reduce the retry target. Proposal 5: sheet · revise | restore_defaults | State only the established reset consequence. Explicitly close on Cancel and Restore; only Restore writes the reset flag. Keep close and scrim nonmutating and require verified modal Back interception and focus return before adoption. | A screen open_key supports a visual sheet, but the handler's scope and physical Back routing are unverified. Checks/uncertainties: Confirm normal entry and selected root with changed diameter, sweep and G system; retain parent values on all preference edits. | Check all seven switches, slow feed 5–100 by 5, readings 1–5, spread 0–1 mm, signed Target ±9999 and tolerance 0–999 by 0.01. Do not infer angular units or switch dependencies. | Test touch drag versus activation, physical focus through reset, keyboard editing and cancellation, resize and Back. Inspect round title/edge hits and bar rail. Check retry denial, uncertain and confirmed storage outcomes, with no automatic request. | The supplied facts do not establish evaluation semantics, root guards, host persistence responses or reset extent.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
