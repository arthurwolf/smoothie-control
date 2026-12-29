# Extra settings — screen design history

**Source:** [two_hole_alignment_extra.yaml](two_hole_alignment_extra.yaml) · ID `probe-two-hole-alignment-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7935376aa4b2f3498968903931a0eff7109803013dedae45fdf953de833f0ba7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_two_hole_alignment_double ?? false`, `session.p_two_hole_alignment_slow ?? 30`, `session.p_two_hole_alignment_reads ?? 1`, `session.p_two_hole_alignment_spread ?? 0.02`, `session.p_two_hole_alignment_progressive ?? true`, `session.p_two_hole_alignment_protected ?? true`, `session.p_two_hole_alignment_measure ?? false`, `session.p_two_hole_alignment_check ?? false`, `session.p_two_hole_alignment_target ?? 0`, `session.p_two_hole_alignment_tolerance ?? 0.05`, `session.p_two_hole_alignment_history ?? true`, `session.p_two_hole_alignment_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [two_hole_alignment.md](two_hole_alignment.md).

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

Catalogue case 636. Only Extra settings followed immediately by Back is visible on all four captures. No indication of Two-hole alignment, selected work system, tolerance or persistence state appears. At 800×480 the central space could accommodate related acquisition and acceptance groups, while the 360 middle chord and 256×144 first row must favor operable controls over repeated headings. A generic acceptance target cannot be assumed to be pitch, hole diameter or angle. Proposal 1: heading · accept | root_0 | Use Two-hole alignment · Extra settings on wide panels and Two-hole options on compact variants; center the round heading. | Prevents editing the wrong probing context when returning from the settings route. Proposal 2: scroll_area · accept | double | Resolve missing body conditions and give a single labeled vertical region the space before a fixed Back. Cluster sampling and positioning beside tolerance and reporting on 800×480; on 360 round use one chord-safe column. Keep the short-panel exit outside the viewport and preserve all p_two_hole_alignment_* bindings. | Uses the vacant area while keeping optional settings continuously accessible. Proposal 3: fieldset · accept | check | Group check, p_two_hole_alignment_target and p_two_hole_alignment_tolerance with a plain small-gap legend naming the verified checked dimension. Retain exact signed entry and ± notation. Do not assume degrees or mm, or automatically clear inactive drafts. | Makes the operator's tolerance decision explicit rather than treating Target as an unqualified number. Proposal 4: alert · revise | retry_save | Show one nonclosable warning conditioned on settings.probe.retry == true, using the actual bounded reason and one events.action writing session.probe_retry=true. Retain complete wrapping status separately when needed and the original Session only fallback without falsely reporting success. | A storage alert's message is limited to six lines and 200 characters. A true retry flag does not provide a failure reason by itself. Proposal 5: sheet · revise | restore_defaults | Determine the shared consumer's scope before naming the consequence. Use a local open_key, Cancel/Restore actions and a measured modal layout. Only Restore writes session.probe_reset=true. Keep Back, Cancel and scrim nonmutating; invalidate an open confirmation when the controlling context changes. | A generic reset request may affect unrelated settings, and the sheet is not proof of host transaction safety. Proposal 6: empty_state · additional | double | For a verified empty final set of alignment options, show a compact Two-hole options unavailable state with the specific reason and fixed Back. Leave any separately applicable storage recovery visible. | Distinguishes a genuine profile limitation from the observed unexplained empty body. Checks/uncertainties: Check direct entry and the actual two_hole_alignment.yaml push, including guard evaluation and first/last body rectangles on 800×480, 360 round, 256×144 and 640×172. | Check seven independent flags, explicit false values, slow feed 5–100 by 5, readings 1–5, spread 0–1 by 0.01, signed Target and tolerance 0–999. Verify no implicit dependency clears values. | Exercise swipe without switching, keyboard, encoder, joystick and two-button focus to Restore, repeated retry and reset denial. Verify scope, no motion and preserved pitch, hole, first angle, target frame, focus and scroll after return. | Acceptance units, actual persistence and reset scope, populated controls and physical sizing are not supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
