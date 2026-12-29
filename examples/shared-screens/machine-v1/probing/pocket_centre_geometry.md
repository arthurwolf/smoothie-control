# Pocket centre — screen design history

**Source:** [pocket_centre_geometry.yaml](pocket_centre_geometry.yaml) · ID `probe-pocket-centre-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4c7618754e6ae2ddb399cc327b562e8666602514ffda2c1e4524ce5d598df409` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Pocket centre”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `container` (3), `line` (3), `text` (3), `button` (2), `number_input` (2), `set_state` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Pocket centre`, `Width · mm`, `Height · mm`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_pocket_centre_width ?? 28`, `session.p_pocket_centre_height ?? 20`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/pocket_centre.yaml`.

Direct incoming source references (1, not a reachability claim): [centres.md](centres.md).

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

Catalogue case 597. Pocket centre geometry shows precisely the same visible title and bottom Back as its subsequent editor at 800×480, 640×172, 256×144 and 360 round. Even the simple Width and Height pair is absent. This should be an exact two-dimension decision with a secondary plan, not a sole-link intermediary or a measured center display. Proposal 1: panel · accept | p_pocket_centre_width | Trace the selected shared root and body visibility first. Where supported, place the original labeled number inputs and Probe settings in a growing plain panel beside probe_preview at 800×480; use a compact row layout at 640×172 with a right-hand exit. Stack content in the round safe area and on 256×144. Preserve both session bindings and push target. | Recovers the actual task without replacing exact editors with approximate controls. Proposal 2: fieldset · accept | p_pocket_centre_height | Use a plain small-gap fieldset with legend 'Pocket dimensions', persistent Width · mm and Height · mm labels and contrasting centred input surfaces. Bind error_text only to validated local errors; avoid duplicate headings on short variants. | Keeps the dimensions associated and explains invalid input without a modal. Proposal 3: scroll_area · revise | root_1_0_4 | Use a labeled fill scroll_area only where content exceeds the available body, with nonshrinking rows and a visible unobscured overflow cue. Disable fade if necessary, and retain Probe settings directly after the two inputs and before the preview in stacked layouts. Keep Back separate. | A fixed trailing fade is painted even at the end of a short form and can intrude substantially into the small 256×144 body. Proposal 4: empty_state · accept | probe_preview | Replace only the preview region with small 'Preview unavailable' when its producer confirms no usable geometry. If final filtering removes the entire form, show a separate task-specific unavailable reason in the body; never hide valid editors merely because drawing data is missing. | Distinguishes missing visualization from an unavailable operation. Proposal 5: heading · additional | root_0 | Use one measured Pocket centre heading with a Geometry qualifier or compact subtitle, centered on the round variant. If it replaces the fieldset's repeated dimensions introduction on micro, keep the individual Width · mm and Height · mm captions. | Makes the transition into Probe settings recognizable while reserving room for the first exact field. Checks/uncertainties: Follow Centres → pocket_centre_geometry.yaml with session.probe_routine=pocket_centre. Compare normal, direct, missing and excluded contexts; inspect the actual selected layout and ancestor guards. | Test Width default 28 and Height default 20 as proposed millimetres, unequal values, 0.01 minimum, 9999 maximum, hundredths, invalid zero and cancel. Ensure editing one does not rewrite the other. | Check wide paired fields and 120:100 meet canvas, bar exit width, round upper/lower chords and micro first-row fit. Exercise touch, wheel, keyboard, joystick, rotary and two-button selection of Probe settings, then Back with retained focus and drafts after resize. | Test missing, stale and malformed projection arrays independently of editor eligibility. Confirm one push to pocket_centre.yaml and no request or automatic action. | No populated geometry, projection producer, validation service or full parent layout is shown. Neither a heatmap nor an XY jog control is an appropriate substitute for these independent dimensions.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
