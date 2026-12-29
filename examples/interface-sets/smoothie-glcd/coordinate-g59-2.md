# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `smoothie-glcd-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fc228e77570cef20e68e3544ecc0c4ef1495bf8f304d065bbe641eb1bb9f4642` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [G59.2] G59.2
- Watch > [Menu] Main menu > [Probe] Probe and reference > [Inspect work systems] Inspect work systems > [G59.2] G59.2
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2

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

Catalogue case 272. The GLCD G59.2 view has a strong centered frame title but a single Active system: No reading line, then dominant Select and Set origin actions above the position group. At 800×480 horizontal space could put the actions side by side. The 360 circle has room to enlarge its X/Y then Z reading block; 256×144 and 640×172 require careful fitting of meaningful values rather than the pictured dashes. This is both inspection and guarded selection. Proposal 1: key_value · accept | n6 | Use Active system with the existing validated conversion to G54–G59.3, foreground mono value and inline layout where it fits. Explicitly handle stale and missing reports. Keep G59.2 as the inspected heading. | Distinguishes the actual frame from the destination more clearly than one undifferentiated sentence. Proposal 2: tag · accept | n7 | Use a null-safe known-frame test; show a small outlined G59.2 inactive tag only for a valid non-8 frame, with unknown represented explicitly in the active pair. Preserve the text-only compact equivalent. | Avoids redundant unknown messages but makes a genuine mismatch conspicuous. Proposal 3: label · revise | n14–n21 | Use one Work · G59.2 context, short axis letters and measured foreground text, retaining centered primitive nodes where necessary. Keep exact signed value-plus-unit from mapped work_axes only for known integral active 8 and known non-null readings with nonempty units. Use local stale/missing/unit labels for mapped axes; use a single frame-level fallback otherwise. | Metric label text can exceed the narrow cells; the generic label has no inner text alignment or wrapping control. Inactive, stale frame and individual axis failures require separate handling. Proposal 4: stack · accept | Select G59.2 / Set G59.2 origin… | Place the axis group immediately after frame context. Use a stretch row with equal growing, separately styled actions on the two wide layouts and a column with small gap on the round and micro layouts. Grow the round reading group rather than adding a bottom gap. | The positions detour from Zero G59.2 now leads with the information sought, not a large actionable strip. Proposal 5: alert · accept | locked_work_offset | Keep capability warning conditional on a reported snapshot. Bind a nonclosable selection-local reason for job lock, pending and supported negative outcomes, with compact wrapped text on 144p. Do not derive a permission denial solely from unknown frame. | Separates a blocked selection from an inactive but selectable frame. Proposal 6: scroll_area · additional | n8/n10 and observation group | Use a labeled vertical fill viewport only when the context, full readings and buttons exceed the available body. Keep surrounding title and exits fixed and avoid a second nested viewport. | Retains usable button minima and full-text reading for long values or blockers. Checks/uncertainties: Exercise frames 7, 8, 9, missing, stale, invalid and fractional; ensure the inactive tag is hidden when active and does not repeat an unknown pair. | Check XZ lathe, XYZ, remappings, signed extremes, zero and unit changes. Compare readable primary axes at 256, 360 round, 640 and 800 with translations, physical hints and mirrored text. | Preserve Idle, positive timestamp, seven job exclusions, capability, host authorization, pending and not-already-8 checks. Verify exactly one explicit set_work_offset index 8 without zero_axes and no request when entering zero-g59-2.yaml. | Traverse from Prepare, Probe and Positions via touch, wheel, keyboard, encoder, joystick and two buttons. Check return, resize and loss/recovery without command replay. | Only the missing-frame simulation is visible. No actual index-8 telemetry or verified per-target delivery and focus trace is available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/coordinate-g59-2.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/coordinate-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
