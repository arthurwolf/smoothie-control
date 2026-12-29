# Extra settings — screen design history

**Source:** [angled_slot_extra.yaml](angled_slot_extra.yaml) · ID `probe-angled-slot-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4ef7340beb1584dd46c7b3636e75a0a94fe28104a5d5b4a53f1a07cbf5daf892` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_angled_slot_double ?? false`, `session.p_angled_slot_slow ?? 30`, `session.p_angled_slot_reads ?? 1`, `session.p_angled_slot_spread ?? 0.02`, `session.p_angled_slot_progressive ?? true`, `session.p_angled_slot_protected ?? true`, `session.p_angled_slot_measure ?? false`, `session.p_angled_slot_check ?? false`, `session.p_angled_slot_target ?? 0`, `session.p_angled_slot_tolerance ?? 0.05`, `session.p_angled_slot_history ?? true`, `session.p_angled_slot_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [angled_slot.md](angled_slot.md).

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

Catalogue case 544. The simulated Angled slot Extra settings destination shows only the generic title and Back immediately below it on all four sizes. At 800×480 the rest of the panel is empty, and 360 round, 256×144 and 640×172 show the same missing form rather than partial list continuation. The parent has a real navigation path, so inspect its context and the resolved body before substituting empty content. The seven switches write routine-specific session options, while Retry and Restore use generic session flags. The actual storage and reset semantics need independent evidence. Proposal 1: scroll_area · accept | double | After checking the active root and body guards, allocate a vertical fill viewport between the existing header and fixed Back. Use a right Back column on the short bar. Restore all switch rows and centered exact fields with contrasting fills; retain original session keys and defaults. Keep storage and reset reachable at the end. | Recovers the absent preferences while preserving one continuous focus order. Proposal 2: section · accept | p_angled_slot_slow | Use noncollapsing small-gap sections for sampling, positioning, tolerance and reporting; pair Double touch with Slow feed and Readings with Maximum spread. On 800×480 arrange related groups in two readable columns within one viewport. Retain Target and Tolerance exact fields and identify units only from the routine contract. | Makes the tolerance decision easier to find without accordion state or hiding safety-related choices. Proposal 3: alert · revise | retry_save | Retain the source retry predicate and Session only fallback. Use a small nonclosable warning plus events.action to set probe_retry=true only when the message and action fit and provider retry semantics are established. Otherwise keep the existing separate Retry button and wrapping status, never both. | alert cannot guarantee an independently guarded action or full reading of a long storage status. settings.probe.retry is eligibility, not proof of a persistent error or the current transaction result. Proposal 4: sheet · revise | restore_defaults | Confirm the affected preferences before offering Cancel/Restore. Use a sheet only where the actual expanded content and Back dismissal are usable; otherwise use a short inline confirmation. Restore alone writes the flag after validating unchanged angled-slot context. | The scope of session.probe_reset is not specified, and a sheet's fixed padding and action row can consume most of a micro panel. Proposal 5: heading · additional | root_0 | Use a routine-qualified Angled slot · Extra settings heading, h3 on short roots and centered on round, preserving a single readable title rather than repeating group copy. | Prevents confusion with similarly named corner and bolt-circle preferences. Checks/uncertainties: Test original switches including protected, progressive and measure-only independently, with no inferred dependencies. Check slow feed 5–100/5, counts 1–5, spread 0–1/0.01, signed target ±9999 and tolerance 0–999. | Reach the final storage/reset controls by swipe, wheel, buttons, joystick and encoder. Verify retained session values, editable drafts and focus after Back/resize. | Check filtered and supported profiles, retry failure/recovery and canceled reset; no machine request or false storage confirmation. | The underlying visibility cause, target/tolerance units, save acknowledgments and reset scope remain unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
