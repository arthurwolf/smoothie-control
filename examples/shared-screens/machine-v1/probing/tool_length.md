# Tool length — screen design history

**Source:** [tool_length.yaml](tool_length.yaml) · ID `probe-tool-length` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `65a98ea3c989cb809147bc09a5e6ff595393da9fc80ebe1a3c500ba3df0504bb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Tool length”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Tool length`, `Tool`, `Tool length · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_tool_length_tool ?? 1`, `session.p_tool_length_tool_length ?? 10`, `session.p_tool_length_ball ?? 1`, `session.p_tool_length_travel ?? 15`, `session.p_tool_length_feed ?? 60`, `session.p_tool_length_retract ?? 2`, `session.p_tool_length_safe_z ?? 0`, `session.p_tool_length_depth ?? 4`, `session.p_tool_length_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/tool_length_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [setter.md](setter.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 631. Tool length appears with bottom Back but without Tool, Tool length · mm, Ball radius or Review on the simulated 800×480, 360 round, 256×144 and 640×172 views. The setter route writes tool_length before navigation. The nominal length defaults to 10 mm; it is neither a current Z coordinate nor a measured tool offset. A z_control issues jog requests and cannot substitute for any of these fields. Proposal 1: scroll_area · revise | p_tool_length_tool | After verifying all parent guards and bounds, use one named vertical fill viewport with small gaps and nonshrinking rows, fade false where required and an unobscured continuation indicator. Preserve all nine exact-input IDs, session fallbacks, min/max/steps and existing change events, with Tool first. | The scroll proposal is sound except that the default fade permanently masks the final 20 px, potentially hiding Extra settings on short layouts. Proposal 2: panel · accept | probe_preview | At 800×480 split a growing plain panel into independently measured form and fit-meet preview columns. At 640×172 protect a right action rail and an actionable field before allocating drawing width; on 144p and round place any drawing after settings in the one scrolling flow. Keep the editor independent of optional drawing arrays. | Allows useful preview comparison on wide displays without suppressing exact input on smaller ones. Proposal 3: fieldset · accept | p_tool_length_tool_length | Place the existing Tool 1–999 and Tool length · mm 0.01–9999 at 0.01 within a plain small-gap Target tool fieldset. Mark the length as a draft, keep Ball radius and Clearance Z separate and label the physical length reference only after confirming it. Bind error_text to verified target validation. | Distinguishes intended tool geometry from actual measured length or applied offset. Proposal 4: key_value · revise | root_1_0_19 | Use Draft tool with the validated effective p_tool_length_tool number, respecting fallback 1 only under the established plan. Mark invalid or absent context explicitly and do not derive an active-tool reading. Keep the readout by Review where it adds information after scrolling. | A passive draft readout must agree with the effective numeric input even when the session key has not been written yet. Proposal 5: empty_state · accept | probe_preview | Replace only unusable preview data with a small Preview unavailable state, preserving the full editor. A genuinely filtered tool-length routine needs its own verified explanatory reason instead. | Distinguishes absent diagram data from inability to configure the task. Proposal 6: footer · revise | root_2 | Use a labeled fixed footer with measured buttons and optional draft identity at 800×480; on 640×172 use a separate right action column. At 360 round and constrained micro widths place Review with target context in the body and retain fixed Back. Preserve tool_length_extra.yaml and review.yaml as navigation-only pushes. | Footer actions and middle content do not automatically fit the same narrow row. The supplied 144p image leaves little room for field and action content together. Checks/uncertainties: Compare setter-origin and direct entry with initialized and unavailable tool-length profiles across shared consumers, selected roots and layout thresholds. | Test tool 1/999, length 0.01–9999 in hundredths, ball radius 0.01–50, Search's 0.01 minimum and 0.1 step, signed clearance, valid zero uncertainty and unit fit. | Exercise exact typing and cancellation, wheel/touch scrolling and encoder, joystick and two-button reveal through both forward routes. Check return and resize retain draft, tool and scroll. | Compare target changes to diagram freshness, malformed or missing layers and Review identity. Verify no motion, tool selection or offset write and renewed review after recovery changes. | Mounted-tool data, nominal length reference, validation provider and actual populated pane measurements are not evidenced.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
