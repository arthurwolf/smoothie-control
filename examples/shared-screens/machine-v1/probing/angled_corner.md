# Angled corner — screen design history

**Source:** [angled_corner.yaml](angled_corner.yaml) · ID `probe-angled-corner` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8ba4c0dfdf87f7f5df2340ea4014107ae731549881c61e3b3e14a4130d965bad` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Angled corner”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Angled corner`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_angled_corner_ball ?? 1`, `session.p_angled_corner_travel ?? 15`, `session.p_angled_corner_feed ?? 60`, `session.p_angled_corner_retract ?? 2`, `session.p_angled_corner_safe_z ?? 0`, `session.p_angled_corner_depth ?? 4`, `session.p_angled_corner_error ?? 3`, `session.p_angled_corner_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/angled_corner_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [angled_corner_geometry.md](angled_corner_geometry.md).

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

Catalogue case 540. Angled corner shows a title and a bottom Back button with a completely blank middle at 800×480, 360 round, 256×144 and 640×172. The bottom placement differs from the collapsed Alignment menu, so the same cause cannot be assumed. Eight exact numeric fields, Extra settings, Review and a guarded isometric canvas exist in source. Missing preview arrays alone do not explain absent inputs. A probe form should compare planned geometry with editable quantities; a mesh display or jog widget would introduce a different data model or actuation. Proposal 1: panel · accept | p_angled_corner_ball | Trace the selected root, entry routine state, visibility, measurement and clipping before editing. Restore the eligible field body and probe_preview in plain growing side-by-side panels at 800×480, retaining preview aspect ratio. Use a stacked form-first arrangement on round and short roots; reserve root_2 outside the body and preserve all pushes. | Makes the actual task reachable and permits comparison with the planned path instead of leaving a blank workspace. Proposal 2: fieldset · accept | p_angled_corner_travel | Group Ball radius, Search, Feed and Retract, then Clearance Z, Depth, Start uncertainty and target work system using small-gap plain fieldsets. Preserve all existing number_input IDs, session keys, signs, units, defaults, limits and steps. Give fields contrasting fill, persistent labels and centered exact values; identify the clearance coordinate frame only from the verified contract. Surface real validation errors before Review. | Keeps consequential motion parameters together and editable without trading precision for a slider. Proposal 3: select · revise | p_angled_corner_system | Retain the 54–59 step-1 number_input and numeric session change path as authoritative. If measured useful, supplement it with a centered six-item select labeled Target work system, using distinct string keys, explicit recognized-key-to-integer mapping and one shared session value. Preserve a visibly invalid restored value until corrected; do not change machine.work_offset. | Replacing p_angled_corner_system removes the existing exact numeric entry and draft binding. select stores strings, and an unmatched controlled key may show an empty field rather than a clear error. Proposal 4: scroll_area · accept | root_1_0_17 | Use one labeled fill viewport for the form on constrained roots, reveal focused inputs and position Extra settings and Review together after the last field. Use a fixed action area when measured space permits without hiding the first field. Retain root_2, exact navigation arguments and a readable preview below or beside the form. | Allows the complete configuration to be reached without compressing fields or paging. Proposal 5: empty_state · revise | probe_preview | Use a small local Preview unavailable state only after identifying the routine's required projection and current draft. Preserve fit:meet and each array guard. Keep the form independent and use a separate named reason only for confirmed whole-task ineligibility. | The canvas validates individual array lengths but supplies no overall preview status or draft correlation. Missing optional layers are not sufficient to declare failure. Checks/uncertainties: Trace the geometry-to-settings push and routine state, selected root, clipping and hit bounds. Compare supported and direct fixtures, including valid geometry and no drawing. | Preserve ball 0.01–50/0.01, search 0.01–500/0.1, feed 1–10000/1, retract 0.1–100, clearance ±9999, depth 0.1–500, uncertainty 0–100 and the exact frame range, defaults and session keys. | Check signed input, precision, incomplete edits, physical hint gutters, touch/encoder/keyboard/joystick/buttons, long form scrolling and return from angled_corner_extra and review.yaml. | Verify no motion on any edit or push, no stale projection after draft or controller change and unchanged downstream checks. | Eligibility, geometric frame, preview producer and validity of the populated shared roots cannot be established from these captures.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
