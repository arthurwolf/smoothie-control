# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `universal-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `583fcb64f237883656f6f1893bad53178a4729088770aec668ceedcdd70aeb03` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup > [Set G59.1 Z origin…] Zero G59.1
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

Outgoing authored navigation targets (sample): `coordinate-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [coordinate-g59-1.md](coordinate-g59-1.md), [laser-focus.md](laser-focus.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+594/−431).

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

Catalogue case 513. The 800×480 scope:all example clearly names G59.1 and shows disabled XY and Z choices while Active system reads No reading. Positions is as tall as a primary confirmation and visually stronger. The 360 circle shows both choices and Positions; the 256×144 and 640×172 show the lower Z choice crossing a scroll edge. The bar wastes height on a stacked active-system block. These frames do not establish why controls are disabled. The target is index 7 even when a different system is active; only scope:z adds the known-active-7 requirement. A radio picker, multiselect or slide control would alter the existing explicit confirmation semantics. Proposal 1: key_value · accept | n9 / Active system | Use a foreground, adequately sized inline Active system pair beside the explicit G59.1 target on wide and short roots; stack only where measured necessary. Preserve known integer 1–9 formatting and show Stale separately from No reading. Never substitute index 7 for missing telemetry. | Makes a mismatch visible before zeroing and recovers one line on 640 compared with the tall active-system block. Proposal 2: alert · revise | locked_work_offset / locked-work-offset | Keep the existing capability warning and author mutually exclusive compact reasons from verified guards: status absent, non-Idle or excluded job state, pending, missing mapping, and only in scope:z an unknown active system versus a known mismatch. Keep outcomes separate and correlated to this operation if the host supports them; never present acknowledgment as verified zero. Use closable:false and leave Positions independent. | Only pending is demonstrated for session.work_coordinate_delivery here. Timestamp positive is not by itself a freshness test. A blanket warning for missing active-frame data would falsely explain disabled scope:all commands. Proposal 3: stack · accept | origin_context / zero_choices / n13 | Extend the measured row stacks to compact roots: use equal grow:1 basis:0 for visible zero peers where complete captions fit, otherwise a column. On 640 place consequence and active pair inline and try XY and Z side by side. Reduce the oversized Positions row on 800 to a clearly separated navigation action. Retain stronger themed disabled borders. | Prioritizes the two actual decisions over the helper link and prevents a hidden lower action. Proposal 4: scroll_area · accept | zero_choices / Positions | Use one vertical overflow viewport beneath the measured confirmation context on constrained roots, with fixed Back/Home/Stop and an accessible trailing cue. Retain coordinate-g59-1.yaml for Positions. | Makes every allowed action and the inspection route reachable without squeezing the buttons. Checks/uncertainties: Check mapping of known integral indices 1–6 to G54–G59 and 7–9 to G59.1–G59.3. Exercise stale, absent, fractional and out-of-range values without substituting the target. | Exercise both scopes from Work system, G59.1 detail and laser Focus. Check pure lathe XZ plus Z, mixed XY plus Z, missing axes, custom names and null versus partial axis maps. | In machine-disabled traces require one authorized set_work_offset with index:7 and precisely the configured XY, Z or XZ array; none on focus, blocked input, Positions, Back or Stop. Preserve all excluded job states and pending lockout. | Inspect compact context height, warning, complete focused buttons and lower chords. Traverse with swipe, wheel, keyboard, encoder, buttons and joystick, returning to the same scope and position; re-review after context change. | No enabled, Z-only, populated, denied or stale render establishes actual geometry or delivery states beyond pending.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/zero-g59-1.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/zero-g59-1.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/zero-g59-1.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/zero-g59-1.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #zero-g59-1-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-1-0-0). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system a compact comparison strip: Now fully in view — Reported active system, G54 The critical distinction is between the system being zeroed, G59.1, and the reported active system, G54 in the pictured fixture. Put the reported label and value on one centered line where width permits, and tighten excessive vertical gaps so the comparison is visible sooner without shrinking the axis buttons. Give the narrow portrait layout taller, equally sized axis controls to use its stranded space. Keep the round layout and compact square layout intact. Preserve the warning, disabled states, scrolling, Back and Stop. The narrow portrait review label still needs a wording or wrapping review, and its missing title symbol cannot be added through presentation fields. Verify unpictured sizes, long reported values, observation refresh, combined-axis support and rail consistency across destinations. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #zero-g59-1-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-1-0-2). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system a compact comparison strip: Now fully in view — Reported active system, G54 The critical distinction is between the system being zeroed, G59.1, and the reported active system, G54 in the pictured fixture. Put the reported label and value on one centered line where width permits, and tighten excessive vertical gaps so the comparison is visible sooner without shrinking the axis buttons. Give the narrow portrait layout taller, equally sized axis controls to use its stranded space. Keep the round layout and compact square layout intact. Preserve the warning, disabled states, scrolling, Back and Stop. The narrow portrait review label still needs a wording or wrapping review, and its missing title symbol cannot be added through presentation fields. Verify unpictured sizes, long reported values, observation refresh, combined-axis support and rail consistency across destinations. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #zero-g59-1-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-1-0-6). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system a compact comparison strip: Layout changes · align, direction, gap, justify, padding The critical distinction is between the system being zeroed, G59.1, and the reported active system, G54 in the pictured fixture. Put the reported label and value on one centered line where width permits, and tighten excessive vertical gaps so the comparison is visible sooner without shrinking the axis buttons. Give the narrow portrait layout taller, equally sized axis controls to use its stranded space. Keep the round layout and compact square layout intact. Preserve the warning, disabled states, scrolling, Back and Stop. The narrow portrait review label still needs a wording or wrapping review, and its missing title symbol cannot be added through presentation fields. Verify unpictured sizes, long reported values, observation refresh, combined-axis support and rail consistency across destinations. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
