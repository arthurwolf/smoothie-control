# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `printer-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6ae72d6be7bd0931b6d2527ea8307ab999dbf644ab04433ad7961f7db9c281a7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [G59.2] G59.2
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.2] G59.2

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
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 239. The printer G59.2 page currently emphasizes a disabled Select and a full-width Set G59.2 origin… more than the X/Y/Z readouts. On 800×480 the three cards are bottom-aligned with dashes; on 360 the XY-plus-Z arrangement leaves room for better readings. On 256×144 and the 640×172 bar all actions fit in this unknown-state sample but full numeric strings and lock feedback are untested. Frame 8 is the inspected target, not a default active observation. Proposal 1: tag · accept | n7 | Use explicit null-safe known/index checks; show Not active for known frames other than 8. Consolidate the unknown message with n6 when the active value is absent; avoid two contradictory indicators. | Distinguishes an inactive target from missing telemetry. Proposal 2: key_value · revise | n6 | Use a bounded Active system pair with foreground value and a null-safe, known-integer 1–9 binding. Keep a compact centered primitive statement where the pair consumes more space. Distinguish stale and missing reports, and keep G59.2 fixed in the title and actions. | An inline key_value is useful only if its fixed muted caption and end-aligned value remain visually connected. It cannot set the label's contrast independently. Proposal 3: stack · accept | n14–n21 | Present configured work axes immediately below the frame context, centered in equal-width columns. On the circle use centered X/Y and a compact centered Z row. Reduce the two 800×480 action strips to proportionate targets, keeping distinct surfaces and order. | Uses the available space for readable measurements instead of oversized navigation. Proposal 4: label · revise | n15/n18/n21 | Use centered directly bound primitive text in each equal-width work-axis cell. Use a safe metric role where measured, preserving controller precision and unit. Only show values from configured work_axes while valid active index equals 8. Show per-axis Stale, No reading or Unit unavailable where applicable, and one frame-level unavailable explanation otherwise. | label has no explicit horizontal text alignment or wrapping control; this conflicts with the centered observation group when values grow. Proposal 5: alert · accept | locked_work_offset | Add compact persistent reasons for blocked readiness or delivery next to Select. Preserve the existing work-offset capability check; show pending or verified refusal separately from already-active state. | Clarifies safe next action even when the origin detour remains available. Checks/uncertainties: Inspect n7 under known 7/8/9, null validity, stale and invalid offsets, ensuring no duplicate unknown message and no apparent activation before telemetry confirms it. | Test primary-axis visibility with zero, fractional and long signed values, unavailable units and mappings on micro, bar, circle and landscape; ensure no truncated sign or unit. | Verify original machine/job readiness and authority gates, session pending lock and already-active suppression. Only explicit Select may issue set_work_offset index 8 without zero_axes. Set origin pushes zero-g59-2.yaml independently. | Traverse from work selection, inspection and Positions; check touch, rotary, keyboard, joystick and button focus restoration after detours, resize and controller replacement. | The valid numeric layouts, cause of the missing tag and selection-specific refusal or confirmation metadata are unseen. No fixed-row table or stat provides a better exact live-binding fit without additional data handling.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/coordinate-g59-2.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/coordinate-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
