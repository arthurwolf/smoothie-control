# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `universal-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `de9e6c526cd64b56f74a3cd7f0060a0461d5f3276e92ee0f9b2a59e581243a33` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [G59.1] G59.1
- Machine dashboard > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G59.1] G59.1
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1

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
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 469. The 800×480 view gives two large action strips precedence over three dashed X/Y/Z cards. The 360 view has a useful 2+1 reading layout; 256×144 and 640×172 have little space for an added warning. All show Active system: No reading, but the source's n7 unknown-frame text/tag is not visible. That inconsistency must be traced rather than assumed solved. Selecting index 7 is a command; Set G59.1 origin… is only a push. A table or definition_list would require a separately maintained cell array and a fixed-format stat could lose precision. Proposal 1: alert · revise | locked_work_offset / locked-work-offset / n8 | Keep the original n8 capability, positive timestamp, Idle, job exclusions, pending and known-active exclusion. Present a short actual blocker and a separate persistent general or correlated delivery line. Use nonclosable alerts for actual failure/uncertainty or capability restriction when room permits, compact text otherwise. Do not infer authorization refusal. | Pending is not a capability failure, and work_coordinate_delivery may belong to another coordinate action. The shown no-reading state alone does not explain disabled selection. Multiple 36 px alerts are unsuitable at 144p. Proposal 2: empty_state · revise | n14–n21 | First resolve n7's absent render, including null-safe frame validation. In the position region alone show either a compact passive state for unknown/stale frame or G59.1 inactive for a confirmed different index. On compact roots use the existing short status text if it fits better. Restore axis pairs only for valid index 7; missing individual observations stay local. | The fallback must not duplicate n7 or consume the entire body; empty_state's default wide padding and growth can push actions away on micro. Proposal 3: stack · accept | n14 / n17 / n20 | Group visible work readings above the controls on the roomy and bar roots; use equal growing columns, with the round 2+1 wrap when needed. Reduce excess height of the landscape action strips, not their hit minima; retain the fixed exits. | Positions become the first useful content when returning from Zero G59.1. Proposal 4: key_value · accept | n15 / n18 / n21 | Use stacked mono pairs labeled X, Y, Z with full frame-specific accessible context, each bound to its mapped work_axes observation only under verified index 7. Distinguish stale and No reading; omit only confirmed absent axes. Reflow rather than ellipsize signs or units. | Preserves exact telemetry and identifies a missing axis independently of frame availability. Checks/uncertainties: Test selection from known G54/G59.2, invalid, unknown and stale offsets; valid index 7 excludes another selection. Exercise timestamp, all job restrictions, capability, host denial, pending, acknowledged and uncertain outcomes. | Check exactly one index-7 set_work_offset without zero_axes on Select; n10 pushes zero-g59-1.yaml only. Check all three incoming histories and Positions/Back loops. | Compare mapped X/Z, XYZ, signed zero, negatives, large values and missing units. Verify focus and scroll on touch, keyboard, encoder, joystick and two buttons, and no replay after recovery. | The reason n7 and the lock warning are absent, the actual active-frame rendering and target-specific delivery correlation are unknown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/coordinate-g59-1.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/coordinate-g59-1.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-1-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-1-0-5). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system the visual anchor: Now fully in view — Z work, Unknown Center the live system beneath G59.1 so operators can compare the requested and active systems before selecting or reviewing zero. Center the review action to match Select on spacious displays. On 256 × 144, fit all three work readings across one row instead of hiding Z below the fold. On the narrow portrait display, give each axis a full-width row and enlarge the readings, using otherwise empty vertical space. Keep the round layout's wrapping and both landscape action rails. Center Idle in the large layout and place progress beside its value. Preserve disabled states, confirmation, scrolling, Back and Stop. Unpictured roots are assessed from their outlines only. Verify populated signed readings and units, conditional explanations, unavailable states, focus reveal, and rail continuity with companion frames. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum. The supplied images do not establish live position refresh or zeroing capabilities.

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-1-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-1-0-4). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system the visual anchor: Layout changes · basis, direction, gap, grow, justify, min height, padding, text align, text role, wrap Center the live system beneath G59.1 so operators can compare the requested and active systems before selecting or reviewing zero. Center the review action to match Select on spacious displays. On 256 × 144, fit all three work readings across one row instead of hiding Z below the fold. On the narrow portrait display, give each axis a full-width row and enlarge the readings, using otherwise empty vertical space. Keep the round layout's wrapping and both landscape action rails. Center Idle in the large layout and place progress beside its value. Preserve disabled states, confirmation, scrolling, Back and Stop. Unpictured roots are assessed from their outlines only. Verify populated signed readings and units, conditional explanations, unavailable states, focus reveal, and rail continuity with companion frames. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum. The supplied images do not establish live position refresh or zeroing capabilities.

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-1-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-1-0-0). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system the visual anchor: Layout changes · text align Center the live system beneath G59.1 so operators can compare the requested and active systems before selecting or reviewing zero. Center the review action to match Select on spacious displays. On 256 × 144, fit all three work readings across one row instead of hiding Z below the fold. On the narrow portrait display, give each axis a full-width row and enlarge the readings, using otherwise empty vertical space. Keep the round layout's wrapping and both landscape action rails. Center Idle in the large layout and place progress beside its value. Preserve disabled states, confirmation, scrolling, Back and Stop. Unpictured roots are assessed from their outlines only. Verify populated signed readings and units, conditional explanations, unavailable states, focus reveal, and rail continuity with companion frames. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum. The supplied images do not establish live position refresh or zeroing capabilities.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
