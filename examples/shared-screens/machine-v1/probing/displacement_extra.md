# Extra settings — screen design history

**Source:** [displacement_extra.yaml](displacement_extra.yaml) · ID `probe-displacement-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `efb4651eac6649ca189fc8cf42cb8a27e22c74deaa27c9161e014cb978a211ae` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_displacement_double ?? false`, `session.p_displacement_slow ?? 30`, `session.p_displacement_reads ?? 1`, `session.p_displacement_spread ?? 0.02`, `session.p_displacement_progressive ?? true`, `session.p_displacement_protected ?? true`, `session.p_displacement_measure ?? false`, `session.p_displacement_check ?? false`, `session.p_displacement_target ?? 0`, `session.p_displacement_tolerance ?? 0.05`, `session.p_displacement_history ?? true`, `session.p_displacement_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [displacement.md](displacement.md).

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

Catalogue case 562. The generic Extra settings title and high Back button are the only visible controls at 800×480, 640×172, 256×144 and 360 round. The missing body includes seven switches, five numeric editors and persistence controls. The parent has two signed datum inputs; the separate Target here must not be presented as either of those coordinates. Proposal 1: heading · accept | root_0 | Use a compact foreground heading 'Displacement' with 'Extra settings' as subtitle where height permits; use a short combined task title on bars and center on round. | Prevents editing the wrong probe routine without an additional navigation bar. Proposal 2: scroll_area · accept | double | Resolve the missing body first. Give it fill sizing, vertical scrolling and a visible trailing affordance; reserve Back below it or on the right of the short bar. Keep original session bindings and exact editors. | Restores access to every setting without pagination. Proposal 3: section · accept | double | Use small-gap noncollapsible Sampling, Positioning and Results groups; pair Double touch with Slow feed and Readings with Maximum spread. Use two related columns on 800×480 and one on small panels, within one scrolling body. | Makes the protection and measurement modes findable without accordion state. Proposal 4: fieldset · accept | check | Group the existing check switch, Target and Tolerance ± in a plain fieldset. Preserve both 0.01 steps, signs and stored values; add verified displacement units. Do not disable fields based on an assumed dependency. | Distinguishes tolerance from sample spread without altering calculation semantics. Proposal 5: alert · revise | storage_status | Use the retry predicate, bindings.text from settings.probe.status with a truthful missing-status fallback, literal action_text 'Retry save' and events.action for probe_retry. Keep the existing wrapping text and button if actual content or touch size cannot be preserved. Do not duplicate retry. | A small alert can truncate the error and its generated action has no explicit touch-height minimum. Retry availability does not identify the measurement outcome. Proposal 6: sheet · revise | restore_defaults | Use a screen-owned open_key and a short confirmed consequence. Give Cancel and Restore separate actions; only Restore writes session.probe_reset=true and closes. Ensure Back, close and scrim dismiss locally and do not alter either datum or unrelated preferences. | The sheet does not establish the reset handler's affected keys or guarantee focus recovery just by opening it. Checks/uncertainties: Inspect normal displacement_extra entry versus direct entry with the same fixture and correct routine identity. Check first switch, final action, translated labels and round chord-safe focus. | Compare false overrides of default-true switches, negative targets, zero spread/tolerance, 5–100 mm/min slow feed and 1–5 readings. Verify Measure only and Protected positioning remain distinct from machine state. | Exercise swipe versus toggle, wheel, physical focus, Enter, numeric cancellation and resize. Check storage denial, repeated retry, uncertain outcomes and reset cancellation without automatic replay or actuation. | No selected ancestor layout, provider readiness, actual evaluation quantity, persistence acknowledgement or reset scope is shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-561-1: isolated comparison
Identify the owning probe task in the existing extra-settings heading. 3/3 matching static pairs. Owner context improves but title wraps to three lines and Back is pushed down. The fixture hides every actual setting, so do not judge full layout yet. Two title lines instead of one; only Back visible. Need eligible populated fixture and compact title. Title fits one line and names the owner, but no actual settings are visible in either render. No production change or workflow approval. Baseline `c916cf270aa3276c1639128a9f52032e4b8d44bb99bbc67c467ac3d9446005c4`; draft `be28320644880b5014dc7631fb745adaaa6a0485a70c14d41b3f9209050298a8`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-561-1).

### 2026-12-25 R16 astra-561-1: isolated comparison
Identify the owning probe task in the existing extra-settings heading. 3/3 matching static pairs. Capability-enabled fixture still produces the same incomplete body. Owner context improves but title wraps to three lines and Back is pushed down. The fixture hides every actual setting, so do not judge full layout yet. Capability-enabled fixture still produces the same incomplete body. Two title lines instead of one; only Back visible. Need eligible populated fixture and compact title. Capability-enabled fixture still produces the same incomplete body. Title fits one line and names the owner, but no actual settings are visible in either render. No production change or workflow approval. Baseline `c916cf270aa3276c1639128a9f52032e4b8d44bb99bbc67c467ac3d9446005c4`; draft `be28320644880b5014dc7631fb745adaaa6a0485a70c14d41b3f9209050298a8`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r16-astra-561-1).
