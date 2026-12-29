# Extra settings — screen design history

**Source:** [reference_sphere_extra.yaml](reference_sphere_extra.yaml) · ID `probe-reference-sphere-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bb01a0e8df731f70116117f8cfeadd858b0d06a86ad64bc1544843c0d749710c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_reference_sphere_double ?? false`, `session.p_reference_sphere_slow ?? 30`, `session.p_reference_sphere_reads ?? 1`, `session.p_reference_sphere_spread ?? 0.02`, `session.p_reference_sphere_progressive ?? true`, `session.p_reference_sphere_protected ?? true`, `session.p_reference_sphere_measure ?? false`, `session.p_reference_sphere_check ?? false`, `session.p_reference_sphere_target ?? 0`, `session.p_reference_sphere_tolerance ?? 0.05`, `session.p_reference_sphere_history ?? true`, `session.p_reference_sphere_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [reference_sphere.md](reference_sphere.md).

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

Catalogue case 601. Extra settings is followed immediately by Back near the top at 800×480, 256×144 and 640×172; the 360 circle similarly places Back under the heading, leaving the middle and bottom vacant. Unlike the parent editor, no remaining-height body is apparent. Seven switches, five number inputs, storage status and Restore defaults exist in the excerpts but are not painted. This is a session configuration task, not a calibration result or a controller settings acknowledgment. Proposal 1: heading · accept | root_0 | Identify the parent with 'Reference sphere' and an 'Extra settings' subtitle; use a compact 'Sphere options' treatment on the short roots. | Makes the active calibration context recognizable across similar settings pages. Proposal 2: scroll_area · accept | double | Inspect final selected root and feature conditions. Restore a single growing vertical viewport of full-width labeled switches and exact inputs. On wide screens place acquisition and acceptance groups side by side inside the same flow; keep Back at bottom or in the bar's right column. | Makes available settings reachable instead of consuming the first actionable row with Back. Proposal 3: fieldset · accept | check | Group check, p_reference_sphere_target and p_reference_sphere_tolerance under 'Acceptance'. Preserve signed target, nonnegative tolerance and 0.01 precision. Add verified quantity and unit labels; bind error_text to real validation only. Do not assume check=false invalidates saved drafts. | Makes the criterion distinct from the sphere size entered on the parent. Proposal 4: alert · revise | retry_save | Show a small nonclosable warning only under settings.probe.retry == true. Use a concise actual reason or neutral retry-available message, retain full wrapping storage_status when necessary and one Retry save action writing session.probe_retry=true. Show settings.probe.status ?? 'Session only' otherwise. | The alert message is limited to 200 characters and six lines, and its action expands below the message rather than beside it. A missing status must not become a fabricated storage failure reason. Proposal 5: sheet · revise | restore_defaults | After confirming the consumer's scope, use a named screen-local open_key, explicit Cancel and Restore actions and a short accurate consequence. Only Restore writes session.probe_reset=true and closes the sheet. Keep dismissal nonmutating and preserve host checks; use a measured alternative confirmation layout if the sheet cannot fit. | The reset key is shared and its scope is not demonstrated. A sheet is visual, not a reset transaction or a proven physical-input focus trap. Proposal 6: empty_state · accept | root_0 | If capability filtering genuinely removes all eligible options, centre a small 'Sphere options unavailable' message with the established reason. | Distinguishes an unavailable routine from invalid body layout. Proposal 7: divider · additional | storage_status | Use a small horizontal separator before the storage block, with no label or action, keeping Retry and Restore distinct. | Separates persistence and reset from routine-specific options without another heading or disclosure. Checks/uncertainties: Compare the reference_sphere.yaml push and direct entry, actual selected body, zero/one/full eligibility and inherited themes across consumers. | Check all seven toggles including restored false for Protected positioning, Progressive search, Keep history and Show uncertainty. Test 5–100 by 5 mm/min, readings 1–5, spread 0–1 and signed target versus nonnegative tolerance. | Swipe through switch labels without changes; traverse to reset using keyboard, encoder, joystick and buttons. Check first complete row at 144p and fixed Back on the bar. | Check retry consumption, denial, repeated activation, store confirmation and reset cancellation; no probe request or inferred save. | No populated render, reset consumer, persistence acknowledgment contract or definition of the sphere acceptance quantity is supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
