# Extra settings — screen design history

**Source:** [tool_length_extra.yaml](tool_length_extra.yaml) · ID `probe-tool-length-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `abb7657f96fafb6af43b0314d09f9ae759d2137097b219bdeed77795dfe2f38d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_tool_length_double ?? false`, `session.p_tool_length_slow ?? 30`, `session.p_tool_length_reads ?? 1`, `session.p_tool_length_spread ?? 0.02`, `session.p_tool_length_progressive ?? true`, `session.p_tool_length_protected ?? true`, `session.p_tool_length_measure ?? false`, `session.p_tool_length_check ?? false`, `session.p_tool_length_target ?? 0`, `session.p_tool_length_tolerance ?? 0.05`, `session.p_tool_length_history ?? true`, `session.p_tool_length_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [tool_length.md](tool_length.md).

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 632. Only the generic Extra settings heading and an upper Back appear in the four captures. The 800×480 body and 360 central chord are vacant, and the 256×144 and 640×172 views expose no first option. The intended scope is the tool-length draft. Seven existing controlled switches and five exact inputs should remain individually accessible; they do not constitute live measurement or offset application. Proposal 1: scroll_area · revise | double | Trace the actual tool_length_extra push, ancestor predicates and layout. Use one vertical fill scroll_area with an accessible name, nonshrinking rows, small gaps and fade false where needed. Place related groups side by side only at measured wide widths. Retain a fixed Back, using a separate bar column. | The 20 px trailing fade is unconditional. The status and last reset action may be obscured when the list reaches its end. Proposal 2: heading · accept | root_0 | Use Tool length options with Extra settings context where space permits. Center a compact Length options title on the round top chord with an accessible full task name. | Distinguishes this routine from tool-diameter settings at entry. Proposal 3: key_value · revise | root_0 | Use a read-only Draft tool key_value with the same validated effective number, default 1 only in established tool_length context. Distinguish missing context or invalid input, never claim mounted identity, and avoid an extra line ahead of the first micro switch when the identity can sit in the heading area. | An unset session key is not necessarily an unknown draft because the parent has a tool-number fallback. Proposal 4: fieldset · accept | check | Group check, p_tool_length_target and p_tool_length_tolerance in a plain small-gap acceptance fieldset. Verify the actual controlled quantity and units before adding captions. Preserve signed Target, nonnegative Tolerance ± and 0.01 resolution; do not substitute the nominal parent length or Maximum spread. Bind error_text only to confirmed validation. | Clarifies which value is tested and separates it from the nominal length and measured result. Proposal 5: alert · accept | retry_save | On settings.probe.retry==true present a nonclosable inline storage warning with the reported reason and Retry save action setting session.probe_retry=true. Preserve storage_status wrapping and Session only fallback. Use provider acknowledgements, never the request flag, for successful persistence. | Makes an unsuccessful save understandable and recoverable without disturbing the tool draft. Proposal 6: sheet · revise | restore_defaults | Confirm reset scope, use a local open_key with Cancel and Restore, and retain the shared flag write solely on confirmed Restore. Keep Back, scrim and Cancel nonmutating, restore trigger focus and invalidate an open prompt if the target/session changes. | The reset handler's effect on length, other routines and storage is unknown. A sheet is only a visual confirmation scaffold. Checks/uncertainties: Compare parent navigation with direct entry and changed tool identities; inspect first and last rows on all four sizes and actual caller themes. | Check Slow feed 5–100 by 5, readings 1–5, spread 0–1, Target ±9999 and tolerance 0–999 with hundredth precision. Test all Boolean overrides, cancellation and clear distinction from nominal length. | Swipe through switch labels, use wheel, keyboard, rotary, joystick and buttons to Retry/Restore, and retain scroll and valid drafts on return and resize. | Test missing/long store status, retry denial, actual acknowledgment and reset effects via machine-disabled fixtures. No command on editing or replay after recovery. | Acceptance meaning, active-tool source, reset extent, store acknowledgment and populated layout are unknown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
