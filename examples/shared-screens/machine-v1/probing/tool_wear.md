# Tool wear — screen design history

**Source:** [tool_wear.yaml](tool_wear.yaml) · ID `probe-tool-wear` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `23bab85550f0bcc18b7cf271f69d43d2c4e83787e3b9c95172227a6168e91ae1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Tool wear”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Tool wear`, `Tool`, `Loss limit · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_tool_wear_tool ?? 1`, `session.p_tool_wear_loss_limit ?? 0.05`, `session.p_tool_wear_ball ?? 1`, `session.p_tool_wear_travel ?? 15`, `session.p_tool_wear_feed ?? 60`, `session.p_tool_wear_retract ?? 2`, `session.p_tool_wear_safe_z ?? 0`, `session.p_tool_wear_depth ?? 4`, `session.p_tool_wear_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/tool_wear_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 633. The Tool wear heading and lower Back are visible on 800×480 and the 360 circle, with the same blank setup area between them on 256×144 and 640×172. Tool setter explicitly selects tool_wear. The key decision is the intended tool plus Loss limit, which defaults to 0.05 mm and allows zero. Neither a gauge nor a sparkline can describe actual wear from that threshold or the projected contacts. Proposal 1: panel · accept | probe_preview | Trace the selected root, parent visibility and measured bounds first. Give the main body remaining height; on 800×480 use a plain stretched row with a wider editor and separate fit-meet canvas. On narrow and round layouts move the bounded preview after the first decision in the form. | Restores a usable editor without sacrificing geometry or forcing a resizable split. Proposal 2: scroll_area · accept | p_tool_wear_tool | Use one labeled vertical fill area with small gaps for all nine labeled number_inputs and Extra settings. Preserve IDs, session fallbacks, exact steps and change handlers; keep labels and contrasting centered fields together. Use a right-hand action strip on short bars where measured space permits. | Makes Tool the first actionable row and keeps later parameters reachable without shrinking targets. Proposal 3: fieldset · accept | p_tool_wear_loss_limit | Group Tool and Loss limit under a compact plain legend such as Wear limit, gap small. Show mm at the loss input and bind error_text only to verified validation failures. Do not imply the entered tool is mounted. | Makes the affected tool and criterion easier to check together than separated rows. Proposal 4: empty_state · accept | probe_preview | Replace only the preview region with a small neutral Preview unavailable state when no usable drawing data exists; distinguish malformed geometry from unsupported preview when the producer supplies that distinction. | Explains the blank drawing without hiding valid editable controls. Proposal 5: footer · accept | root_1_0_19 | At 800×480 place existing Back and Review buttons in a labeled fixed footer with visible spacing. At 360 round reserve the lower chord for Back and retain Review in the continuous body; use the short-panel action strip where it fits. Keep the existing push targets and gates. | Reduces scrolling to review while keeping navigation distinct from starting a measurement. Proposal 6: key_value · additional | root_1_0_19 | On the 800×480 footer's middle region or immediately before Review on compact roots, show Draft tool with the validated effective session.p_tool_wear_tool integer. If space permits, show the distinct draft loss limit with hundredths and mm, preserving a real zero and using defaults only for established plan context. | After scrolling nine fields the operator can check the correct target and limit without mistaking the limit for measured loss or a mounted tool. Checks/uncertainties: Compare the actual setter.yaml → tool_wear.yaml push against direct entry and unavailable profiles. Check selected root and measured parent/content bounds across all eleven shared consumers. | Check Tool 1–999 by 1 and Loss limit 0–100 by 0.01, specifically 0, 0.05 and 100. Reject invalid entries without overwriting the other value. Verify ball radius stays separate and Search minimum 0.01 remains distinct from its 0.1 increment. | At 800×480 check the wider editor and actual 120:100 fit-meet drawing; on 640×172 measure the first row and side-action spacing. Check long labels, signed −9999 clearance and physical hints inside 144p and round-safe bounds. | Test swipe cancellation, wheel and keyboard entry, rotary/joystick/button navigation to Start uncertainty, tool_wear_extra.yaml and review.yaml. Preserve Back, scroll, tool identity and valid edits after return and resize. | Compare valid, absent, malformed, partial and stale preview arrays in both themes. Verify no machine request from edits or navigation, no inherited tool-diameter flags and fresh downstream review after session or epoch change. | The idle captures do not establish an editor failure cause, active-tool mapping, wear baseline, measurement series or projection freshness. No physical qualification is implied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
