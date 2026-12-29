# Part presence — screen design history

**Source:** [part_presence.yaml](part_presence.yaml) · ID `probe-part-presence` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4051b58b53939a9d632cb601788487c3f3cd1b5aaf34bb4cb8ff0b08d342a256` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Part presence”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `text` (12), `number_input` (11), `set_state` (11), `circle` (9), `repeat` (8), `rect` (4), `button` (3), `container` (3), `line` (3), `navigate` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Part presence`, `X spot · mm`, `Y spot · mm`, `Datum · mm`, `Window · mm`, `Ball radius · mm`, `Search · mm`, `Feed · mm/min`, `Retract · mm`, `Clearance Z · mm`, `Depth · mm`, `Start uncertainty · mm`, `Extra settings`, `Review`, `Back`.
- Addressable binding references (sample): `session.p_part_presence_x_spot ?? 0`, `session.p_part_presence_y_spot ?? 0`, `session.p_part_presence_datum ?? 0`, `session.p_part_presence_window ?? 10`, `session.p_part_presence_ball ?? 1`, `session.p_part_presence_travel ?? 15`, `session.p_part_presence_feed ?? 60`, `session.p_part_presence_retract ?? 2`, `session.p_part_presence_safe_z ?? 0`, `session.p_part_presence_depth ?? 4`, `session.p_part_presence_error ?? 3`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/part_presence_extra.yaml`, `shared/machine-v1/probing/review.yaml`.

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

Catalogue case 590. Part presence is visible as a title with bottom Back in all four simulated views. The 800×480 body is entirely blank and neither micro, bar nor round has even X spot. There are eleven numeric configuration fields, not a presence observation. A highlighted virtual contact, if available, is not evidence of a part being present. Proposal 1: panel · accept | probe_preview | Inspect the actual body root and profile gate, including entry from Inspection after probe_routine=part_presence. Allocate growing form and preview panes at 800×480, horizontally paired entries at 640×172 and a single column on 256×144 and the round safe chord. Preserve the guarded canvas and prevent optional preview data from controlling form visibility. | Recovers the first decision and its visual context without implying that a presence test has executed. Proposal 2: fieldset · accept | p_part_presence_x_spot | Group X spot and Y spot as equal signed exact fields, followed by Datum and Window, under a plain small-gap Detection geometry legend. Preserve mm and 0.01 precision, original signed limits and Window's strictly positive minimum. Identify the verified coordinate frame and Window meaning before adding any derived limits. Retain the existing draft handlers and contrasting field treatment. | Keeps location and acceptance criterion together without converting them into a speculative range slider. Proposal 3: scroll_area · revise | Start uncertainty · mm | Use one named vertical fill scroll_area with small gaps, unshrunk individual labeled field rows and fade false or measured end clearance. Preserve the eleven number_input IDs and change events. Keep part_presence_extra.yaml before Review and the passive drawing downstream on narrow layouts. | A fixed fade can mask the final editor or navigation button, and a long fieldset cannot be treated as one focus-reveal unit on micro. Proposal 4: footer · accept | Review | Place existing Back and Review in a separated medium footer on the larger rectangle; use the equivalent fixed side arrangement on the bar. Keep Back on the bottom round chord and Review at the form end if two actions cannot fit. Preserve review.yaml as a navigation-only push. | Makes reviewing the proposed test distinct from running a presence check. Proposal 5: empty_state · accept | probe_preview | If the validated producer cannot draw the current spot, show Preview unavailable in that pane only. Never substitute Part absent or a synthetic contact; retain array bounds and invalidate stale spot images. | Prevents an unavailable drawing being confused with a negative inspection result. Proposal 6: stack · additional | p_part_presence_datum | Within the Detection geometry group use a separate row stack for Datum · mm and Window · mm on 800×480, each cell grow 1 and basis 0 with measured minima. Use stacked pairs on micro and round. Keep the original independent draft-to-session writes. | Distinguishes the signed reference from the positive window while keeping them visually comparable and separate from X/Y. Checks/uncertainties: Follow Inspection's part_presence session assignment before its direct push. Compare correct and mismatched contexts, uninitialized data and unsupported profiles. | Test X spot, Y spot and Datum independently at −9999, 0 and 9999 with hundredth precision; Window 0.01–9999 including rejected zero. Do not derive lower/upper bounds without a contract. | Check ball radius, Search minimum 0.01 versus step 0.1, Feed, Retract, signed Z, positive Depth and zero Start uncertainty. Preserve valid drafts after keyboard cancellation, physical focus movement, swipe, wheel, detours and resize. | Inspect the round exit, micro first X row, short bar actions and wide illustration. Verify current/invalid/stale spot output and exactly one review.yaml push, never an inspection request or automatic recovery action. | The spot coordinate frame, window interpretation, preview provider and any actual detection-result binding are absent. Neither status_led nor a gauge would be justified by these inputs.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
