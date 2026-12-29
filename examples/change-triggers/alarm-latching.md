# alarm-latching — screen design history

**Source:** [alarm-latching.yaml](alarm-latching.yaml) · ID `alarm_latching` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2bba388c83b45b7f858dba6eeacdc5837d742824aa94626089cc0116f01df734` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen for a latched alarm that stays until acknowledged after its cause is cleared. Everything on it is simulated.

- Root kind: `container`.
- Component/node kinds in current source: `button` (3), `set_state` (3), `container` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Alarm latched`, `Simulate alarm (local only)`, `Clear simulated cause`, `Acknowledge latch`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- No route: standalone developer test screen, not part of any interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+46/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+12/−2).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 41. This standalone fixture tests a latch, not a machine alarm management workflow. All captures show an unlatched state with Simulate alarm outlined and the other two controls appearing as text. At 800×480 and 640×172 the controls are extremely wide; on the round view the first caption wraps near the top. At 256×144 the additional latched-state content could displace Acknowledge. The actual predicate combines a fixture alarm code and a screen-local simulated cause. Proposal 1: alert · accept | banner | Replace conditional text with a nonclosable small tonal warning alert visible while alarm_latched. Bind text to distinguish simulated cause active, fixture alarm code present, and cause clear · acknowledge latch. Keep the existing separate guarded acknowledgement; do not wire alert dismissal. | Makes persistence and the blocked action observable without implying a machine reset. Proposal 2: label · accept | banner | Add a foreground local-test identifier and show a short unlatched status when the latch is false. Use the same reserved status region as the alert where possible. | Explains the otherwise blank top state without a large heading. Proposal 3: stack · accept | raise | Use a small-gap row stack with wrapping for raise and clear on rectangles with sufficient width, equal growth and usable minima; use an inset centered column on round and narrow roots. Keep acknowledge separate with a persistent themed button surface and retain action IDs and guards. | Creates visible targets and a distinct acknowledgement while recovering short-panel height. Checks/uncertainties: Use a short local-test identifier, an unlatched status and a mutually exclusive nonclosable alert. Display both causes when both apply, and distinguish a clear cause with a still-latched result. Retain no dismissal or machine reset action in the alert. | Preserve the existing change-trigger latch assignment and the repeated no-cause guard on acknowledge, including machine.alarms.0.code and screen.simulated_alarm. Acknowledgement currently has no additional alarm_latched guard; do not silently change the fixture's test surface. | Exercise initial state, raise, clear, reassert, fixture-only code, simultaneous causes, changing code, clearance and an acknowledgement race. Clearing the simulated cause must not clear the latch or affect the fixture source. | At 256×144 measure the alert's minimum 36 px plus padding and wrapped text against three complete controls. Use a single continuous body if the active fixture overflows. Check round chords and neighboring touch bounds. | Verify keyboard, encoder, joystick and two-button focus, stable IDs and that all changes remain local. No console, recovery, controller acknowledgement or machine requests. | The supplied images do not show the latch populated or the fixture trigger definition in full. Absence of the first code is not a general indication of machine safety; trigger timing and disabled styling require runtime evidence.

### Historical comparison or proposal — index.html
Source: [index.html](../../docs/ui-manual/_site/pages/change-triggers/index.html). Historic evidence; reconcile actual current revision before acting.

Reference Latch alarms and disarm confirmations with bounded state-only reactions. A binding changes what a control displays. on_change changes local authored state when a watched value changes. Declare it on the screen or a node: The latch stays true after telemetry clears. A separate explicit acknowledgement can clear it. A trigger fires on any result change , including true to false; its action condition decides whether to write. initial: true also evaluates the action on screen mount. Without it, mounting only records a baseline. Only screen/session set_state actions are permitted. Watch explicit state, machine or capability fields; no timers, navigation, plugins or machine commands. Use ?? to handle missing values. For disarming, watch every prerequisite and conservatively treat missing or stale telemetry as unavailable. In the source checkout, contracts/spec/change-triggers-v0.1.md defines ordering, Unknown values, limits and retirement. The loadable screen examples are examples/change-triggers/alarm-latching.yaml and examples/change-triggers/disarming.yaml ; neither performs a machine operation. These are repository paths, not files served by this manual. The visible screen settles triggers after ordinary actions and before rendering. Equal results do not fire. Nested writes run in later bounded waves. Hidden owners retire; restored covered screens catch up to the latest snapshot. Feedback loops quarantine that screen’s triggers with an actionable diagnostic; replace the screen after correcting the authored cycle. These are user-interface reactions, not machine safety interlocks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
