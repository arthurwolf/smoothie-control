# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `universal-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `583f5461c1fc40ed9c5efcae7e48cc139aa6f935f47f579369946cdbf0865a5c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [G59.3] G59.3
- Machine dashboard > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G59.3] G59.3
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3

Outgoing authored navigation targets (sample): `zero-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-3.md](zero-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+96/−71).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+482/−300).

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

Catalogue case 471. G59.3 already centers its axis captions and values, unlike the neighboring G59.1 and G59.2 examples. Preserve that benefit. At 800×480 large command/link strips overshadow the readings, while 360, 256×144 and 640×172 show the same unexplained dashes. The absent n7 unknown-frame cue requires checking resolved visibility. Select is an immediate index-9 request; origin is navigation to a separate confirmation. No data series or fixed table is needed for three individually gated live work coordinates. Proposal 1: alert · revise | locked_work_offset / locked-work-offset / n8 | Use a nonclosable short warning for actual capability loss or uncertain/failed delivery, with independent compact state text for waiting, pending, excluded job, non-Idle or already active. Preserve the full n8 expression and distinguish an uncorrelated work-coordinate result from a specific G59.3 selection. Never infer that an unknown active frame itself blocks selection. | The current capability message is not proof of permission refusal, and pending or already active is not an alarm. Multiple small alerts would crowd the 144p body. Proposal 2: empty_state · revise | n14–n21 | Verify n7's null handling and parent visibility. Use exactly one passive message in the position region when the frame is invalid, stale, unknown or another known index. On 256 use a short wrapping line instead if required. Restore local axis fallbacks only when index 9 is valid. | Default empty_state growth and wide padding are excessive for the compact bottom band. It must not duplicate an existing unknown/inactive tag. Proposal 3: stack · accept | n14 / n17 / n20 | Keep centered X/Y/Z groups, with small label/value gaps and equal growth across rectangular roots; position them nearer n6 before the action strips. Retain the round two-plus-one layout and distribute spare vertical room to complete readings. Reflow only configured axes. | Keeps the frame and the evidence together without introducing table headers or a new editor. Proposal 4: label · revise | n15 / n18 / n21 | Retain centered primitive value text inside measured groups, with metric typography only where the actual signed value and unit fit. Keep mapped work_axes checks, replace dashes with explicit local states and reflow long values. Preserve full accessible G59.3 work-axis context. | The label component has no text_align or wrapping prop and a growing child; centering its parent does not guarantee centered metric text. Metric type also cannot fit every 83 px micro cell. Checks/uncertainties: Test indices 1–9, invalid 10, fractions and missing or stale reports. Verify no old-frame readings remain when the report changes, and zero is displayed correctly. | Check one literal index-9 selection without zero_axes, no activation while pending or already active, and zero-g59-3.yaml navigation without actuation. | Compare physical and touch traversal, full captions, mirrored text and enabled/disabled contrast on all roots; check return from Positions, recovery and changed controller context. | The active numerical layout and the cause of missing n7 are not demonstrated. No per-operation result identity is provided.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/coordinate-g59-3.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/coordinate-g59-3.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-3-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-3-0-5). Historic evidence; reconcile actual current revision before acting.

Compare the active system before committing: Now fully in view — Z work, Unknown Center the active coordinate system beneath the G59.3 title and align the zero-review action with Select so the operator can compare the current and requested systems immediately. Center axis labels and readings as paired instruments. On the narrow portrait display, give each axis a full-width row and enlarge the readings to use spare height. On the 144-pixel display, fit all three axes across one row to bring Z into view. Preserve the round display's two-column arrangement, the landscape action rails, disabled selection, confirmation and exits. Center the large interface's state independently of its job details. The unpictured short and large fallback layouts receive only alignment changes. Signed readings with units, unavailable explanations, focus reveal, conditional controls and unpictured sizes still need rendered verification. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-3-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-3-0-4). Historic evidence; reconcile actual current revision before acting.

Compare the active system before committing: Layout changes · basis, direction, gap, grow, justify, min height, padding, text align, text role, wrap Center the active coordinate system beneath the G59.3 title and align the zero-review action with Select so the operator can compare the current and requested systems immediately. Center axis labels and readings as paired instruments. On the narrow portrait display, give each axis a full-width row and enlarge the readings to use spare height. On the 144-pixel display, fit all three axes across one row to bring Z into view. Preserve the round display's two-column arrangement, the landscape action rails, disabled selection, confirmation and exits. Center the large interface's state independently of its job details. The unpictured short and large fallback layouts receive only alignment changes. Signed readings with units, unavailable explanations, focus reveal, conditional controls and unpictured sizes still need rendered verification. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-3-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-3-0-0). Historic evidence; reconcile actual current revision before acting.

Compare the active system before committing: Layout changes · text align Center the active coordinate system beneath the G59.3 title and align the zero-review action with Select so the operator can compare the current and requested systems immediately. Center axis labels and readings as paired instruments. On the narrow portrait display, give each axis a full-width row and enlarge the readings to use spare height. On the 144-pixel display, fit all three axes across one row to bring Z into view. Preserve the round display's two-column arrangement, the landscape action rails, disabled selection, confirmation and exits. Center the large interface's state independently of its job details. The unpictured short and large fallback layouts receive only alignment changes. Signed readings with units, unavailable explanations, focus reveal, conditional controls and unpictured sizes still need rendered verification. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-3-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-3-0-2). Historic evidence; reconcile actual current revision before acting.

Compare the active system before committing: Layout changes · text align Center the active coordinate system beneath the G59.3 title and align the zero-review action with Select so the operator can compare the current and requested systems immediately. Center axis labels and readings as paired instruments. On the narrow portrait display, give each axis a full-width row and enlarge the readings to use spare height. On the 144-pixel display, fit all three axes across one row to bring Z into view. Preserve the round display's two-column arrangement, the landscape action rails, disabled selection, confirmation and exits. Center the large interface's state independently of its job details. The unpictured short and large fallback layouts receive only alignment changes. Signed readings with units, unavailable explanations, focus reveal, conditional controls and unpictured sizes still need rendered verification. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
