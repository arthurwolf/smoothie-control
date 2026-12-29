# Extra settings — screen design history

**Source:** [eccentricity_extra.yaml](eccentricity_extra.yaml) · ID `probe-eccentricity-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2ec6f009d6b96e3941c31a1f5f65d861acb922748b6a31a51baf5f5132bd6e8d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_eccentricity_double ?? false`, `session.p_eccentricity_slow ?? 30`, `session.p_eccentricity_reads ?? 1`, `session.p_eccentricity_spread ?? 0.02`, `session.p_eccentricity_progressive ?? true`, `session.p_eccentricity_protected ?? true`, `session.p_eccentricity_measure ?? false`, `session.p_eccentricity_check ?? false`, `session.p_eccentricity_target ?? 0`, `session.p_eccentricity_tolerance ?? 0.05`, `session.p_eccentricity_history ?? true`, `session.p_eccentricity_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [eccentricity.md](eccentricity.md).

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

Catalogue case 564. Extra settings and Back appear at the top on 800×480, 640×172, 256×144 and the 360 circle. Nothing identifies Eccentricity or exposes the authored options. Fix the resolved body before deciding how to use spare space. A history preference does not supply history samples for a chart or establish that preferences were saved. Proposal 1: heading · accept | root_0 | Identify Eccentricity and Extra settings together, using a compact title on short panels and a centered heading on round. Keep the parent route name recognizable. | Reduces editing the wrong calibration profile. Proposal 2: scroll_area · revise | double | Retain a single named vertical fill region with nonshrinking rows, measured visible scroll cues and fade false where the last control is obscured. Keep the normal labeled Back outside and test a right Back rail on 640×172. | The fill viewport is appropriate, but fade paints a fixed bottom gradient even at the end, which is particularly intrusive in the 144-pixel view. Proposal 3: section · accept | progressive | Group existing switches and fields in noncollapsible Sampling, Positioning and Results sections. Place Sampling opposite Positioning/Results on 800×480 when measured widths fit; stack elsewhere. Keep switches on their labeled surfaces. | Improves scanning compared with a flat list or accordion. Proposal 4: fieldset · accept | check | Use a compact plain evaluation fieldset containing Tolerance check, Target and Tolerance ±. Keep original bounds, sign and 0.01 resolution; label the verified eccentricity quantity and units rather than guessing. | Keeps tolerance distinct from Maximum spread. Proposal 5: alert · revise | retry_save | Use a literal Retry save action_text and events.action setting session.probe_retry=true; keep the original predicate and fallback. Use the existing wrapping status/button layout instead if six lines or 200 characters cannot carry the full reason. | Retry may be available with no status or with a message too long for the bound alert. Proposal 6: sheet · revise | restore_defaults | Verify scope before writing the sheet title and consequence. Use a dedicated open_key; Cancel, scrim and Back close without writing, Restore alone sets probe_reset and closes. Preserve focus and suppress repeated dispatch through the actual handler. | The generic reset key cannot prove a routine-only reset or modal Back behavior. Checks/uncertainties: Check Calibration → Eccentricity → Extra settings with nondefault reference values and all seven switch states. Verify that false is retained when a switch defaults true. | Inspect signed Target ±9999, tolerance 0–999, Maximum spread 0–1 mm, direct editing and cancellation. Preserve p_eccentricity_* values only. | Exercise swipe without toggle, physical focus through Retry and Restore, return after resize, storage denial and recovery. Check round title and full-row hits in both themes. No machine request. | The parent predicates, selected root, validation units, persistence response and reset scope are absent from the evidence.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-563-1: isolated comparison
Identify the owning probe task in the existing extra-settings heading. 3/3 matching static pairs. Two lines instead of one; Back remains visible. The fixture hides all actual settings. Two lines use more vertical space; Back alone visible. Full fit remains untested. Owner context fits; form body absent before and after; populated fixture required. No production change or workflow approval. Baseline `9abd250c855153a6590861ce3f445edb4acea45fcc2ad6a153f315d1251dedc1`; draft `ebe4b7851385a010081e30c22f9fa7a2fb95f42902e6ed46a6724f81bebc7eea`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-563-1).

### 2026-12-25 R16 astra-563-1: isolated comparison
Identify the owning probe task in the existing extra-settings heading. 3/3 matching static pairs. Capability-enabled fixture still produces the same incomplete body. Two lines instead of one; Back remains visible. The fixture hides all actual settings. Capability-enabled fixture still produces the same incomplete body. Two lines use more vertical space; Back alone visible. Full fit remains untested. Capability-enabled fixture still produces the same incomplete body. Owner context fits; form body absent before and after; populated fixture required. No production change or workflow approval. Baseline `9abd250c855153a6590861ce3f445edb4acea45fcc2ad6a153f315d1251dedc1`; draft `ebe4b7851385a010081e30c22f9fa7a2fb95f42902e6ed46a6724f81bebc7eea`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r16-astra-563-1).
