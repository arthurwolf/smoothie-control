# Extra settings — screen design history

**Source:** [taper_extra.yaml](taper_extra.yaml) · ID `probe-taper-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c7c0d42d8b737c61156b7cc51e5e24417dd35b75aed792bf33c735347eb38b30` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_taper_double ?? false`, `session.p_taper_slow ?? 30`, `session.p_taper_reads ?? 1`, `session.p_taper_spread ?? 0.02`, `session.p_taper_progressive ?? true`, `session.p_taper_protected ?? true`, `session.p_taper_measure ?? false`, `session.p_taper_check ?? false`, `session.p_taper_target ?? 0`, `session.p_taper_tolerance ?? 0.05`, `session.p_taper_history ?? true`, `session.p_taper_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [taper.md](taper.md).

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

Catalogue case 625. All four simulated captures show Extra settings and Back only. Unlike the Taper parent, Back is immediately under the heading, leaving the remainder empty at 800×480, on the 360 circle and on both short rectangles. The screen is meant to modify taper-specific sampling, approach and acceptance drafts; the shared storage status is not a measurement. A range_slider would incorrectly reinterpret a signed target and a symmetric tolerance as two independently selectable endpoints. Proposal 1: scroll_area · accept | double | Check the actual taper_extra route from Taper, parent visibility rules and measured body. In eligible variants give the settings a vertical fill scroll_area with small gaps, full-label switch rows and the existing exact number_input bindings. Use related groups side by side on 800×480, one column inside round chords and 144p, and a right Back rail on 640×172. Keep storage actions reachable in the same flow. | Restores the missing options and allows physical scrolling without sacrificing touch targets. Proposal 2: heading · accept | root_0 | Use Taper options as a compact heading with Extra settings context where space permits. Center on round and retain the full accessible task identity. | Avoids confusion with similarly named map and tool pages. Proposal 3: fieldset · accept | check | Place Tolerance check, p_taper_target and p_taper_tolerance within a small-gap plain fieldset. Obtain the actual taper quantity and its units before labeling; do not assume mm or degrees. Keep Maximum spread · mm separate. Bind error_text only to verified validation conditions. | Reduces the risk of specifying a tolerance in the wrong unit while preserving exact entry. Proposal 4: alert · accept | retry_save | When settings.probe.retry is true show a nonclosable inline warning using actual settings.probe.status and the existing Retry save action setting probe_retry. Preserve the full status text and Session only fallback, including after denial. | Makes persistence failures actionable without misrepresenting a local draft as saved. Proposal 5: sheet · revise | restore_defaults | After verifying the reset consumer, use a named screen open_key set by restore_defaults. Put a concise true consequence in children and Cancel/Restore in actions. Cancel and scrim only close; explicit Restore writes session.probe_reset=true once and closes. Keep host authorization, verify physical Back and invalidate after target/session changes. | The sheet has local open state and a visual scrim, not a storage transaction or a bindable open prop. The affected reset scope is unknown. Proposal 6: empty_state · additional | double | When the actual final taper-settings visibility predicates yield no eligible options, show a small neutral Taper options unavailable state with the established short reason and keep Back available. | Prevents a legitimate filtered state from looking like the observed collapsed or uninitialized body. Checks/uncertainties: Compare direct and parent-pushed entry on all applicable consumers with zero, one and full option fixtures. Inspect wide two-column and short bar bounds, 144p first-row reveal and round chords. | Test all seven toggles and their opposite stored values, including false for true-default protection/history flags. Check Slow feed 5/100 by 5, Readings 1–5, spread 0–1, Target −9999/0/9999 and tolerance 0–999 at hundredths. | Verify wheel, touch swipe versus activation, keyboard and physical focus to conditional Retry and Restore, retained diameter/level and scroll after Back and resize. | Test retry visibility, long store status, session-only, pending, denied and confirmed outcomes. Confirm no automatic retry, reset or machine command. | The actual acceptance quantity, reset boundaries and provider acknowledgment contract are not supplied; the populated body cannot be inspected.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
