# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `plotter-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6884ec09f88f6ae11f5ec89b371742afa9c969905a74b89b71369722db019157` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Prepare] Drawing preparation > [Drawing origin] Inspect work systems > [G59.1] G59.1
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [G59.1] G59.1
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1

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

Catalogue case 215. Plotter G59.1 shows Active system: No reading, disabled Select G59.1 and a prominent Set G59.1 origin… route. Three dash-only position tiles remain at 800×480, 256×144 and 640×172; the 360 circle uses XY plus Z with spare lower space. The source declares an inactive/unknown tag that is not visible in the supplied frames. Selection changes the work system; origin opens a separate confirmation. Neither readout should imply that G59.1 is already active. Proposal 1: tag · accept | n7 / n6 | Retain a noninteractive outlined status tag and resolve its visibility consistently from the same validated active-index expression as n6. Use explicit inactive versus unknown wording, with a compact equivalent on short panels; avoid duplicating No reading and Active system unknown in two full rows. Keep the actual reported frame distinct from the inspected G59.1. Investigate the missing tag in the shown unknown fixture. | Explains why positions are withheld without implying that G59.1 is active or disabled solely by missing telemetry. Proposal 2: key_value · revise | n14–n21 position cells | Use compact literal X/Y/Z pairs with mono:true only where exact signed values and units fit under a shared Work heading. For centered or longer values retain authored text with appropriate wrapping. Only display coordinates when machine.work_offset is known integral 7; resolve configured work_axes IDs, distinguish stale, missing value and missing unit. Replace inactive tiles with one frame-specific unavailable state. | key_value stacked alignment is start, and its value is limited to 80 characters with no exposed wrapping or metric-size prop. A full-label conversion may actually reduce numeric prominence. Proposal 3: stack · accept | n14–n21 / n8 / n10 | Move the configured work-axis group before the large action surfaces. Give valid primary axes equal basis-zero growing cells and small gaps; use two centered cells on XY-only plotters and add Z only when configuration establishes it. On round use the central chord with a second row only if necessary. Reduce oversized action height on 800×480, retain distinct Select and Set origin… treatments and full button labels. | Makes coordinate inspection the first decision and avoids implying an unsupported plotter axis. Compact variants may need a shorter label rather than a smaller value. Proposal 4: alert · revise | locked_work_offset / n8 | Keep the original n8 eligibility and add a concise readiness reason for timestamp, Idle/job, capability or pending restriction. Display already-active as ordinary state, not failure. Use a correlated result only when available; show generic pending separately from the observed frame. Keep n10 navigation independent. | A shared work_coordinate_delivery value cannot establish that an outcome belongs to this selection rather than an origin operation. Checks/uncertainties: Check G54–G59.3 conversion, active 7 versus other valid frames, malformed/null/stale reports and a pending selection without telemetry change. Investigate n7's null evaluation and selected-root visibility. | Test XY-only and XYZ equipment, aliases and large signed fractional work readings on the four sizes. No machine position fallback or unit conversion. | Confirm exactly one eligible set_work_offset index 7 without zero_axes. Set origin pushes zero-g59-1.yaml only. Check active-job exclusions, authorization, no replay and re-evaluation after session/epoch changes. | Return from both work-system menus and the Positions detour; inspect touch and physical focus, round chords and translated short labels. | No known-frame screenshot, definitive plotter axis configuration or per-request association is supplied. The absence of n7 cannot be diagnosed conclusively from pixels.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/coordinate-g59-1.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/coordinate-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
