# Taper — screen design history

**Source:** [taper_geometry.yaml](taper_geometry.yaml) · ID `probe-taper-geometry` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `db383f32d5d463dab10c44eaf660b035e21586333f6572995b7199fa0f477371` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Taper”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `circle` (9), `repeat` (8), `rect` (4), `container` (3), `line` (3), `text` (3), `button` (2), `number_input` (2), `set_state` (2), `back` (1), `canvas` (1), `ellipse` (1), `group` (1), `navigate` (1), `triangle` (1).
- Current visible labels from authored roots (sample, not a render): `Taper`, `Diameter · mm`, `Level · mm`, `Probe settings`, `Back`.
- Addressable binding references (sample): `session.p_taper_outer ?? 22`, `session.p_taper_level ?? 4`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/taper.yaml`.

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

Catalogue case 626. The supplied Taper title and lower Back match the next settings route at every size. There is ample blank space at 800×480, a vacant middle on 360 round, and no Diameter, Level or Probe settings in either 256×144 or 640×172. The two independent geometry inputs mean the sole onward link is not a reason to skip this page. The task is exact dimension entry, not inferred angle adjustment or motion. Proposal 1: panel · accept | probe_preview | Trace intended entry and inspect the selected body guards and bounds. For eligible 800×480 layouts use a growing plain row panel with a centered editor group and independently bounded fit-meet preview. On 640×172 prioritize fields and a right Back rail; place the preview after controls if it cannot be read beside them. Preserve Probe settings push to taper.yaml. | Restores the missing main task and exploits wide space without allowing an empty drawing to eliminate the controls. Proposal 2: stack · accept | p_taper_outer | Group Diameter · mm with its exact 1–500, 0.1-step input and Level · mm with its separate 0.01–9999, 0.01-step input. Use equal growing field shells with a small gap when both fit, otherwise a measured column; keep labels persistent, values centered and editable fills distinct. Place Probe settings immediately after the pair. | Makes the different precisions easy to compare and preserves the intended first decision. Proposal 3: scroll_area · revise | root_1_0_4 | Use one labeled vertical fill scroll_area when required with a measured preview region and stable Back. Prefer the preview before the final Probe settings button if physical reading past that button is unavailable. Keep the form top-aligned on overflow and disable fade where it covers content; center the short group only when it fits. | The diagram is passive; placing it below the last focusable control does not guarantee access on a button-only panel. The default fade can also obscure its lower edge. Proposal 4: heading · accept | root_0 | Use a compact Taper geometry heading, centered on the round chord and distinct from the following Taper settings heading. | Makes the selected task stage clear without progress indicators. Proposal 5: empty_state · accept | probe_preview | Show Preview unavailable in the drawing region when the producer cannot provide usable geometry. Keep optional layers independent and show a verified routine-specific unavailable reason only when the entire task really is filtered out. | Explains missing drawing data without inventing an angle, measurement or simulated probe path. Checks/uncertainties: Check the actual route selecting taper versus a direct open with no routine identity, across the eleven shared consumers and active size variants. Inspect selected root, parent visibility, remaining-height allocation and both expanded panel containers. | Test Diameter fallback 22, range 1–500 by 0.1, Level fallback 4, range 0.01–9999 by 0.01. Check canceled edits, zero rejection, long decimals and independent screen.draft_p_taper_outer and screen.draft_p_taper_level updates. | At 800×480 compare centered field shells with the guarded 120:100 drawing. At 640×172 reserve the first useful field and Back rail. Check stacked labels, edit hints, actual edge hits and full text on 144p and round. | Test swipe, wheel, keyboard entry, encoder, joystick and two-button access to Probe settings. Verify one push to taper.yaml and history Back with drafts, focus and scroll intact; neither action may send a probe request. | Check missing, partial, oversized and malformed plan layers, stale context and updated dimensions in both light and dark themes. Preserve optional drawing guards and distinguish the plan from measurement. | No populated geometry, projection producer, Level reference or effective routine guard is visible. The causes of identical blank parent and child renders are unproven.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
