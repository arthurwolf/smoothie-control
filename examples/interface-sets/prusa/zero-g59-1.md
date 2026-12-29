# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `prusa-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `70eb08cf8732d8b909993d5bb0f89b9ed076932c378f4469d507882b74e8e343` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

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

Catalogue case 267. On Prusa's G59.1 confirmation, the 800×480 view gives XY and Z equal width but promotes Positions to a similarly tall strip. The 360 circle fits all choices and exits. At 256×144 the tall active-system block pushes Z to the scroll edge; at 640×172 its stacked No reading line leaves little height for the same choice. The frame named in the title is the target, not proof that it is currently active. Proposal 1: key_value · accept | Active system | Use inline foreground Active system and bound value on the 640 and 256 roots, retaining the existing known 1–9 mapping and explicitly marking stale data. Keep the fixed G59.1 target readable even with No reading. | Releases space for Z without conflating the reported frame with the target. Proposal 2: stack · accept | zero_choices | Use a stretched equal-peer row between the 640 rails and keep the 800 row. On circle or micro use a compact column when necessary to preserve every axis name. Let only visible actions contribute and give disabled commands visible borders. Reduce the visual weight of Positions on 800 while retaining a full usable target. | Makes axis choice easier than scanning tall disabled strips and avoids a second selection step. Proposal 3: alert · revise | locked_work_offset | Keep nonclosable titleless warning variants for missing snapshot, capability unavailable, non-Idle, excluded job and pending. Use a scope-z-only active-7 message when that gate fails. Use compact wrapped text where the extra alert padding would obscure a command, and associate any other result with verified request/target data. | The existing alert covers the timestamp-positive capability check. The z-only active-frame prerequisite is conditional and cannot explain all disabled commands; pending is the only evidenced work-coordinate delivery state. Proposal 4: empty_state · accept | zero_choices | When all final command visibility tests fail, show a small localized No eligible axes state in the command area and keep Positions and exits. | Distinguishes a hardware/profile mismatch from a disabled request. Proposal 5: scroll_area · accept | Positions | Use one labeled continuous vertical viewport for body overflow, with visible scroll affordance and external exits. Preserve the existing coordinate-g59-1.yaml push and returning scope. | Makes inspection accessible from clipped variants without altering the confirmation workflow. Proposal 6: label · additional | n6 | Use a short foreground consequence bound to scope: Zero G59.1 Z here or Zero chosen G59.1 axes here. Keep this before the independent commands, not as a tooltip. | Makes the effect clear in the limited height above the choices. Checks/uncertainties: Simulate work-offset 1–9, especially 6/7/8, null, fractional, invalid and stale. Only scope z gains the known-active-7 requirement. | Check direct Work system and G59.1 detail entry, pure-lathe XZ/Z, hybrid XY/Z, partial and remapped axes, no choices and a single command. Never bypass or auto-activate a confirmation. | Verify every excluded job state, Idle, timestamp, capability, authority and pending. Only explicit n10/n11/n12 may request set_work_offset index 7 with the original configured zero_axes; no direct selection, homing or jog. | Test touch, wheel, encoder, joystick, arrows and two-button offscreen reveal. Positions pushes coordinate-g59-1.yaml and Back restores the original scope, focus and scroll after resizing or recovery. | The pictured all-scope readiness failure cannot be diagnosed from No reading. No z-only, correlated result or hardware focus evidence is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/zero-g59-1.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/zero-g59-1.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/zero-g59-1.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/zero-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
