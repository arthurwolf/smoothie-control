# Extra settings — screen design history

**Source:** [x_edge_extra.yaml](x_edge_extra.yaml) · ID `probe-x-edge-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `11c070e270942dae42d2194ec4ff33aa1138be58b00764316ea59a2633fda531` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_x_edge_double ?? false`, `session.p_x_edge_slow ?? 30`, `session.p_x_edge_reads ?? 1`, `session.p_x_edge_spread ?? 0.02`, `session.p_x_edge_progressive ?? true`, `session.p_x_edge_protected ?? true`, `session.p_x_edge_measure ?? false`, `session.p_x_edge_check ?? false`, `session.p_x_edge_target ?? 0`, `session.p_x_edge_tolerance ?? 0.05`, `session.p_x_edge_history ?? true`, `session.p_x_edge_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [x_edge.md](x_edge.md).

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

Catalogue case 639. The identical generic Extra settings heading and immediately following Back are visible at 800×480, 360 round, 256×144 and 640×172. The empty large panel gives no indication that the session belongs to X edge, while the short views offer no first switch. Preserve the authored seven controlled switches, including Protected positioning; their state is a local option, not an observed interlock or a controller command. Proposal 1: heading · accept | root_0 | Use X edge · Extra settings on roomy roots and X edge options on short and round roots. Keep the axis prominent and center the round title. | Reduces the chance of editing Y-edge settings by mistake without adding a second heading. Proposal 2: scroll_area · accept | double | Inspect the missing body gate and resolved height. Restore the whole form in one fill viewport with Back outside, moving Back to a right strip on the short bar when appropriate. Use aligned sampling and policy groups on 800×480; retain all X session handlers and contrasting exact inputs. | Exposes the first settings immediately and supports uninterrupted traversal to reset. Proposal 3: fieldset · revise | check | Use a plain Acceptance fieldset with gap small around check, p_x_edge_target and p_x_edge_tolerance. Keep Target −9999…9999 and tolerance 0…999 in 0.01 steps with their existing draft writes. Name the verified X quantity, unit and datum only when established, and retain values when check is off. | Only Target is signed. The tolerance value is bounded 0–999, and the ± glyph denotes the symmetric margin rather than a signed editor. The datum is not shown. Proposal 4: alert · revise | retry_save | Show a nonclosable warning only for settings.probe.retry == true, use one action_text Retry save with events.action setting session.probe_retry=true, and preserve complete wrapping storage_status and its Session only fallback where needed. | The alert's bounded message could hide the end of a host error, and the Retry action is not a save acknowledgment. Proposal 5: sheet · revise | restore_defaults | Confirm actual scope before composing the consequence, then use a named local sheet open_key and explicit Cancel and Restore. Only Restore sets session.probe_reset=true; Back and dismissal close without writing. Preserve authorization, safe focus and return. | The generic probe_reset handler's scope cannot be inferred from the X-edge key prefix. Checks/uncertainties: Trace the actual X-edge parent push and inspect selected root and nonzero viewport, wide grouping, first 144p switch, bar exit and round-safe rows. | Test all flags including false overrides, Slow feed 5–100 by 5, readings 1–5, spread 0–1 and target/tolerance endpoints. Verify unchanged Y settings and parent X side, gap and work system. | Exercise touch swipe over switches, wheel and physical focus through Retry/Restore; retain drafts and scroll after return/resize. Check store denial, pending, acknowledgment and reset scope without motion. | No actual X datum, eligibility predicate, persistence consumer, confirmed reset effect or populated controls are shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
