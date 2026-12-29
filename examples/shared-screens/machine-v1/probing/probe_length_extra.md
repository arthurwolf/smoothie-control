# Extra settings — screen design history

**Source:** [probe_length_extra.yaml](probe_length_extra.yaml) · ID `probe-probe-length-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `87cfaeb56107bbf6c480c3c1311224f9b5f3631108b5d6f8f567e90cdec9a488` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_probe_length_double ?? false`, `session.p_probe_length_slow ?? 30`, `session.p_probe_length_reads ?? 1`, `session.p_probe_length_spread ?? 0.02`, `session.p_probe_length_progressive ?? true`, `session.p_probe_length_protected ?? true`, `session.p_probe_length_measure ?? false`, `session.p_probe_length_check ?? false`, `session.p_probe_length_target ?? 0`, `session.p_probe_length_tolerance ?? 0.05`, `session.p_probe_length_history ?? true`, `session.p_probe_length_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [probe_length.md](probe_length.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 599. The four simulated sizes show only Extra settings and an upper Back button. At 800×480 and 360 round there is substantial unused space; at 256×144 and 640×172 the first useful control is still absent. The identity must distinguish Probe length from Length compensation. The underlying options edit session policy, not a measured length or confirmed calibration. Proposal 1: heading · revise | root_0 | Use a foreground h2/h3 heading retaining 'Probe length' and concise Extra settings context, centered on round and measured as one compact title on short rectangles. | 'Length options' is ambiguous in a library containing both probe length and tool length compensation. Proposal 2: scroll_area · accept | double | Resolve body filtering and bounds first. Restore a labeled vertical fill viewport between heading and fixed Back; use paired related groups at 800×480, one column inside round chords and a right Back rail at 640×172. Keep all original session keys and exact number inputs. | Replaces the top-only exit with access to every option. Proposal 3: section · accept | check | Use noncollapsible small-gap groups for Double touch/Slow feed/Readings/Maximum spread, positioning and Measure only, tolerance criteria, then history and storage. Show confirmed Target and Tolerance units; do not infer whether fields become inactive from switch names. | Co-locates related criteria without concealing potentially safety-relevant settings. Proposal 4: alert · revise | storage_status | Use the existing retry predicate with a literal Retry save action_text, bound reported storage status and events.action writing probe_retry=true. Preserve the normal wrapping fallback and use the original retry button instead where a single alert cannot fit. | A nonclosable alert may truncate a long storage report and generated action sizing is not guaranteed. Proposal 5: sheet · revise | restore_defaults | Confirm scope and consequence first. Use an isolated screen open_key, Cancel and Restore actions, and explicit local closure. Only Restore writes session.probe_reset=true; require safe focus containment, scrim/Back cancellation and restored trigger focus. | The reset flag has no task-specific payload and sheet expansion alone does not establish physical Back handling. Proposal 6: empty_state · accept | root_0 | When final capability filtering genuinely leaves no settings, show a compact probe-length-specific reason and retain Back. | Avoids an unexplained blank view without bypassing an editor. Checks/uncertainties: Check Calibration → Probe length → Extra settings and direct entry, distinguishing legitimate exclusion from an absent synthetic context. Keep Back available even when no preferences are eligible. | Exercise default-true protection, search, history and uncertainty with explicit false values, both states of other switches, slow feed 5–100 by 5, count 1–5, spread zero and one, signed Target and tolerance extremes in hundredths. | Check measured switch hits, round chords, bar rail and complete micro first row. Traverse by swipe, wheel, keyboard, rotary, joystick and buttons through conditional retry and reset. Preserve parent datum, draft, focus and scroll on return/resize. No machine request or recovery replay. | The full ancestor layout, actual checked quantity and units, persistence result channel, reset scope and modal interaction have not been demonstrated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-598-1: isolated comparison
Identify the owning probe task in the existing extra-settings heading. 3/3 matching static pairs. Two-line heading and lower Back; actual settings missing from both. Two lines replace one; no settings shown. Need compact title and eligible fixture. Probe length is clear and fits one line; form missing so cannot verify control clearance. No production change or workflow approval. Baseline `cf4f3c43896479dcc6a5c2ad81e2d3172d9fd131f1131d78bccd9deb665b7947`; draft `523daf6a720a1c75170211d57a74c7d4c4b7553adb56937ede07caf070b454bf`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-598-1).

### 2026-12-25 R16 astra-598-1: isolated comparison
Identify the owning probe task in the existing extra-settings heading. 3/3 matching static pairs. Capability-enabled fixture still produces the same incomplete body. Two-line heading and lower Back; actual settings missing from both. Capability-enabled fixture still produces the same incomplete body. Two lines replace one; no settings shown. Need compact title and eligible fixture. Capability-enabled fixture still produces the same incomplete body. Probe length is clear and fits one line; form missing so cannot verify control clearance. No production change or workflow approval. Baseline `cf4f3c43896479dcc6a5c2ad81e2d3172d9fd131f1131d78bccd9deb665b7947`; draft `523daf6a720a1c75170211d57a74c7d4c4b7553adb56937ede07caf070b454bf`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r16-astra-598-1).
