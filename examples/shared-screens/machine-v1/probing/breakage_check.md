# Breakage check — screen design history

**Source:** [breakage_check.yaml](breakage_check.yaml) · ID `probe-breakage-check` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ceb3edae2d00b6f2b875d140c8ee0ea827b67126d126e7364b010c8a030a531e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Breakage check”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (10), `circle` (9), `number_input` (9), `set_state` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Breakage check`, `Tool`, `Loss limit · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_breakage_check_tool ?? 1`, `session.p_breakage_check_loss_limit ?? 1`, `session.p_breakage_check_ball ?? 1`, `session.p_breakage_check_travel ?? 15`, `session.p_breakage_check_feed ?? 60`, `session.p_breakage_check_retract ?? 2`, `session.p_breakage_check_safe_z ?? 0`, `session.p_breakage_check_depth ?? 4`, `session.p_breakage_check_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/breakage_check_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 551. The Breakage check simulation shows only its title and Back at 800×480, 360 round, 256×144 and 640×172. The extensive blank body is not a demonstrated absence of measurements or a successful check. Nine exact numeric fields and two onward routes exist in source. Tool and Loss limit are the first decision; the value 1 is a draft default for each, not evidence that tool 1 is mounted or that a millimetre was lost. A tool listbox would require an actual eligible inventory; a gauge, histogram or status lamp would require measured results not supplied here. Proposal 1: panel · accept | probe_preview | Resolve the populated breakage_check body and inspect capability conditions and bounds. Give a growing form pane priority, with a separate fit-meet preview at 800×480. On 640×172 place Back and Review in a right column; on round and micro stack the plan after the fields. Never suppress Tool because the drawing is empty. | Makes the target decision accessible before supporting detail and retains context on wide panels. Proposal 2: fieldset · accept | p_breakage_check_tool | Put Tool and Loss limit · mm first in a plain small-gap fieldset labeled Check target. Keep exact numeric inputs, 1–999 tool ID and 0–100 mm loss limit at 0.01 precision. Use contrasting centered fields and identify the number as the intended tool, never the mounted tool. Bind errors only to verified validation. | Prevents confusing a threshold with a measured loss or assuming tool 1 is mounted. Proposal 3: scroll_area · accept | p_breakage_check_ball | Use a single labeled vertical viewport including the target group, all remaining radius/travel/feed/retract/Z/depth/uncertainty rows and onward buttons as needed. Preserve exact field events and fixed Back; separate Extra settings from Review. | Makes detailed parameters reachable without deprioritizing the first two critical fields. Proposal 4: empty_state · revise | probe_preview | Preserve the 120×100 fit:meet canvas and all per-layer length/divisibility checks. Present a compact local Preview unavailable state only for a verified missing or invalid current plan. Keep the Tool/Loss limit form independent and show a separate task-specific reason only for confirmed unsupported routine context. Never label a drawing as a passed check. | The source guards individual geometry arrays but does not establish which layers constitute a valid breakage plan or how a drawing is invalidated after a tool change. Checks/uncertainties: Trace actual originating routine selection, resolved root and ancestor bounds with supported and filtered shared hosts. Compare 800 side-by-side form/preview, 640 right action column, round chords and micro first-field fit. | Exercise Tool 1–999 step 1, Loss limit 0–100 step 0.01 mm, radius 0.01–50, search 0.01–500 with step 0.1, feed 1–10000 mm/min, retract 0.1–100, signed clearance ±9999, depth 0.1–500 and uncertainty 0–100. Preserve defaults and exact draft-to-session writes. | Test invalid intermediate values, changed intended tool, missing/mismatched actual tool if available, malformed tip/path arrays and no previous-tool projection reused. | Use swipe, wheel, keyboard, joystick, encoder and buttons through Extra settings and Review. Verify breakage_check_extra.yaml and review.yaml pushes only, restored draft and focus after return/resize, and unchanged downstream authorization and execution checks. | No supported populated fixture, mounted-tool observation, review contract, measurement results or preview provenance is provided. The reason for the missing working body remains unresolved.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
