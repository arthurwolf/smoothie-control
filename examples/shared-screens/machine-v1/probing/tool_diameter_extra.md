# Extra settings — screen design history

**Source:** [tool_diameter_extra.yaml](tool_diameter_extra.yaml) · ID `probe-tool-diameter-extra` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0017ae3c7a78455f5ed94a4e6dbebb91bbd1e42857169f98e24ee30a316a4f5b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Extra settings”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (14), `switch` (7), `text` (7), `number_input` (5), `button` (3), `container` (2), `back` (1).
- Current visible labels from authored roots (sample, not a render): `Extra settings`, `Double touch`, `Slow feed · mm/min`, `Readings`, `Maximum spread · mm`, `Progressive search`, `Protected positioning`, `Measure only`, `Tolerance check`, `Target`, `Tolerance ±`, `Keep history`, `Show uncertainty`, `Session only`, `settings.probe.status ?? "Session only"`, `Retry save`.
- Addressable binding references (sample): `session.p_tool_diameter_double ?? false`, `session.p_tool_diameter_slow ?? 30`, `session.p_tool_diameter_reads ?? 1`, `session.p_tool_diameter_spread ?? 0.02`, `session.p_tool_diameter_progressive ?? true`, `session.p_tool_diameter_protected ?? true`, `session.p_tool_diameter_measure ?? false`, `session.p_tool_diameter_check ?? false`, `session.p_tool_diameter_target ?? 0`, `session.p_tool_diameter_tolerance ?? 0.05`, `session.p_tool_diameter_history ?? true`, `session.p_tool_diameter_uncertainty ?? true`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Direct incoming source references (1, not a reachability claim): [tool_diameter.md](tool_diameter.md).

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

Catalogue case 630. The 800×480, 640×172 and 256×144 views all show Extra settings followed by a high Back. The 360 circle leaves its central band unused, with no target identity or settings visible. This route is for diameter-specific options, not tool selection. The acceptance Target is not established as equal to the parent Tool size, and the shared storage status is independent of the requested tool. Proposal 1: scroll_area · accept | double | Resolve the tool_diameter_extra route from the selected parent tool, visibility gates and body sizing. Restore seven labeled switch rows, five contrasting exact inputs and storage actions in one vertical fill scroll_area. Use two related groups on 800×480, a single column on round/144p and a right Back rail on the bar. Preserve each p_tool_diameter_* binding and visible_when action condition. | Makes all options accessible without splitting a single tool plan across pages. Proposal 2: heading · accept | root_0 | Identify Tool diameter options, retaining Extra settings as route context where space permits. Center a compact version on round and distinguish it from tool-length options. | Improves orientation when alternating between tool measurement tasks. Proposal 3: key_value · revise | root_0 | Use a passive Draft tool pair only with validated same-routine context; resolve the effective parent default consistently, and show Tool not selected for genuinely missing context or a separate invalid-target state. Use layout_mode stacked if necessary and avoid displacing Double touch on 144p. | Absence of a written session key can mean an untouched valid default 1. Conversely a stored ID alone does not prove a current tool selection or mapping. Proposal 4: fieldset · accept | check | Use a plain small-gap acceptance fieldset for check, p_tool_diameter_target and p_tool_diameter_tolerance. Verify and label the checked quantity and unit; preserve the signed numeric domain and separate spread threshold. Do not silently seed Target from parent Tool size. | Makes nominal, acceptance and repeatability values distinguishable. Proposal 5: alert · accept | retry_save | Show an inline nonclosable warning on settings.probe.retry==true with the actual storage reason and Retry save setting session.probe_retry=true. Keep full storage_status and fallback Session only when appropriate; do not synthesize success. | Makes storage failure actionable while preserving the draft. Proposal 6: sheet · revise | restore_defaults | After verifying the affected set, open a local-key sheet with a concise consequence and Cancel/Restore actions. Restore alone sets session.probe_reset=true, retaining existing host guards. Dismiss on Back or scrim without writes and invalidate confirmation after a tool or controller-context change. | A shared reset flag may affect multiple tools/routines, and a visual sheet cannot enforce its own transaction scope. Checks/uncertainties: Trace tool_diameter.yaml → tool_diameter_extra.yaml and compare direct entry with absent, default and changed target contexts. Check actual body allocation at all four dimensions and across eligible callers. | Exercise all seven switches including explicit false overrides, slow feed 5–100 by 5, spread 0–1 by 0.01, readings 1–5, signed Target ±9999 and tolerance 0–999 by hundredths. Preserve nominal tool size. | Touch-scroll over the switch row without activation; reach offscreen storage and reset using keyboard, wheel, encoder, joystick and buttons. Verify retained focus, scroll and drafts on resize/Back. | Check the single Retry save handler, status wrapping beyond alert limits, denial, pending/confirmed storage, reset cancellation and changed target. No probing or tool-change request. | No real tool mapping, measured diameter, confirmed storage response, reset handler or populated view is available.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
