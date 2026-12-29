# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `prusa-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cd6483631139fc2392ee2c4565265680a8a089654b11bcafc6fa4a9e3097ef2f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [G59.2] G59.2
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.2] G59.2

Outgoing authored navigation targets (sample): `zero-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-2.md](zero-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+51/−68).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+479/−297).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 257. The G59.2 title identifies the inspected frame, while the visible Active system: No reading does not identify the current one. The 800×480 layout emphasizes disabled Select and the origin link before short X/Y/Z tiles. The 360 circle has a spare lower band and two-plus-one readings; the micro and bar present three small dash values. A real index-8 observation is required before any of those readings can claim this frame. Proposal 1: tag · accept | n7 | Check the resolved visibility/render of the outlined neutral tag. Make known-other explicit as G59.2 inactive and distinguish unknown or stale frame; on narrow variants combine with n6 instead of duplicating No reading. | Explains why work-axis observations may be unavailable without suggesting a selection has applied. Proposal 2: key_value · revise | n15 | Group configured axes under Work · G59.2. Use literal X/Y/Z key_value labels with mono:true and foreground values where measured; otherwise retain centered primitive text. Show values only with known integral active 8 and the original mapped work_axes validity/value/unit checks. Distinguish stale, missing and missing-unit readings; use one frame reason outside active-8 instead of three misleading sensor faults. | The repeated dash fallback currently collapses inactive-frame and sensor failures. key_value has a fixed literal caption, no centered value mode and an 80-character value limit. Proposal 3: stack · accept | Set G59.2 origin… | Move the work group above n8 and n10, equalizing visible cells in a rectangular row and retaining two-plus-one on the circle where necessary. Increase usable observation height on round and 800. Make n8's disabled boundary clear; keep n10 a distinct link. | Supports inspection before choosing either operation. Proposal 4: alert · accept | locked_work_offset | Extend local, nonclosable feedback to actual timestamp/readiness, excluded job, work-offset capability and pending-delivery conditions. Report supported denial and uncertainty; distinguish already active from blocked. Do not add an active-reading prerequisite absent from n8. | Makes the grey Select state understandable without changing permission semantics. Proposal 5: scroll_area · accept | Select G59.2 | Use one labeled vertical body viewport for genuine overflow, preserving fixed exits and avoiding nested scroll. | Allows complete warnings and longer values without shrinking the command hit area. Checks/uncertainties: Inspect n7's effective root and null behavior: known 7 or 9 should show G59.2 inactive; known 8 removes it; stale, absent, 0, 10 and fractions must not identify an active system. | Test XZ-only and hybrid profiles, remapped and missing records, zero, extreme signed values, precision and changing units. Ensure no inherited readings when switching away from 8. | Simulate every excluded job, timestamp loss, non-Idle, missing or denied authorization, already-active and pending. Only n8 may send set_work_offset index 8 without zero_axes; n10 remains an independent zero-g59-2.yaml push. | Check the three entry histories, compact and large bounds, circle chords, dark/light themes, encoder, two-button, joystick, arrows, swipe and wheel scrolling, full focus reveal and restoration through resize/recovery. | The render does not reveal why Select is disabled or why n7 is absent. No active-frame fixture, correlated outcome or physical panel behavior is shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/coordinate-g59-2.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/coordinate-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
