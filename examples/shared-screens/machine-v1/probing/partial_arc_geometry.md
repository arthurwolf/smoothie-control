# Partial arc — screen design history

**Source:** [partial_arc_geometry.yaml](partial_arc_geometry.yaml) · ID `probe-partial-arc-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c64eed6a4da63881a95106364de773666a8fc16083a25b0f3dcdc3a7e7a90907` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Partial arc”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `container` (3), `line` (3), `text` (3), `button` (2), `number_input` (2), `set_state` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Partial arc`, `Diameter · mm`, `Arc · °`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_partial_arc_outer ?? 22`, `session.p_partial_arc_sweep ?? 130`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/partial_arc.yaml`.

Direct incoming source references (1, not a reachability claim): [inspection.md](inspection.md).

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

Catalogue case 594. The 800×480 rectangle has a large empty center, as does the 360 circle. At 256×144 and 640×172 the title and bottom Back remain readable but Diameter, Arc and Probe settings are missing. This is a bounded sweep and diameter decision rather than a full-circle rotary adjustment. The geometry route owns real editable state and must remain in the workflow. Proposal 1: panel · accept | probe_preview | Trace Inspection's partial_arc state assignment and actual selected geometry root. Give the eligible body positive growth; at 800×480 place the two fields and Probe settings beside the guarded fit:meet preview. At 640×172 use horizontal label/value pairs with a separate Back strip; stack at 256×144 and inside the round safe chord. Do not depend on preview output to expose inputs. | Brings the editable geometry into view while preserving a spatial reference on wider panels. Proposal 2: fieldset · accept | p_partial_arc_outer | Group the existing input nodes under Arc geometry with small gap. Use persistent Diameter · mm and Sweep · ° labels, centered contrasting fields and edit marks. Keep p_partial_arc_outer 1–500 step 0.1 and p_partial_arc_sweep 5–355 step 1, existing fallbacks and session writes. Show validation errors only for established constraints. | Disambiguates diameter from radius and sweep from a start angle while preserving exact entry. Proposal 3: scroll_area · revise | Probe settings | Use a labeled vertical fill viewport with full-size input rows, an unobscured overflow cue and fade false if required. Place root_1_0_4 immediately after the fields and before the passive drawing in the stacked variants. Retain the original push and outside Back. | The default fade is an unconditional 20-pixel lower gradient; it can obscure an offscreen action or imply more content after the last row. Proposal 4: empty_state · accept | probe_preview | When the actual producer has no usable arc geometry, replace only its pane with a small Preview unavailable state. Retain checks on array lengths and strides and refresh or suppress old imagery when the dimensions change. | Avoids implying that a blank or outdated preview validates the proposed geometry. Proposal 5: heading · additional | root_0 | Use 'Partial arc · Geometry' in a measured compact heading, centered on round. Where this names the group adequately, omit repeated Arc geometry copy on the short layout and retain the two labeled inputs directly. | Distinguishes the geometry and probe-settings stages without introducing a wizard or consuming a second title row. Checks/uncertainties: Trace Inspection's partial_arc state assignment, normal geometry entry and direct entry. Check the first field and the title/exit gap at 256×144, horizontal bar configuration and 360 chord limits. | Check default 22 mm and 130° as drafts; test diameter 1, fractional 0.1 increments and 500, sweep 5, 355 and rejected 0/360. Verify signed or nonnumeric invalid text cannot silently become a valid proposal. | Exercise keyboard typing, adaptive entry, touch swipe, wheel, encoder, joystick and buttons to Probe settings. Confirm one push to partial_arc.yaml, no probe command, and restored values, scroll and focus after resize or Back. | Test different valid projections and optional-empty lists, cap/stride violations and rapid sweep changes. Confirm the illustration is current and not an actual position, completed arc or orientation inferred from defaults. | The projection validity and update contract, actual parent layout and activation context are missing. A knob's 270-degree sweep would not represent the proposed 5–355° geometry faithfully.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
