# Circularity — screen design history

**Source:** [circularity_geometry.yaml](circularity_geometry.yaml) · ID `probe-circularity-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b31d4b3663729c455250ea37b7b33a8d5f42ddd982d82f9bb821438e3cef8ca5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Circularity”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `container` (3), `line` (3), `button` (2), `set_state` (2), `text` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `number_input` (1), `segmented_control` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Circularity`, `Diameter · mm`, `Samples`, `12`, `16`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_circularity_outer ?? 22`, `choice`, `text(session.p_circularity_samples ?? 8)`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/circularity.yaml`.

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

Catalogue case 557. The same Circularity title and bottom Back appear as on the following settings page at 800×480, 360 round, 256×144 and 640×172. Neither Diameter nor the existing Samples strip is painted. The task is a real geometry decision; it must not be bypassed simply because Probe settings is the only onward link. Proposal 1: panel · accept | p_circularity_outer | Check resolved geometry eligibility and measured body using a populated circularity session. At 800×480 place the two editors and Probe settings together in a growing pane beside the fit-meet preview. Use a right Back column on the 640×172 variant and stack a centered group before the preview on round and micro. Retain exact centered contrasting diameter entry, its 1–500 mm range and 0.1 step. | Restores the short editor as a useful first view rather than allowing an empty canvas to dominate. Proposal 2: segmented_control · revise | samples | Keep root_1_0_0 and the exact diameter input, add a visible Samples caption, retain the three literal string items and bind choice. Keep bindings.value as text(session.p_circularity_samples ?? 8). Use individually guarded change actions for screen.choice equal to '8', '12' or '16' writing the matching integer only. Show invalid restored counts as invalid rather than coercing them; measure cell widths and selection outline. | The segmented_control label is accessible but not visible, and its cells grow from their label widths rather than guaranteed equal zero bases. The current catch-all maps unexpected keys to 16. Proposal 3: scroll_area · accept | root_1_0_3 | Use one vertical fill viewport on overflow, with Diameter then Samples then the named Probe settings push and accessible preview. Keep Back fixed and focused rows fully revealed. | Retains exact entry and access to the next route on short panels without dividing the task. Proposal 4: empty_state · revise | probe_preview | Use the compact actionless fallback only for confirmed unusable current geometry. Retain the 120:100 meet canvas and all guarded layers; verify required layers with the producer and suppress an outdated drawing without blocking editing. | Valid contacts and path capacity are independent. Array presence alone does not establish that a projection matches the active draft. Proposal 5: heading · additional | root_0 | Replace the indistinguishable heading with 'Circularity · Geometry' at a measured h2 or h3 level, centered on round. Avoid a second introductory band. | Clarifies that the next push opens different settings rather than reloading this form. Checks/uncertainties: Test diameter 1, 22, fractional values and 500 mm at step 0.1; cancel editing and restore the same draft after resizing. | Compare 8, 12 and 16 choices with known matching fixture projections, including 16 contact pairs and paths beyond 12 segments. Check invalid and absent state separately. | Check first field and exit clearance on micro/bar, selected versus focused control on the circle, touch scroll, wheel, keyboard, encoder and two-button selection. Probe settings must push circularity.yaml once without sending a request. | The preview producer, selected parent conditions and actual rendered Samples hit bounds are absent.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
