# Extra settings — screen design history

**Source:** [bolt_circle_extra.yaml](bolt_circle_extra.yaml) · ID `probe-bolt-circle-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7afc5d22e8b2a3eb16c9f0157211695e1c9ae85b5b2c50b89e806398ee0b5758` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_bolt_circle_double ?? false`, `session.p_bolt_circle_slow ?? 30`, `session.p_bolt_circle_reads ?? 1`, `session.p_bolt_circle_spread ?? 0.02`, `session.p_bolt_circle_progressive ?? true`, `session.p_bolt_circle_protected ?? true`, `session.p_bolt_circle_measure ?? false`, `session.p_bolt_circle_check ?? false`, `session.p_bolt_circle_target ?? 0`, `session.p_bolt_circle_tolerance ?? 0.05`, `session.p_bolt_circle_history ?? true`, `session.p_bolt_circle_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [bolt_circle.md](bolt_circle.md).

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

Catalogue case 547. The Bolt circle Extra settings source has seven labeled switches and five numeric fields, but all simulated sizes show only Extra settings and a 48 px-looking Back row immediately beneath it. At 800×480 almost all space is vacant; the 360 round, 256×144 and 640×172 cases show no evidence of a scrollable form. The first step is to establish why the root body is missing. Sampling Readings is not the hole count. Protected positioning and Measure only are configuration options, not live machine safety measurements. No data supports a history chart on this page. Proposal 1: scroll_area · accept | double | Resolve the empty body with a populated bolt_circle context and inspect guards before reflow. Allocate a fill viewport above fixed Back, using a right Back column at 640×172. Keep the routine name with Extra settings, all seven labeled switch surfaces and five exact number inputs. Provide a visible overflow affordance. | Replaces the dead first view with accessible preferences and preserves the original return route. Proposal 2: section · accept | p_bolt_circle_reads | Use open small-gap sections for Sampling, Positioning, Tolerance and Reporting. Keep Readings near Maximum spread, distinct from the geometry hole count. Use two related columns at 800×480 if minimum widths fit; keep one continuous scroller. Identify Target and Tolerance units from their actual contract. | Prevents confusion between repeated readings and number of holes without hiding settings. Proposal 3: alert · revise | retry_save | Use the existing retry predicate with a single compact warning and events.action setting session.probe_retry=true only if the host status and action fit. Preserve a full wrapped status and independently guarded original Retry button otherwise. Keep neutral Session only when no persistence result is available. | The supplied status can be missing or exceed the alert's 200-character/six-line limit. The action has no separate disabled prop and the retry flag does not establish result semantics. Proposal 4: sheet · revise | restore_defaults | Confirm scope and show the actual affected settings in a short Cancel/Restore review, validating unchanged routine context on final activation. Use a measured sheet or inline review where modal controls cannot fit. Dismissal and Back must not write the reset flag. | A generic probe_reset session flag does not prove a bolt-circle-only reset. The sheet does not verify the routine or transaction itself. Checks/uncertainties: Trace bolt_circle.yaml through Extra settings and inspect actual variant and ancestor geometry under supported and filtered fixtures. | Verify original defaults: double/measure/check false, progressive/protected/history/uncertainty true. Check slow feed 5–100/5, readings 1–5, spread 0–1/0.01 mm, signed target ±9999 and tolerance 0–999, retaining exact draft events. | At all sizes traverse to final controls by swipe, wheel, rotary, joystick and buttons. Check stable toggle hit regions, no change during scroll, return/resize and no probe request. | Test status fallback, retry and reset requests, failure and unrelated draft preservation separately from machine execution. | No populated form, provider reset scope, storage state machine, or verified tolerance units are available.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
