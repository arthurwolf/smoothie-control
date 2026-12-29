# Extra settings — screen design history

**Source:** [pocket_centre_extra.yaml](pocket_centre_extra.yaml) · ID `probe-pocket-centre-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9971d20dbd7447496a37297902ed2bef3092068c375a59acd1b949c2b0cbd847` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_pocket_centre_double ?? false`, `session.p_pocket_centre_slow ?? 30`, `session.p_pocket_centre_reads ?? 1`, `session.p_pocket_centre_spread ?? 0.02`, `session.p_pocket_centre_progressive ?? true`, `session.p_pocket_centre_protected ?? true`, `session.p_pocket_centre_measure ?? false`, `session.p_pocket_centre_check ?? false`, `session.p_pocket_centre_target ?? 0`, `session.p_pocket_centre_tolerance ?? 0.05`, `session.p_pocket_centre_history ?? true`, `session.p_pocket_centre_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [pocket_centre.md](pocket_centre.md).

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

Catalogue case 596. All four simulated panels stop at the generic Extra settings title and upper Back button. This omits the entire preference and storage area, not just a clipped final row. Pocket centre requires clear identity because its switches and generic evaluation fields otherwise look exactly like other routines' options. The current work-system proposal must not be lost on return. Proposal 1: heading · revise | root_0 | Use a measured h2 or h3 foreground heading with Pocket centre and Extra settings together on short rectangles, or subtitle where height permits. Center the round title without losing the first control. | heading has level h1–h4, not a compact text-role prop. Proposal 2: scroll_area · revise | double | Verify eligibility and measured parent height first. Use one labeled vertical fill area with small gaps and unobscured scroll indication, keeping original session and exact-entry handlers. Reserve Back outside, including the right bar column. | The proposed fade can cover the last target, and a growing region does not correct an unrelated hidden ancestor. Proposal 3: fieldset · accept | check | Use a small-gap plain fieldset for Tolerance check, Target and Tolerance ±. Keep signed Target −9999–9999, tolerance 0–999, step 0.01 and the exact contrasting input fields. Identify the actual pocket quantity and units after verifying the consumer; do not infer a coordinate component or suppress values when check is off without evidence. | Associates the acceptance choice with the correct inputs without implying a measured centre. Proposal 4: alert · revise | storage_status | Use a literal Retry save action_text and events.action setting probe_retry=true only under the original predicate. Bind reported status with a neutral absence fallback. Retain the wrapping status and original single retry button when space or length requires. | A six-line bounded alert cannot guarantee preservation of the host's full status or a large retry hit. Proposal 5: sheet · revise | restore_defaults | Verify reset scope, then use a dedicated screen-keyed sheet with Cancel before Restore. Explicitly close both actions; only Restore writes probe_reset. Verify local Back and scrim dismissal, focus return and no interrupted replay. | The reset key is shared and modal focus/Back routing is not guaranteed by the template. Checks/uncertainties: Test all seven switches, slow feed 5–100 by 5, readings 1–5, spread 0–1 mm, signed Target and zero tolerance. Retain parent dimensions and G system. | Check 800×480 group widths, round hit bounds, 256×144 first row and bar exit. Exercise swipe, wheel, keyboard and physical focus through reset, return and resize. Verify denied, uncertain and confirmed storage states without probing. | The pocket evaluation definition, storage service lifecycle, reset extent and missing-body cause are not shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-595-1: isolated comparison
Identify the owning probe task in the existing extra-settings heading. 3/3 matching static pairs. Three-line heading crowds top; Back pushed down, form body absent. Prefer shorter one-line or measured compact heading on circle. Two-line title uses more space; only Back visible. Need eligible populated fixture. Contextual title fits one line, but settings body is missing in both; no full layout verdict. No production change or workflow approval. Baseline `5a008feebecc7dddb4330dee23afba264e7116309a878565cca0435b2e7971aa`; draft `6f7e5baccb01ec5dc0bab3a54061c040b8d9c69f50b6bfb2764b3e6fd382e686`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-595-1).

### 2026-12-25 R16 astra-595-1: isolated comparison
Identify the owning probe task in the existing extra-settings heading. 3/3 matching static pairs. Capability-enabled fixture still produces the same incomplete body. Three-line heading crowds top; Back pushed down, form body absent. Prefer shorter one-line or measured compact heading on circle. Capability-enabled fixture still produces the same incomplete body. Two-line title uses more space; only Back visible. Need eligible populated fixture. Capability-enabled fixture still produces the same incomplete body. Contextual title fits one line, but settings body is missing in both; no full layout verdict. No production change or workflow approval. Baseline `5a008feebecc7dddb4330dee23afba264e7116309a878565cca0435b2e7971aa`; draft `6f7e5baccb01ec5dc0bab3a54061c040b8d9c69f50b6bfb2764b3e6fd382e686`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r16-astra-595-1).
