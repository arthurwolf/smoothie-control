# Tool diameter — screen design history

**Source:** [tool_diameter.yaml](tool_diameter.yaml) · ID `probe-tool-diameter` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `33919fc89255953544bbd90d77e7a389cc65a0751206626d521ba024e6cc5bba` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Tool diameter”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Tool diameter`, `Tool`, `Tool size · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_tool_diameter_tool ?? 1`, `session.p_tool_diameter_tool_size ?? 6`, `session.p_tool_diameter_ball ?? 1`, `session.p_tool_diameter_travel ?? 15`, `session.p_tool_diameter_feed ?? 60`, `session.p_tool_diameter_retract ?? 2`, `session.p_tool_diameter_safe_z ?? 0`, `session.p_tool_diameter_depth ?? 4`, `session.p_tool_diameter_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/tool_diameter_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 629. Tool diameter and bottom Back are visible on all roots, including a single-line round title. At 800×480 the empty body should accommodate target and plan side by side; 640×172 and 256×144 show no Tool row. Tool setter establishes tool_diameter before its push. The authored tool number is an intended ID, not a mounted-tool observation. Neither historical listbox proposal for tools/detail nor a data_table supplies an actual roster here; the 1–999 exact field must remain. Proposal 1: scroll_area · accept | p_tool_diameter_tool | Trace the intended tool-diameter entry and selected root before changing guards. Restore all nine eligible fields in a vertical fill scroll_area with small gaps and a visible continuation cue. Keep Tool first, followed by Tool size, Ball radius and the exact travel fields; retain Extra settings as its own push. Preserve native exact-editor bindings, signs, limits and units. | Restores access to actual settings and last rows without a cramped paginated editor. Proposal 2: panel · accept | probe_preview | At 800×480 use a plain growing row panel with separately bounded tool form and fit-meet preview, reserving the minimum readable input width. At 640×172 prioritize target fields and right-side actions; on compact/round put the drawing after the fields in the same continuous flow. Never use drawing availability as the tool-form gate. | Shows relevant geometry alongside the chosen tool on large displays without losing compact edit access. Proposal 3: fieldset · accept | p_tool_diameter_tool_size | Use a plain small-gap Target tool fieldset containing the existing Tool integer 1–999 and Tool size · mm 0.01–9999 at 0.01. Provide contrasting centered values and keep probe Ball radius outside the group. Add a specific validation error only when verified by the profile; do not interpret a default as a mounted tool. | Separates tool identity and nominal input from probe geometry and potential future measured values. Proposal 4: key_value · revise | root_1_0_19 | Show a small Draft tool key_value using the validated effective integer from session.p_tool_diameter_tool ?? 1 only in established routine context. Distinguish unavailable context and invalid IDs. Place it beside Review when distant from Tool, not alongside a redundant visible editor. Do not invent an active tool binding. | A raw session lookup may be empty while the existing editor legitimately shows default 1. The draft must not imply that this tool exists or is mounted. Proposal 5: empty_state · accept | probe_preview | Show Preview unavailable only for confirmed missing or unusable drawing data, retaining guarded geometry and the editor. If the routine is genuinely unavailable, give the verified tool-probing reason independently. | Explains the blank region without fabricating a tool or measurement. Proposal 6: footer · revise | root_2 | Use a labeled footer at 800×480 with a bounded Draft tool child and explicit Back/Review target sizes. On the bar use a fixed right column. At 144p and round keep the original Back independently visible, and place Review with draft identity at the body end if needed. Preserve activate pushes and Back semantics. | Footer actions use a nonshrinking trailing group, and the optional middle content competes with them. The 144p view cannot be assumed to fit a draft label plus two actions. Checks/uncertainties: Follow setter.yaml's tool_diameter selection through to this page and compare direct entry and all eligible callers. Inspect actual layout/visibility gates and target field reveal. | Test Tool 1, 999, invalid integer and unavailable references; tool size 0.01–9999, radius 0.01–50, Search minimum 0.01 versus step 0.1, negative clearance and zero uncertainty. | Verify exact edit cancellation and independent writes, touch swipes, wheel and physical focus through Start uncertainty and tool_diameter_extra.yaml. Return via Back and resize with the selected tool and scroll retained. | Compare valid, partial, invalid and stale preview data after changes of target. Confirm review.yaml receives the correct draft context without a tool-selection, offset or probing request. | A tool catalogue, active tool telemetry, precise meaning of Tool size, preview binding lifetime and populated geometry are not supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
