# Extra settings — screen design history

**Source:** [breakage_check_extra.yaml](breakage_check_extra.yaml) · ID `probe-breakage-check-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3b6bbf9b0370af879c2b3af355d526ca44679b3efd328c86808f408e7b6181c9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_breakage_check_double ?? false`, `session.p_breakage_check_slow ?? 30`, `session.p_breakage_check_reads ?? 1`, `session.p_breakage_check_spread ?? 0.02`, `session.p_breakage_check_progressive ?? true`, `session.p_breakage_check_protected ?? true`, `session.p_breakage_check_measure ?? false`, `session.p_breakage_check_check ?? false`, `session.p_breakage_check_target ?? 0`, `session.p_breakage_check_tolerance ?? 0.05`, `session.p_breakage_check_history ?? true`, `session.p_breakage_check_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [breakage_check.md](breakage_check.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 552. All four simulated views show only Extra settings and Back. Back immediately follows the title even at 800×480, unlike the bottom exit on the routine editors. Neither Double touch nor the storage status appears. This is not evidence of normal list overflow. Establish the breakage-check entry context before changing the shared body. These are proposed settings, not tool-condition readings. Proposal 1: scroll_area · accept | double | Inspect the breakage_check parent push and resolved body guards; restore the settings as one vertical fill viewport with a compact routine-qualified heading. Reserve fixed Back, on the right of the bar. Keep switch names and controls together and exact labeled number fields contrast-filled; use paired groups across the wide viewport. | Restores access to the absent settings without hiding protection or obscuring return. Proposal 2: fieldset · accept | p_breakage_check_target | Group check, Target and Tolerance ± under a plain small-gap legend identifying the actual checked quantity once verified. Retain the original signed Target range and 0.01 resolution, keep both drafts through switch changes, and do not relabel either as Loss limit. | Avoids mixing two distinct criteria when preparing a breakage check. Proposal 3: alert · revise | retry_save | Use a small warning alert with closable false, literal action_text 'Retry save', bindings.text from settings.probe.status with a truthful fallback, and events.action setting session.probe_retry=true only under the original retry predicate. Retain wrapping text and the existing button instead where the message or action cannot fit. | The alert action is below the message in the expansion, even at small size. Its message is limited to 200 characters and six lines; replacing unrestricted wrapping text could hide the storage failure. Proposal 4: sheet · revise | restore_defaults | Verify reset scope first. Open a sheet through a dedicated screen open_key; place Cancel first and Restore second in actions. Cancel closes locally; Restore raises probe_reset once and closes. Require modal Back and focus-return verification before adoption. | The sheet provides visual containment and dismissal but its expansion does not establish physical Back interception or initial focus. The reset flag is not routine-specific. Checks/uncertainties: Compare normal entry and direct entry with supported, missing and excluded contexts. Inspect actual child bounds, 360-round chords, the 256×144 first complete row and 640×172 exit rail. | Exercise all seven switch inversions, slow feed 5–100 by 5, spread 0–1 by 0.01, signed Target and zero tolerance. Preserve tool identity and parent threshold. | Traverse through Restore by swipe, wheel, encoder, arrows, joystick and two buttons. Check cancellation, resize, retry denial, uncertain storage and recovery without replay or machine requests. | Ancestor layout and guards, tool context, evaluation units, reset scope and storage acknowledgement are not supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
