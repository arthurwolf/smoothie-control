# disarming — screen design history

**Source:** [disarming.yaml](disarming.yaml) · ID `disarming` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `37139dff8675485ba4fcab22b924975cc7b916d4fc08b2d9f1da0502e2061144` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen checking that an armed confirmation disarms itself when its prerequisite disappears.

- Root kind: `container`.
- Component/node kinds in current source: `button` (3), `set_state` (3), `container` (1), `text` (1), `value` (1).
- Current visible labels from authored roots (sample, not a render): `Local confirmation armed`, `Arming needs the prerequisite, a connection and X.`, `Arm local confirmation`, `Remove local prerequisite`, `Restore local prerequisite`.
- Addressable binding references (sample): `screen.armed`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- No route: standalone developer test screen, not part of any interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+39/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+14/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+26/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 42. The displayed Local confirmation armed string is unsafe as a state description: it remains affirmative even while Arm is disabled. The bound boolean is not visibly distinguished. At 800×480 and 640×172 the generic prerequisite sentence uses space without identifying the failing condition; at 360 it wraps and at 256×144 the Remove/Restore action is almost entirely hidden. The purpose is to observe automatic local disarming when any prerequisite disappears. Proposal 1: label · revise | status | Replace the status with a foreground label whose bindings.text explicitly reads screen.armed == true ? 'Local test · Armed' : 'Local test · Disarmed'. If warning emphasis is needed use separate mutually exclusive labels with literal tones and identical measured bounds. Keep it outside the scrolling body. | Label's tone is not bindable, and an enabled or disabled Arm action is not evidence of screen.armed. The original value primitive's fixed text is visibly misleading. Proposal 2: key_value · accept | prerequisite_hint | On 800×480 and 640×172 replace generic prose with compact inline Local, Link and X validity pairs bound to the existing sources. On small roots use the short failing-condition text instead, identifying missing or unknown reports separately. | Exposes which input prevented arming without requiring a new telemetry source. Proposal 3: stack · accept | arm | Place Arm and the currently visible prerequisite action in a small-gap row where both fit, otherwise stack vertically. Give each a discernible normal and disabled surface, inset the round group and preserve alternate visibility and IDs. | Uses wide space to expose both test events and improves touch recognition. Proposal 4: scroll_area · revise | remove_prerequisite | Use a labeled vertical fill viewport with gap small only if needed. Set fade:false with a verified scroll indicator, or reserve sufficient bottom padding to reveal the complete final button. Keep the state result fixed and avoid nested scrolling. | Scroll_area's default fade is a fixed 20 px bottom canvas, not conditional on overflow. On a 144-pixel screen it can obscure the final prerequisite action. Checks/uncertainties: Test the exact predicate screen.simulated_ready, connected machine.connection_state and machine.axes.X.validity known; do not replace uppercase X with another axis convention. | Verify each prerequisite dropping independently and together disarms an armed confirmation. Restoring readiness must not re-arm. Recheck the predicate in the arm activation guard during a state transition. | Use real bound source values for compact Local, Link and X validity facts, retaining the distinction between disconnected and unreported data. | Check focus passes safely between Remove and Restore after visibility changes. Test tactile, keyboard, joystick, rotary and button activation plus resize on all four geometries. | Confirm only screen-local state changes; no command or invented confirmation execution. | Initial armed state, value primitive rendering behavior, the full change-trigger lifecycle and actual replacement-focus behavior are not shown.

### Historical comparison or proposal — index.html
Source: [index.html](../../docs/ui-manual/_site/pages/change-triggers/index.html). Historic evidence; reconcile actual current revision before acting.

Reference Latch alarms and disarm confirmations with bounded state-only reactions. A binding changes what a control displays. on_change changes local authored state when a watched value changes. Declare it on the screen or a node: The latch stays true after telemetry clears. A separate explicit acknowledgement can clear it. A trigger fires on any result change , including true to false; its action condition decides whether to write. initial: true also evaluates the action on screen mount. Without it, mounting only records a baseline. Only screen/session set_state actions are permitted. Watch explicit state, machine or capability fields; no timers, navigation, plugins or machine commands. Use ?? to handle missing values. For disarming, watch every prerequisite and conservatively treat missing or stale telemetry as unavailable. In the source checkout, contracts/spec/change-triggers-v0.1.md defines ordering, Unknown values, limits and retirement. The loadable screen examples are examples/change-triggers/alarm-latching.yaml and examples/change-triggers/disarming.yaml ; neither performs a machine operation. These are repository paths, not files served by this manual. The visible screen settles triggers after ordinary actions and before rendering. Equal results do not fire. Nested writes run in later bounded waves. Hidden owners retire; restored covered screens catch up to the latest snapshot. Feedback loops quarantine that screen’s triggers with an actionable diagnostic; replace the screen after correcting the authored cycle. These are user-interface reactions, not machine safety interlocks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
