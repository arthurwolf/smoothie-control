# Angled slot — screen design history

**Source:** [angled_slot.yaml](angled_slot.yaml) · ID `probe-angled-slot` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `afcc3295bde70bf4c8e2fd00475afb838ce716cc12fc5f23bcd6605e6d02ccd9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Angled slot”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Angled slot`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_angled_slot_ball ?? 1`, `session.p_angled_slot_travel ?? 15`, `session.p_angled_slot_feed ?? 60`, `session.p_angled_slot_retract ?? 2`, `session.p_angled_slot_safe_z ?? 0`, `session.p_angled_slot_depth ?? 4`, `session.p_angled_slot_error ?? 3`, `session.p_angled_slot_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/angled_slot_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [angled_slot_geometry.md](angled_slot_geometry.md).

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

Catalogue case 543. Angled slot paints only a title and bottom Back at 800×480, 360 round, 256×144 and 640×172. Unlike the preceding menu, the blank middle appears allocated rather than visibly collapsed. Source establishes eight exact probe settings and an optional-looking projection, not evidence that either is correctly instantiated. Alignment supplies the initial angled_slot routine key through geometry; the subsequent settings editor must preserve that identity. A plotted history, heatmap or joystick cannot replace the guarded plan. Extra settings and Review are navigation, not execution. Proposal 1: panel · accept | probe_preview | Trace the selected root, visibility predicates and measured bounds using a populated angled_slot session. In the eligible body allocate a growing plain row panel at 800×480 with a form pane and fit-meet preview pane. At 640×172 reserve a right action column; on 256×144 and round stack the preview after the inputs. Do not condition the editor on nonempty preview arrays. | Restores a useful first action and simultaneous preview where space permits without an adjustable splitter. Proposal 2: scroll_area · accept | p_angled_slot_ball | Use one labeled vertical fill viewport for the existing ordered fields and any overflowing preview. Keep labels with contrasting centered number inputs, retain all ranges, session updates and signed entry. Keep Back outside; keep Review and Extra settings directly accessible, in the viewport when fixed placement would crowd it. | Makes all eight edits reachable without paging or reducing touch targets. Proposal 3: select · revise | p_angled_slot_system | Keep p_angled_slot_system at 54–59, step 1, default 54 with its exact original change-to-session event. Where space and testing justify an additional picker, use the six literal G54–G59 labels with recognized keys mapped explicitly to integers. Show unrecognized saved values as invalid rather than falling back to another frame. No coordinate request. | A select-only replacement removes the exact numeric system entry and introduces a separate string state. An invalid controlled key may produce a blank selection. Proposal 4: empty_state · revise | probe_preview | Use the small local fallback only when current angled-slot preview generation is confirmed absent or invalid. Preserve full fit:meet and the existing count checks; do not condition the form on arrays. Separate a verified routine eligibility reason from preview failure. | The supplied guard checks shape per layer but no required-layer or freshness contract identifies a valid slot projection. Proposal 5: heading · accept | root_0 | Use a foreground heading identifying Angled slot and Probe settings, with short centered text on the circle and a compact role on short bars; match the arriving link. | Distinguishes this stage from geometry without another navigation row. Proposal 6: fieldset · additional | p_angled_slot_ball / p_angled_slot_safe_z | Group radius, search, feed and retract under a literal Probe settings legend and the remaining positioning/frame fields under a second plain small-gap group, using contrast-filled original numeric inputs. Avoid redundant legends if they displace the first field. | Separates sampling parameters from signed clearance and target frame without adding navigation or sacrificing precision. Checks/uncertainties: Trace the real geometry push and inspect populated, missing-context and filtered roots. Check all eleven consumers and layout boundaries. | Exercise radius 0.01–50, search minimum 0.01 with step 0.1, feed 1–10000, retract, negative clearance, depth, zero uncertainty and target G54–G59. Preserve every original default and unit. | Test touch scrolling, physical traversal to Extra settings and Review, return and resize. Confirm only session edits and exact pushes, no probe motion or stale projection. | No actual field geometry, preview producer, coordinate frame or routine availability information is demonstrated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-542-5: isolated comparison
Trial a task-specific header that identifies the context; preserve all fields and actions. 3/3 matching static pairs. Three-line title reduces diagram scale and moves it down; retain short title on circle. Inputs absent in both fixtures. Two-line title significantly shrinks the already-small diagram; reject long copy for micro. One-line heading fits with diagram and footer unchanged; no actual input fields shown, so full form still untested. No production change or workflow approval. Baseline `3fd2142ae2bf467f6788a1426ae7abf0f3ae38f5b716e4b31c5c4eb385589190`; draft `37f02d89974118b37d8b6af18551d508e49cf6a77a3e9a3516a65772a403d740`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-542-5).

### 2026-12-25 R16 astra-542-5: isolated comparison
Trial a task-specific header that identifies the context; preserve all fields and actions. 3/3 matching static pairs. Capability-enabled fixture still produces the same incomplete body. Three-line title reduces diagram scale and moves it down; retain short title on circle. Inputs absent in both fixtures. Capability-enabled fixture still produces the same incomplete body. Two-line title significantly shrinks the already-small diagram; reject long copy for micro. Capability-enabled fixture still produces the same incomplete body. One-line heading fits with diagram and footer unchanged; no actual input fields shown, so full form still untested. No production change or workflow approval. Baseline `3fd2142ae2bf467f6788a1426ae7abf0f3ae38f5b716e4b31c5c4eb385589190`; draft `37f02d89974118b37d8b6af18551d508e49cf6a77a3e9a3516a65772a403d740`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r16-astra-542-5).
