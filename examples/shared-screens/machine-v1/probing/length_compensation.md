# Length compensation — screen design history

**Source:** [length_compensation.yaml](length_compensation.yaml) · ID `probe-length-compensation` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `78b93cdebc68b97c61b944b69038e67b8626ce05856fbae485f261391e7be985` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Length compensation”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Length compensation`, `Tool`, `Tool length · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_length_compensation_tool ?? 1`, `session.p_length_compensation_tool_length ?? 10`, `session.p_length_compensation_ball ?? 1`, `session.p_length_compensation_travel ?? 15`, `session.p_length_compensation_feed ?? 60`, `session.p_length_compensation_retract ?? 2`, `session.p_length_compensation_safe_z ?? 0`, `session.p_length_compensation_depth ?? 4`, `session.p_length_compensation_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/length_compensation_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [setter.md](setter.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 581. Length compensation has a two-line title on 360 round and a single line on the three rectangular sizes. All show a bottom Back and no Tool, Tool length, Ball radius, remaining fields or Review. The first decision is which tool the proposed length concerns. The default tool 1 is not evidence that it is installed or active. Proposal 1: panel · accept | probe_preview | Resolve the selected body and any profile predicates with a populated length-compensation fixture. Allocate growing plain form and preview columns at 800×480, retaining fit:meet and the guarded drawing. At 640×172 use the width for compact paired fields and a separate exit strip; stack on 256×144 and round. Do not bind form visibility to optional preview output. | Makes the tool decision accessible even when visualization cannot be produced. Proposal 2: fieldset · accept | p_length_compensation_tool | Lead with a plain small-gap Tool setup fieldset containing Tool, Tool length · mm and Ball radius · mm. Preserve numeric IDs, defaults and session change handlers. Keep contrasting centered exact-entry fields with edit symbols; use a second group for search, feed, retract, signed clearance, depth and uncertainty. Show local validation only from known constraints. | Keeps tool identity next to its proposed length rather than implying a reported or applied offset. Proposal 3: scroll_area · revise | Start uncertainty · mm | Use a vertical fill scroll_area with a11y.label 'Length compensation settings', small gaps, unshrunk editor rows and a measured scroll cue. Disable the fade or provide end clearance if necessary. Keep the original length_compensation_extra.yaml push and allow the reference legend to be omitted on micro when it displaces Tool. | The fade covers a fixed bottom band and may hide the final field or Extra settings, especially on 256×144. The labeled viewport requires an explicit accessible region name. Proposal 4: footer · accept | Review | On 800×480 place existing Back and Review in a medium footer actions slot with a clear divider and measured separation. On short panels use equivalent fixed side actions where practical; on the circle keep Back on its chord and Review at the form end. Retain the push to review.yaml, never an apply action. | Makes the next step findable without confusing it with running compensation. Proposal 5: empty_state · accept | probe_preview | Use a small actionless Preview unavailable substitute only when the routine's verified drawable output is absent or invalid. Keep the form visible and avoid treating absent optional arrays as a fault. | Eliminates an unexplained empty pane without making a false safety claim. Proposal 6: key_value · additional | root_1_0_19 | On wide views show a small 'Proposed tool' pair next to the review area when the Tool field scrolls away. Bind value to the validated effective session.p_length_compensation_tool using the same default 1 in established context, not to any inferred active-tool observation. Keep the summary read-only. | Keeps the consequential target visible while editing lower settings without adding another tool picker. Checks/uncertainties: Compare normal setter entry against direct entry and mismatched routine state on eligible and excluded hosts. Verify the actual tool argument/session ownership and the absence of automatic tool selection. | Test Tool 1 and 999, invalid/noninteger values, Tool length 0.01–9999 and Ball radius 0.01–50 by hundredths. Check Search 0.01 versus step 0.1, signed clearance, zero uncertainty and preserved limits. | Inspect wide form/preview and footer bounds, 640×172 right actions, the round title and micro first Tool row. Traverse to Extra settings and Review by touch, wheel, keyboard and physical controls; preserve focus, scroll and valid drafts after detours and resize. | Check plan refresh on tool changes, denial and recovery. Neither Review nor editing applies compensation or requests motion. | No tool inventory, active-tool telemetry, preview validity contract, reset behavior or Review implementation is included. Static select/listbox options would not cover the 1–999 domain.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
