# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `printer-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9375a15845052d778b2e926341337f9ca749328227ee14dc6dd3d4fef92becd1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

Outgoing authored navigation targets (sample): `coordinate-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-2.md](coordinate-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−428).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 253. The 800×480 G59.2 view has an effective two-button confirmation row, a small Active system fact and an oversized Positions link. On the 360 circle the consequence wraps but both commands and Positions remain visible. At 256×144 the second command falls at the scroll edge; at 640×172 the stacked passive reading consumes more height than a command and Positions is outside the first view. These are layout priorities, not grounds for changing the origin contract. Proposal 1: key_value · accept | Active system | Replace the tall compact n8/n9 pair with one inline foreground pair, using the existing known-integer mapping, explicit stale and No reading branches. Keep G59.2 prominent in the heading. | Returns vertical room to Z while retaining the active/target distinction. Proposal 2: stack · accept | zero_choices | On the bar use the width between the rails for equal-width XY and Z peers, substituting XZ only under the existing pure-lathe predicate. Keep full-width stacked commands at 256 and on the circle. Reduce the Positions helper height on 800 and leave a clear gap and themed disabled outlines. | Prioritizes the consequential choices over their helper without hiding them in a menu. Proposal 3: alert · revise | locked_work_offset | Use small titleless nonclosable alert variants for supported global blockers, preserving timestamp-positive capability visibility, explicit waiting and pending states. Show Active G59.2 required only for scope z when the known-8 check fails. Preserve primitive compact warning text where the alert cannot fit, and report negative outcomes only when correlated. | A generic session pending flag does not identify the target of an accepted or refused operation. A single alert must not attribute the z-only restriction to every action. Proposal 4: empty_state · accept | zero_choices | Show a small, title-only No eligible axes state only when none of n10–n12 qualifies after scope and profile filtering. | Explains a genuinely absent function without masking a disabled one. Proposal 5: scroll_area · accept | Positions | Give the body a single labeled vertical fill viewport with a trailing affordance and fixed exits, replacing equivalent scrolling if already present. | Supports long reasons and offscreen Positions without paging. Proposal 6: label · additional | n6 | Use a short foreground scope-sensitive consequence, Zero G59.2 Z here or Zero chosen G59.2 axes here, without adding a procedure or changing the request. | Retains the affected frame and location while reducing the compact passive block. Checks/uncertainties: Use both supplied entry paths with all and z. Validate 1–9 mapping, particularly 7/8/9, fractional, missing and stale values; all must not gain an active-8 requirement. | Simulate mapped and remapped axes, pure-lathe XZ, hybrid XY, absent axes and one visible choice. Check that unavailable capability does not cause the empty-state branch. | Verify a single explicit set_work_offset index 8 with exactly configured XY, Z or XZ. Preserve positive timestamp, Idle, capability, authorization, pending and all seven job exclusions. No automatic retry after uncertain delivery or context change. | Check usable hit areas and complete labels with translations and physical hints, offscreen focus via touch, keyboard, wheel, rotary, joystick and two buttons, coordinate-g59-2.yaml push and restored scope/scroll on Back. | No active index-8 example, populated eligibility state, host outcome contract or end-of-scroll capture is provided.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/zero-g59-2.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/zero-g59-2.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/zero-g59-2.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/zero-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
