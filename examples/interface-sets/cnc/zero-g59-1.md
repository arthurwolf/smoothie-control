# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `cnc-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `380b513e18237762ca3e772d7dba02a69b24c0eff12db9ba773cf04f3f333d8c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

Outgoing authored navigation targets (sample): `coordinate-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-1.md](coordinate-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−431).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 111. The 800×480 G59.1 page already uses a compact origin_context row and equal XY/Z controls, but the active-frame caption is weak and Positions is as tall as the write controls. Round has a good vertical order with a muted two-line consequence. At 256×144 and 640×172 the stacked Active system tile consumes a large fraction of the body, the Z row crosses the viewport edge and Positions is initially offscreen. The continuation cue suggests scroll, not necessarily unreachable content. There is no visible reason for the disabled requests in these captures. Proposal 1: key_value · revise | n8/n9 | Use inline Active system with tone:foreground and validated 1–9 mapping, explicit Stale/No reading. Keep a concise consequence such as Selected G59.1 axes become zero here. Use a wrapping primitive caption/value pair if the theme's caption contrast is inadequate. | Zero G59.1 here reads like an imperative command rather than the consequence of the selected subset. key_value has a muted caption by default. Proposal 2: stack · accept | zero_choices | Extend the stretched equal-growth row to the bar, keeping XY/XZ alternatives mutually filtered and Z independent. Retain columns where two labels cannot fit. Increase visible separation and disabled outlines; use remaining wide space for a compact status line rather than expanding Positions. | Makes both consequential choices visible earlier without a shared command dispatcher. Proposal 3: alert · revise | locked_work_offset | Bind a nonclosable titleless warning to the actual unmet gate, with equivalent compact text when necessary. Explain missing status, alarm, busy job, non-Idle, unavailable mapping and Z-only active-7 mismatch. Keep generic pending/not-sent/accepted/uncertain status separate and attribute it to G59.1 only when correlated. | The capability warning conflates controller support with host authorization; session.work_coordinate_delivery does not establish which frame or subset was requested. Proposal 4: menu_link · accept | n13 | Use normal Positions link with its position icon and activate→push coordinate-g59-1.yaml in roomy layouts; keep a labeled compact button where the triangle would clip. Place after the commands, with a smaller but usable target. | Separates inspection from mutation without burying the route in a menu. Proposal 5: empty_state · accept | zero_choices | When all final axis visibility tests fail, show a small reason specific to Z-only or missing eligible axes in place of the choices; keep Positions. | Explains configuration gaps without hiding available inspection. Proposal 6: scroll_area · revise | origin_context | Retain one existing vertical owner if sufficient; otherwise use labeled scroll_area sizing fill, fade false, natural-height controls and a clear engine cue. Keep frame context and exits fixed where practical. Ensure disabled choices remain readable by physical scrolling. | A new scroller is not automatically needed and the default fade is not a conditional indicator. Checks/uncertainties: Test both histories, scope all versus z, active indices 1/7/8, unknown and stale, XY-only, Z-only, lathe XZ and hybrid profiles. | Verify set_work_offset index 7 with exactly mapped XY, Z or XZ, all Idle/timestamp/job/capability/pending/permission safeguards and no replay on context change. | Check full Z and Positions reveal at 256 and 640 by swipe, wheel, keys, joystick, encoder and buttons; Positions pushes coordinate-g59-1.yaml without writing. | No enabled, scoped-Z, failure or scrolled state is rendered. Delivery correlation and downstream position readback remain unverified.

### Historical comparison or proposal — component-adoption-gallery.html #work-key_value
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#work-key_value). Historic evidence; reconcile actual current revision before acting.

Check the frame before setting zero: Earlier version. The screen source has changed since this capture. Putting the active system and its identifier on one line leaves the entire Positions control visible below the disabled origin actions. Matched browser captures. Checked action order, guard expressions and outgoing intent definitions against the source snapshot.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/zero-g59-1.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/zero-g59-1.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/zero-g59-1.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/zero-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
