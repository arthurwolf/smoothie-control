# Extra settings — screen design history

**Source:** [circularity_extra.yaml](circularity_extra.yaml) · ID `probe-circularity-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ad208d00f74bf6ffd0a549bcb8e55d9f44f11db13b692bea365f33d7abe23041` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_circularity_double ?? false`, `session.p_circularity_slow ?? 30`, `session.p_circularity_reads ?? 1`, `session.p_circularity_spread ?? 0.02`, `session.p_circularity_progressive ?? true`, `session.p_circularity_protected ?? true`, `session.p_circularity_measure ?? false`, `session.p_circularity_check ?? false`, `session.p_circularity_target ?? 0`, `session.p_circularity_tolerance ?? 0.05`, `session.p_circularity_history ?? true`, `session.p_circularity_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [circularity.md](circularity.md).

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

Catalogue case 556. Extra settings and the high Back strip are identical to other routine extras on all four simulated sizes. At 800×480 most of the workspace is blank; at 256×144 the title and exit already occupy over half the height. The authored repeat Readings setting is distinct from Circularity's 8/12/16 geometry Samples. There is no Save button in the supplied nodes. Proposal 1: scroll_area · accept | double | Verify the populated circularity_extra root and ancestor rules. Give the eligible controls a growing vertical viewport between a compact context-qualified heading and fixed Back. Use a right Back column on the short bar. Keep all switch rows and exact fields, with contrasting edit surfaces, original session bindings and continuous overflow. | Restores the missing first edit and makes every preference accessible without paging. Proposal 2: section · accept | p_circularity_spread | Use noncollapsing small-gap sections for repeated readings, positioning, tolerance and reporting. Put Slow feed by Double touch and Maximum spread by Readings. Arrange related groups side by side on 800×480 if measured, within a single scrolling region. Supply the true Target quantity and unit only after contract confirmation. | Helps separate repeat readings from the parent's circular sample count and from tolerance criteria. Proposal 3: alert · revise | storage_status | Gate the nonclosable warning on settings.probe.retry == true. Use bindings.text for the reported status, literal action_text 'Retry save' and events.action for the existing probe_retry flag. Preserve the original wrapping fallback and one retry action when the alert cannot carry the full message. | The required status text may be absent or longer than alert's six-line message, and retry availability is not proof of a particular failure. Proposal 4: sheet · revise | restore_defaults | Choose the sheet size by measured Cancel/Restore fit, with a dedicated screen open_key and a verified scope-specific consequence. Close locally on cancellation, dispatch probe_reset only on confirmation, and verify physical Back closes the overlay without leaving Extra settings. | A small sheet is only 70% of available width, at most 220 px, before wide padding and the nonshrinking action row. Reset scope and modal focus are unproven. Checks/uncertainties: Check all four resolved roots from circularity.yaml, including a missing routine session versus true unavailability. Measure a complete Double touch row, round edge clearance and bar rail. | Verify p_circularity_reads 1–5 never changes p_circularity_samples. Exercise all switches, explicit false overrides, spread 0 and 1, target −9999 and tolerance 0/999. | Swipe from switch labels, traverse by encoder, buttons, joystick and keyboard to conditional Retry and Restore; verify valid drafts after resize and Back. Check persistence denial, repeated failure and unknown outcome without probing. | No evidence of a population failure cause, checked quantity, storage result lifecycle or reset breadth.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
