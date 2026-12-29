# Probe history — screen design history

**Source:** [history.yaml](history.yaml) · ID `probe-history` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a0efd625061c9a3c30fa21b758f8513ff4d30949b90e03e01c3f42338e04126f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Probe history”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (5), `button` (3), `container` (3), `text` (3), `back` (1), `list` (1).
- Current visible labels from authored roots (sample, not a render): `History`, `No saved measurements`, `Choose a measurement`, `Measurement`, `Back`, `Compare`.
- Addressable binding references (sample): `screen.records.reference`, `screen.records.items`, `(len(screen.records.items) ?? 0) * 48`, `screen.records.detail`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [groups.md](groups.md).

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

Catalogue case 574. All four captures visibly say Unknown rather than History, followed by No saved measurements. Back is unframed text at the bottom, especially isolated at 800×480; it remains visible on the lower 360 chord and both short rectangles. The current title binding replaces the task with records.reference, while the empty predicate treats missing data as zero. A list/detail/reference workflow is authored but not shown populated. Proposal 1: heading · accept | heading | Use a stable foreground History heading, optionally Probe history where entry labels remain consistent. Remove the direct reference binding from the heading and allow compact centered alignment on the circle. | Eliminates the misleading Unknown title without manufacturing a reference. Proposal 2: empty_state · accept | empty | Replace the loose empty text with a small centered 'No saved measurements' state only when a successfully resolved items list is empty and no valid detail is selected. Request a distinct provider readiness/error signal if needed; use 'History unavailable' for confirmed unavailability, not a false zero. | Separates a legitimate empty history from unavailable data without adding an unsupported retry command. Proposal 3: scroll_area · accept | detail | Use a labeled vertical fill reading area for wrapping records.detail, preserving the existing reports list as the sole scrolling owner in list mode. Bound reports to actual available height instead of relying solely on len(items) × 48; avoid nested vertical scroll. Preserve window_size 80 and stable run selection. | Makes long detail accessible via encoder as well as touch and retains continuous record traversal. Proposal 4: footer · revise | back | Preserve the existing state-write order and Back action. Use a measured labeled footer with explicit action surfaces on wide views; at 256×144 or round keep Back fixed and place the named detail actions in reachable flow. Require valid selected point context for Compare based on the records provider; do not expose it on stale or absent runs. | The supplied Compare predicate checks point alone. It cannot establish a valid selection in transitional data, and a medium footer with three nonshrinking actions may not fit the micro view. Proposal 5: key_value · revise | compare | Bind a literal Reference key_value to the provider's validated matching display text only while a reference is active. Use stacked layout or wrapping text for long references. Retain a missing-reference reason when invalid and provide an explicit way to clear the comparison without relying on a valid detail. | reference_run and records.reference exist, but there is no demonstrated matching-reference identity or freshness signal, and key_value.value is capped at 80 characters. Checks/uncertainties: Check uninitialized, loading if supported, failed, known empty, one, 12, 80 and greater supported histories. Ensure empty and detail cannot overlap and reports has a usable bounded height rather than len × 48 when long. | Preserve reports.change → selected_run from screen.draft_reports. Compare copies selected_run to reference_run then clears selection; History clears both; Back exits normally. Check reference deletion and incompatible point runs. | Exercise long word-wrapped detail with touch, keyboard, wheel, rotary and two-button reading, and restore list position on return/resize. Verify no machine requests. | Readiness, run schema, exact selection identity and comparison rules are missing. data_table has 12 static row IDs, timeline has 10 static entries, and neither replaces the dynamic list. No numeric series or mesh is established for histogram or heatmap.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
