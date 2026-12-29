# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `printer-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `da02faa30fe0a2e3e038483ef2d7d9c53f8be88e6efb47b747265ee696e1a72a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [G59.3] G59.3
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.3] G59.3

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
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 240. Printer G59.3 already uses centered axis captions and values, unlike the adjacent .1 and .2 source examples. Retain that visual distinction while clarifying the current three dashes. On 800×480 most space belongs to two action strips; on 360 the XY-plus-Z group leaves unused height. At 256×144 and 640×172 the entire unknown-state layout fits but signed positions and additional feedback could exceed narrow cells. Active system remains unreported and the expected inactive tag is not visible. Proposal 1: label · revise | n15/n18/n21 | Retain authored text_align:center on the caption/value nodes. Use the largest measured safe foreground role per root and preserve the precise work_axes value and actual unit only under known integral active index 9 plus valid mapped observation checks. Provide Stale, No reading and Unit unavailable locally, and a single frame-level explanation when G59.3 is inactive or unknown. | The label template does not expose text_align or wrap and will not necessarily preserve the existing centered text. Fixed metric type can exceed the micro cells. Proposal 2: stack · accept | n14–n21 | Group the configured axes above the actions in equal growing columns on rectangles; retain the centered two-plus-one circle arrangement with more height for actual readings. Preserve adequate spacing between command and origin route. | Makes inspection faster without changing the selection workflow. Proposal 3: key_value · revise | n6 | Trial a bounded inline Active system pair with tone:foreground and the validated known-integer 1–9 mapping. Keep the existing centered text if it gives better contrast or compact fit. Add explicit stale/missing branches and never substitute G59.3 for missing telemetry. | The current centered active-frame statement already groups label and value; an unconstrained inline key_value would push them apart and mute the label. Proposal 4: tag · accept | n7 | Use null-safe inactive logic and a small outlined Not active indication for a known different frame; avoid duplicating the missing-value text in n6. | Makes the absence of work readings understandable without a second status sentence. Proposal 5: alert · accept | locked_work_offset | Add nonclosable local pending and blocked-reason messages, distinguishing actual capability, machine/job state and observed completion. Do not alter n10's navigation. | Makes gray Select understandable without conflating it with the origin operation. Checks/uncertainties: Check 9 versus 8, invalid 10, zero, fractions, stale and absent frame data. Resolve n7 visibility using null-safe expressions; preserve an inactive indication without duplicating n6. | Test configured XYZ and partial/remapped setups with zero, large negative and fractional work readings. Keep all supported primary axes together before actions; ensure no machine-position substitution. | Simulate original Idle, timestamp, excluded job states, capability, host authorization, pending and not-active guards. An eligible Select issues one set_work_offset index 9 without zero_axes; n10 only pushes zero-g59-3.yaml. | Check physical and touch activation, warning insertion, compact overflow, Back from all three entry paths, resize and changed session/epoch recovery without replay. | Only the unknown-frame state is pictured. Actual numeric fit, native focus behavior, missing-tag cause and correlation between the shared delivery field and a particular selection remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/coordinate-g59-3.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/coordinate-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
