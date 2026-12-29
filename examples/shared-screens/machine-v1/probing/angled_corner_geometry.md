# Angled corner — screen design history

**Source:** [angled_corner_geometry.yaml](angled_corner_geometry.yaml) · ID `probe-angled-corner-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `275f529541f42d9a8a9ce40d4a8ed80b59d8082b5c4e0562cd2dbe5d905dcd61` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Angled corner”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `container` (3), `line` (3), `text` (3), `button` (2), `number_input` (2), `set_state` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Angled corner`, `Angle · °`, `Corner · °`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_angled_corner_angle ?? 0`, `session.p_angled_corner_corner_angle ?? 75`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/angled_corner.yaml`.

Direct incoming source references (1, not a reachability claim): [corners.md](corners.md).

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

Catalogue case 542. The Angled corner geometry view is indistinguishable from the settings view in the supplied captures: the 800×480 body is blank above a full-width Back, the 360 circle has an empty center, and 256×144 and 640×172 show no editable value or forward action. Two distinct degree quantities and a Probe settings push exist in source. Even absent preview data the operator should be able to identify the geometry stage and edit eligible fields. No evidence supports normalizing orientation, substituting a dial or treating the planned path as a measured corner. Proposal 1: panel · accept | p_angled_corner_angle | First trace the real originating action, routine state, capability conditions, variant selection and child bounds to resolve why no body paints. Restore the eligible two-field editor and probe_preview in plain growing panels, side by side at 800×480 and where the bar's width allows. Stack the fields first on round and 144p. Keep the original Probe settings push and independent Back. | Makes the setup task available instead of treating a missing body as an aesthetic whitespace issue; permits immediate comparison with the sketch. Proposal 2: fieldset · accept | p_angled_corner_corner_angle | Use a plain small-gap Geometry fieldset, with both original number_input controls on contrasting surfaces and persistent degree labels. Clarify 'Angle' versus 'Corner angle' using the confirmed geometric reference; preserve session.p_angled_corner_angle default 0 and p_angled_corner_corner_angle default 75, bounds and step. Center values with room for the minus sign and do not wrap or normalize signed endpoints. | Makes the two distinct quantities understandable while retaining direct exact entry rather than relying on a visually ambiguous dial. Proposal 3: scroll_area · accept | root_1_0_4 | On constrained roots use one labeled vertical fill viewport containing the two exact input groups, Probe settings and the planned preview in measured order. Keep Back outside. On the short bar use remaining width for preview rather than reducing field heights, and expose the full focused field on the circle. | Preserves access to the complete geometry and forward route without pages or tiny touch targets. Proposal 4: empty_state · revise | probe_preview | Preserve view_box 120×100, fit:meet and all existing per-array guards. Require a verified current angled-corner projection before showing the plan. Use a compact local Preview unavailable fallback only for a confirmed missing/invalid projection, retaining both eligible inputs. Keep a separate whole-task fallback only for an actual gating condition. | Array divisibility and upper bounds protect individual draw loops, not whole-preview availability or correspondence to the current angle pair. Proposal 5: heading · additional | root_0 | Use a compact stage-qualified Angled corner geometry heading where measured, centered on the round chord, with an appropriately short variant rather than an additional introductory row. | Distinguishes this editor from the following Angled corner probe settings without requiring a wizard. Checks/uncertainties: Resolve the originating routine selection and compare actual body visibility, width and height with an intentionally supported fixture and a filtered one across shared consumers. | Exercise p_angled_corner_angle default 0, −360, −1, 0 and 360; p_angled_corner_corner_angle default 75, bounds 1–179; preserve step 1, signs and distinct draft-to-session writes. | Compare 800 and bar split layouts with stacked micro and round views. Check full label/input focus reveal, long translations, touch, wheel, arrows, two-button, joystick and encoder entry. | Verify Probe settings pushes angled_corner.yaml exactly once and Back restores edits, selection and scroll. Check rapid edits, malformed and maximum preview arrays, no stale contacts and no machine request. | No populated geometry session, angle reference convention, projection-generation logic or selected-root measurements are supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
