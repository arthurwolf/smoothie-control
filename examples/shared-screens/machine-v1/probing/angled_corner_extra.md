# Extra settings — screen design history

**Source:** [angled_corner_extra.yaml](angled_corner_extra.yaml) · ID `probe-angled-corner-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3eed4a7a5ad5d1fa0913200556b8227c5516b06d117f6bbb9dbc99398e7cc440` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_angled_corner_double ?? false`, `session.p_angled_corner_slow ?? 30`, `session.p_angled_corner_reads ?? 1`, `session.p_angled_corner_spread ?? 0.02`, `session.p_angled_corner_progressive ?? true`, `session.p_angled_corner_protected ?? true`, `session.p_angled_corner_measure ?? false`, `session.p_angled_corner_check ?? false`, `session.p_angled_corner_target ?? 0`, `session.p_angled_corner_tolerance ?? 0.05`, `session.p_angled_corner_history ?? true`, `session.p_angled_corner_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [angled_corner.md](angled_corner.md).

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

Catalogue case 541. All four Extra settings previews show Back immediately below the title. The 800×480 panel is nearly empty, as are 360 round, 256×144 and 640×172; no switch, number field, storage status or reset is visible. The parent Angled corner screen supplies an actual Extra settings push. The source describes seven controlled draft switches and five exact numeric settings. This is not evidence that the preferences are unsupported or that the settings are permanently stored. Keep Protected positioning and Measure only apparent without inferring any controller protection from their switches. Proposal 1: panel · accept | double | Trace the actual angled_corner_extra push, selected root, gates and measured body before restoring eligible controls. Use a plain growing body between a routine-qualified compact heading and fixed Back. On 800×480 arrange probing/repeatability beside tolerance/history; stack on smaller roots. Keep each original switch label and thumb centered on one full-row target. | Restores the missing task and uses wide space without changing the session-only editing contract. Proposal 2: scroll_area · accept | storage_status | Use one labeled vertical viewport per independent form region. Keep full rows and the final storage status, conditional retry and reset reachable; avoid nested clipping and reserve Back outside, using a measured right exit area on short bars. | Allows physical and touch access to late settings without shrinking every switch. Proposal 3: fieldset · accept | p_angled_corner_spread | Use small-gap plain groups for repeated readings/maximum spread and for Tolerance check/Target/Tolerance ±. Keep exact inputs, decimal places, signs and units where defined. Do not hide or disable fields based on switch dependencies without a confirmed provider rule. Keep Protected positioning and Measure only visible and clearly labeled. | Makes related thresholds easier to compare while avoiding fabricated interlocks or units. Proposal 4: alert · revise | retry_save | Where the reported status fits, use a small nonclosable warning with action_text:Retry save and events.action setting session.probe_retry=true under the original retry predicate. Otherwise retain the full wrapped status and separate original Retry button. Avoid duplicate handlers and rely on verified provider busy semantics. | alert.action has no independent disabled binding and the message is limited to 200 characters/six lines. A true retry flag does not by itself identify a particular failure or pending transaction. Proposal 5: sheet · revise | restore_defaults | Confirm provider scope first. Use a measured explicit Cancel/Restore review naming that scope and the current routine, recheck unchanged context, and set probe_reset only on deliberate Restore. Prefer inline review on cramped roots if modal focus and Back cannot be verified. | The generic session.probe_reset flag does not specify which routines or stored preferences are affected, and a small sheet may not fit its buttons at 144p. Proposal 6: empty_state · accept | root_0 | When a verified eligibility condition truly excludes the whole form, show a small centered 'Angled corner settings unavailable' with the supported reason. Do not use it to mask a layout failure. | Explains the Back-only state without inferring a controller fault. Checks/uncertainties: Trace angled_corner.yaml to this route and inspect ancestor gating, selected roots and bounds before reflow. Exercise all seven switches against their original independent session keys and defaults. | Check slow feed 5–100/5 mm/min, readings 1–5, spread 0–1/0.01 mm, signed target ±9999/0.01 and tolerance 0–999/0.01. Preserve zero and exact editing. | Traverse to Retry and Restore by swipe, wheel, buttons, rotary and joystick, return and resize with context intact. Verify no machine request and no inferred save or reset success. | No supported body, target units, switch dependency, storage outcome or reset scope is demonstrated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
