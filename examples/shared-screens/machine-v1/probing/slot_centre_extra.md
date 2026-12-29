# Extra settings — screen design history

**Source:** [slot_centre_extra.yaml](slot_centre_extra.yaml) · ID `probe-slot-centre-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cc45529855a10252f7d90b349c83e2d470af01e09ab8a59c40e3166afadfc4c6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_slot_centre_double ?? false`, `session.p_slot_centre_slow ?? 30`, `session.p_slot_centre_reads ?? 1`, `session.p_slot_centre_spread ?? 0.02`, `session.p_slot_centre_progressive ?? true`, `session.p_slot_centre_protected ?? true`, `session.p_slot_centre_measure ?? false`, `session.p_slot_centre_check ?? false`, `session.p_slot_centre_target ?? 0`, `session.p_slot_centre_tolerance ?? 0.05`, `session.p_slot_centre_history ?? true`, `session.p_slot_centre_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [slot_centre.md](slot_centre.md).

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

Catalogue case 612. The short rectangles and 800×480 show the generic Extra settings title followed immediately by Back; the 360 circle has the same exit above a blank central band. No controls identify the parent Slot centre or its selected Across axis. The source nonetheless contains seven independent Boolean options, five exact values and storage actions. Neither slot width nor center location is established as the acceptance Target. Proposal 1: heading · accept | root_0 | Use 'Slot centre' and an 'Extra settings' subtitle where room permits; use 'Slot options' on compact variants with corresponding entry naming. | Maintains identity without duplicating the parent axis picker. Proposal 2: scroll_area · accept | double | Resolve body filtering and bounds before restoring a growing vertical viewport. Use one continuous column on round and micro, related side-by-side acquisition and checking groups on 800×480, and a fixed right Back column on the bar. Keep original labeled switches, exact fields and all p_slot_centre_* mappings. | Provides usable navigation through actual settings instead of the top-loaded exit. Proposal 3: fieldset · accept | check | Group check, p_slot_centre_target and p_slot_centre_tolerance under a compact acceptance legend. Verify what the slot target denotes and its units before adding labels. Keep signed target, nonnegative ± tolerance and hundredths precision; do not silently clear either when check changes. | Makes the actual criterion understandable without assuming it is slot width or centre position. Proposal 4: alert · revise | retry_save | When settings.probe.retry == true, show a nonclosable warning with a concise supported status and one Retry save action setting session.probe_retry=true. Keep full wrapping storage_status for longer text and the existing Session only fallback; never duplicate the trigger or infer success. | A warning alert has a 200-character bound and six-line limit. The retry flag cannot supply missing failure details or confirm persistence. Proposal 5: sheet · revise | restore_defaults | Establish the reset scope before describing it. Use a sheet with a screen-local open_key, Cancel and Restore actions, preserve guards and set session.probe_reset=true only in Restore's activation. Ensure Back and scrim clear only the open state and return focus to restore_defaults. | The reset request is not scoped by the control's ID; its shared consumer may affect more than the slot options. Proposal 6: empty_state · accept | root_0 | Show 'Slot options unavailable' with the verified cause only when no eligible settings remain. | Makes absence actionable without manufacturing a routine state. Proposal 7: key_value · additional | root_0 | On roomy layouts show Draft axis beside the routine context only when the established slot session supplies a recognized p_slot_centre_across value, mapping 0 to X and 1 to Y. Keep missing or invalid identity explicit and do not write a default. | Helps keep tolerance edits associated with the intended slot orientation without adding another selector. Checks/uncertainties: Trace the parent push, profile gates and measured viewport across all four sizes; test empty, partial and populated fixtures without treating absent rendering as filtering. | Exercise Double touch false/true, Slow feed 5–100 by 5, Readings 1–5, spread 0–1, Target ±9999 and tolerance 0–999 by 0.01. Check true defaults overridden by false. | Swipe over Protected positioning; traverse to conditional Retry and Restore by wheel, keyboard, rotary, joystick and buttons. Restore axis, frame, focus, scroll and valid drafts after Back and resize. | Check retry/reset outcomes and repeated activation using inert traces; no probe request. | The accepted measurement, reset consumer, storage acknowledgment and populated body are unseen.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
