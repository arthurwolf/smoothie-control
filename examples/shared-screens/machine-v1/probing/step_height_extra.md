# Extra settings — screen design history

**Source:** [step_height_extra.yaml](step_height_extra.yaml) · ID `probe-step-height-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `384b68ae8f521ea029b9b43563f195fdfe80a362ee84c238429da1d4cb3827f2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_step_height_double ?? false`, `session.p_step_height_slow ?? 30`, `session.p_step_height_reads ?? 1`, `session.p_step_height_spread ?? 0.02`, `session.p_step_height_progressive ?? true`, `session.p_step_height_protected ?? true`, `session.p_step_height_measure ?? false`, `session.p_step_height_check ?? false`, `session.p_step_height_target ?? 0`, `session.p_step_height_tolerance ?? 0.05`, `session.p_step_height_history ?? true`, `session.p_step_height_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [step_height.md](step_height.md).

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

Catalogue case 614. Only Extra settings and a high Back are painted at 800×480, 640×172, 256×144 and on the 360 circle. The unused area is particularly striking on the large panel; no part of the settings list is visible. The page has its own step-height acquisition and acceptance drafts, not a measured height or parent spacing control. The existing switches have full-row hit buttons and controlled session values, so they should be preserved. Proposal 1: heading · revise | root_0 | Use Step height with Extra settings as subtitle on roomy layouts. On constrained roots use Step height options with a measured compact heading, center on the circle and preserve the full task accessible name. | Step options could be mistaken for motion increment preferences. Proposal 2: scroll_area · accept | double | Investigate selected root visibility and measured body size. Restore a labeled vertical fill viewport below the heading, with Back fixed outside or on a right rail for 640×172. Keep independent labeled switches and contrasting exact fields; use two related groups side by side at 800×480 and a single chord-aware column on round and micro. | Makes the entire authored settings set reachable without shrinking targets or paging. Proposal 3: fieldset · accept | check | Create a plain small-gap acceptance group containing check, p_step_height_target and p_step_height_tolerance. Name the actual checked quantity and units after verification; keep signed target, precise symmetric margin and existing session updates. Place Readings next to Maximum spread outside that group. | Separates acceptable deviation from the proposed step and from within-reading spread. Proposal 4: alert · revise | storage_status | Show a nonclosable warning with Retry save only under settings.probe.retry == true. Wire events.action to session.probe_retry=true, retain full wrapping detail where required and the original ordinary settings.probe.status ?? 'Session only' binding otherwise. | Alert's message may truncate a real store error, and retry eligibility is not evidence that an attempt completed. Proposal 5: sheet · revise | restore_defaults | Use a locally controlled sheet only after verifying the consequence. Provide explicit Cancel and Restore buttons and write session.probe_reset=true solely on Restore. Preserve host checks, clear open state on dismissal and prevent stale confirmation after context changes. | The shared reset handler's scope and actual confirmation behavior are not visible. Proposal 6: empty_state · revise | root_0 | Show Step height options unavailable with a verified short cause only for an actually empty filtered form; leave Back and any separately applicable storage recovery reachable. | Step options unavailable has the same identity problem as the proposed compact heading. Checks/uncertainties: Compare step_height.yaml push and direct entry, selected roots, actual field rectangles and empty/one/full states for each eligible host. | Check all switch fallbacks and explicit false values, Slow feed 5–100 by 5, readings 1/5, spread 0/1 and 0.02 default, signed target and tolerance 0/999 by hundredths. | Check swipe cancellation, wheel, keyboard, rotary, joystick and two-button focus to restoration controls, retained Step Z and Spacing, Back and resize. | Exercise retry denial and confirmed storage and verify reset dismissal never writes the shared flag or sends a probe request. | Acceptance units, reset scope, persistence outcomes and the reason no controls paint are unresolved.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
