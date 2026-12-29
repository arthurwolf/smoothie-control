# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `printer-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `87bbf5e17ac76d1c831b1181bf9a1ebfea31539b756a20c67ee9db76789cb5c0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [G59.1] G59.1
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.1] G59.1

Outgoing authored navigation targets (sample): `zero-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-1.md](zero-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+49/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+477/−295).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 238. Printer G59.1 shows Active system: No reading, a muted Select G59.1 and an active-looking origin navigation strip. At 800×480 the two actions dominate three small dash-only position cells. At 360 XY and Z are grouped above unused space; 256×144 and 640×172 show all three cells but leave little room for signed values. The inactive tag declared in source is absent from the unknown render. The review must distinguish inspecting a frame from selecting it and zeroing axes. Proposal 1: tag · accept | n7 | Resolve visibility against explicit known-integer validity, using a small outlined Not active tag for another valid frame and Active unknown only when not already stated by the active pair. Preserve n7 text fallback on micro roots. | Explains why G59.1 coordinates cannot be inspected without repeating No reading. Proposal 2: key_value · revise | n6 | Use a bounded inline Active system pair near the heading with a foreground value and the original 1–9 conversion. Retain the centered primitive statement where it measures better. Explicitly distinguish stale from missing evidence; never derive active state from the destination index. | key_value's inline space_between and muted caption can make the current centered active-system statement less legible if stretched across the entire body. Proposal 3: stack · accept | n14–n21 | Move work readings before Select and Set origin. Use equal growing X/Y/Z columns on rectangles and two-plus-one centered rows on the circle, reclaiming space from oversized actions. Reflow long values rather than truncating signs or units. | Prioritizes inspection and preserves full action names. Proposal 4: label · revise | n15/n18/n21 | Use the existing directly bound text nodes with centered safe metric typography for configured axes, maintaining exact signed digits and unit. Require known integral work offset 7, mapped work_axes, known non-null observations and nonempty units. Use compact local Stale, No reading or Unit unavailable strings; replace inactive cells with one meaningful frame explanation. | label does not provide text_align or wrap props and its internal growing text can lose the desired centered appearance or clip larger values. Proposal 5: alert · accept | locked_work_offset | Explain the applicable capability, machine/job and pending condition near n8; keep confirmed delivery failures distinct from observed active system. Preserve n10's push and prevent duplicate pending requests. | Clarifies unavailable Select without implying origin is already being written. Checks/uncertainties: Exercise active 7, adjacent 6/8/9, missing validity, stale, fractional and malformed offset values; inspect the actual n7 condition and root selection. | Test XYZ and missing/remapped axes, zero, long negatives, fractional readings, mixed validity and translated warning expansion on all four panels. Verify no machine-frame substitution. | Confirm n8 retains Idle, timestamp, job exclusions, capability, pending and not-already-active gates. A permitted Select sends index 7 without zero_axes; n10 only pushes zero-g59-1.yaml. | Check all three documented entry histories, keyboard/encoder/button and touch focus, return from Positions and origin, and re-evaluation after recovery without automatic replay. | No valid-frame rendering or correlated delivery metadata is shown. The session work-coordinate channel may represent a different selection or zero operation; present only verified outcomes as specific to G59.1.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/coordinate-g59-1.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/coordinate-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
