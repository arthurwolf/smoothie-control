# Measure tool rack — screen design history

**Source:** [measure_tool_rack_geometry.yaml](measure_tool_rack_geometry.yaml) · ID `probe-measure-tool-rack-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5460d62de64a6cf422ca21b277ef76e556c8d515e7aaafa5d4e11c958cde3250` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Measure tool rack”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `container` (3), `line` (3), `text` (3), `button` (2), `number_input` (2), `set_state` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Measure tool rack`, `First tool`, `Last tool`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_measure_tool_rack_rack_start ?? 1`, `session.p_measure_tool_rack_rack_end ?? 6`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/measure_tool_rack.yaml`.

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

Catalogue case 585. Measure tool rack geometry currently shows the same blank shell as its following settings screen on all four sizes. Back is down at the bottom, and the 360 heading wraps over two lines. First tool and Last tool are independent integer entries, not evidence of continuous installed inventory. The 800×480 and 640×172 layouts can compare them without a separate picker. Proposal 1: panel · accept | probe_preview | Check which root and body predicates actually paint with a rack fixture. Assign growing plain panes to range and guarded preview at 800×480; use horizontal space for the endpoint pair at 640×172 with a fixed Back strip. Stack inside the 360 safe chord or on 256×144. Keep geometry independent of optional preview arrays. | Shows the target decision before the illustration and uses wide space without an adjustable split. Proposal 2: fieldset · accept | p_measure_tool_rack_rack_start | Use a small-gap Tool range fieldset for both existing number_inputs with persistent First tool and Last tool labels, centered contrasting fields and edit marks. Retain 1–999, step 1, defaults 1 and 6, and separate change handlers. Bind error_text to verified endpoint validation, never silently reorder or assert all intervening IDs exist. | Keeps the exact selected scope visible together without relying on an imprecise dual-thumb track. Proposal 3: scroll_area · revise | Probe settings | Use a single named vertical fill viewport where required, with complete unshrunk endpoint rows and the original root_1_0_4 push before the preview. Use fade false or reserve unobscured trailing space; keep Back fixed. Check that the host can scroll to passive content after the last focusable item. | The fixed fade can obscure Probe settings and unnecessarily tint a short fitting form. The passive preview also needs an accessible physical reading path when stacked. Proposal 4: empty_state · accept | probe_preview | Show Preview unavailable in the preview pane only when no valid routine geometry can be drawn. Preserve the bounded canvas drawing for valid data and suppress stale images from a previous range. | Avoids implying that a blank preview verifies inventory or that editing is impossible. Proposal 5: heading · additional | root_0 | Distinguish the geometry stage with a compact 'Tool rack · Range' heading or a measured 'Measure tool rack' heading and Range subtitle where height permits. Center the two-line version on round. Avoid repeating Range in a second legend on micro. | Shows that the operator is choosing affected tool IDs before entering probe settings, not requesting an immediate measurement. Checks/uncertainties: Compare the actual entry path and direct entry, including absent versus established rack context. Check First tool defaults to 1 and Last tool to 6 only as proposed values. | Exercise 1, 999, equal and reversed endpoints, invalid fractions, sparse tool configurations and changing/removing a referenced tool against the real validation service. Never reorder, clamp to a fictitious inventory or present a derived count as confirmed. | Measure wide endpoint peers, 640×172 rail and 256×144 first full field. Check round chord, keyboard typing, touch drag versus tap, encoder, joystick and two-button selection. Confirm one push to measure_tool_rack.yaml and retained endpoint drafts, focus and scroll after return and resizing. | Verify absent or stale geometry remains separate from ability to edit. No tool change, batch start or other machine request. | No inventory or order contract is shown. range_slider would force ordered handles and a coarse 999-value track; a static listbox cannot represent this domain.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
