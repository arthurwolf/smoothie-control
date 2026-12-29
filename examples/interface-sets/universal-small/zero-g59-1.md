# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `universal-small-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3c49421169ece0c9770579f3466fc98d916a45ea4ee3244d957090c45da5d514` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (36), `container` (30), `text` (24), `machine_request` (18), `set_work_offset` (18), `navigate` (12), `back` (6), `icon` (5), `alert` (2), `key_value` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [Set G59.1 origin…] Zero G59.1
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup > [Set G59.1 Z origin…] Zero G59.1
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

Outgoing authored navigation targets (sample): `coordinate-g59-1.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-g59-1.md](coordinate-g59-1.md), [laser-focus.md](laser-focus.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2226/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+25/−16).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+12/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+511/−377).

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

Catalogue case 462. The 800×480 G59.1 confirmation already uses key_value, but its label and No reading span nearly the whole width and the latter is accent, not foreground. The circle fits the two disabled commands and Positions, though the consequence wraps at here. At 256×144 the second command intersects the viewport edge; at 640×172 Positions lies below it. Those cues suggest scrolling, not proof of permanent clipping. Scope z is different from the illustrated scope all. Keeping separate literal commands is preferable to a stateful axis picker or a second confirmation overlay. Proposal 1: key_value · accept | n9 | Use the existing foreground Active system key_value with a measured, centered width at 800 and inline layout on 640 and 256. Preserve known integer 1–9 mapping, show Stale separately from No reading and keep G59.1 target text visible even when active differs. | Makes the frame comparison faster and recovers a line on short screens versus stacked passive tiles. Proposal 2: alert · revise | locked_work_offset | Keep a nonclosable warning for a positive timestamp and missing/false work_offset capability with wording such as Zero unavailable. Use mutually exclusive concise readiness text for status, alarm, excluded job and non-Idle state, plus G59.1 must be active only for scope z. Distinguish no eligible mapped axes from a disabled eligible command, and retain the original dispatch gates. | The supplied locked_work_offset warning names permission even though its predicate checks controller capability. Other blockers are not represented by that predicate, and the compact variant uses a separate text node. Proposal 3: label · revise | n6 | Use a separate persistent coordinate-request result with pending, accepted, not sent and unconfirmed branches; associate it with this zero only when correlation is demonstrated. Place a concise Check coordinates next action near Positions for uncertain or accepted results. Keep the precise consequence in wrapping foreground text rather than relying on a label's default layout. | The available session.work_coordinate_delivery has no target or action identifier in the excerpt. An inherited accepted selection could otherwise read as successful G59.1 zeroing. Proposal 4: stack · accept | n10 | On the 640 bar trial an equal-growing row for the visible zero actions with a clear gap, over a shorter but usable Positions link. Retain the round single-column treatment, and omit hidden command space in Z-only and lathe variants. Keep full G59.1 and axis captions, with stronger disabled boundaries. | May reveal Positions without scrolling on the bar; abandon the row if either scope caption clips. Proposal 5: scroll_area · accept | n13 | Use one labeled vertical body when the reviewed content exceeds available height; retain the frame context and navigation outside where possible. Reveal complete focused actions rather than leaving Z behind the scroll affordance. | Keeps Positions reachable without compressing consequential controls. Checks/uncertainties: Test both scopes, known indices 6/7/8, other standard frames, invalid and stale reports, remapped XYZ, pure lathe XZ and hybrid profiles. Scope z requires known index 7 and a mapped Z. | Verify one authorized index-7 set_work_offset with exactly the relevant mapped XY, Z or XZ list; pending, missing ID and excluded job cases produce none. | At 256 and 640 traverse to Positions by swipe, wheel, rotary, joystick and buttons. Confirm the coordinate-g59-1.yaml push, focus restoration and no zero on return, resize or recovery. | The original key_value tone differs from the draft description. Enabled layouts, scroll ownership and delivery correlation are not evidenced.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/zero-g59-1.yaml 4 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/zero-g59-1.yaml 6 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/zero-g59-1.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/zero-g59-1.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/zero-g59-1.yaml 2 53.6 x 3.8

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
