# Partial arc — screen design history

**Source:** [partial_arc.yaml](partial_arc.yaml) · ID `probe-partial-arc` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bbe02a1a3ba600541e80dfb4f63c3a654b7fe4609c229b2963654dd188e7eaa1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Partial arc”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `text` (9), `number_input` (8), `repeat` (8), `set_state` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Partial arc`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Work system · G`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_partial_arc_ball ?? 1`, `session.p_partial_arc_travel ?? 15`, `session.p_partial_arc_feed ?? 60`, `session.p_partial_arc_retract ?? 2`, `session.p_partial_arc_safe_z ?? 0`, `session.p_partial_arc_depth ?? 4`, `session.p_partial_arc_error ?? 3`, `session.p_partial_arc_system ?? 54`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/partial_arc_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

Direct incoming source references (1, not a reachability claim): [partial_arc_geometry.md](partial_arc_geometry.md).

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

Catalogue case 592. Partial arc's setup and geometry routes both paint only the title and bottom Back across 800×480, 640×172, 256×144 and 360 round. The settings page should offer eight exact parameters with a proposed work system and retain the incoming sweep. A plan is not a measured arc or an active frame. Proposal 1: panel · accept | probe_preview | Trace the actual Inspection→partial_arc_geometry.yaml→partial_arc.yaml path and selected root. Restore the eligible growing form beside the fit:meet preview at 800×480. On the bar use compact label/value rows with a fixed right action column; stack on 256×144 and the safe round chord. Keep editor availability separate from optional preview arrays. | Makes setup useful even if a geometry preview cannot be drawn. Proposal 2: key_value · revise | Partial arc | Use literal Proposed diameter and Proposed sweep key_value labels, with bindings.value from the actual resolved p_partial_arc_outer and p_partial_arc_sweep drafts only in a verified partial_arc context. Format mm and degrees once and distinguish uninitialized or invalid state. Place summary beside the preview on wide views. | The geometry controls can resolve defaults 22 mm and 130° without writing session keys. Missing raw keys alone do not prove absent geometry. Proposal 3: select · revise | p_partial_arc_system | Retain p_partial_arc_system with the G prefix and Proposed work system label. Trial a separately keyed controlled selector only for a verified supported set, map each valid G54–G59 choice explicitly to its numeric value and reject invalid state without coercion. Preserve numeric edit cancellation. | A static select cannot dynamically disable individual unsupported codes, and its internal string key does not replace the original exact integer editor. Proposal 4: scroll_area · revise | Review | Use one named fill scroll_area with small gaps and nonshrinking rows. Disable fade or measure trailing clearance; keep Back outside, and Review outside only when usable. Preserve the original pushes and all numeric change handlers. | An unconditional fade can hide the last action, especially on 256×144. Proposal 5: empty_state · accept | probe_preview | For unavailable validated arc geometry show Preview unavailable in its pane only. Keep existing bounded draw lists, allow optional empty elements and discard out-of-date geometry after a changed sweep. | Avoids presenting a blank or stale arc as a verified plan. Checks/uncertainties: Follow Inspection → partial_arc_geometry.yaml → partial_arc.yaml with default and edited 1–500 mm diameters and 5–355° sweeps. Check stale geometry after changes and valid optional-empty drawing layers. | Exercise Search minimum 0.01, Feed 10000, signed Clearance Z and all six target system values. Use touch, keyboard, wheel, encoder, joystick and buttons to reach partial_arc_extra.yaml and review.yaml and return with scroll, focus and draft. | Check round chords, bar actions, first micro field and wide summary fit in both themes. Ensure no WCS change, probing or automatic reactivation on recovery. | Actual projection completeness, frame telemetry, eligibility and the Review consumer are not shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
