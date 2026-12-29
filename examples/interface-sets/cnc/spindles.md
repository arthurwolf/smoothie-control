# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `cnc-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c23462bfc81c7cbef70aff758100ded6bda3c1a4ecad5f40ce9215c1ca3247dd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `back` (7), `empty_state` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

Outgoing authored navigation targets (sample): `shared/machine-v1/common/spindle.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1189/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+19/−19).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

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

Catalogue case 98. No spindles available is correctly centered at 800×480, on the 360 circle, at 256×144 and between the rails at 640×172. The empty result is not evidence of defective use of space or of an actual spindle-free controller. The important unshown task is selecting the right spindle from machine.devices.spindle and arriving at the same spindle_slot, especially when the array is reordered. This page is reached through Installed peripherals, which may already distinguish singular and plural cases. Proposal 1: scroll_area · revise | spindle_open | Use a labeled vertical scroll_area with sizing fill, fade false and natural-height repeated buttons, max 16. Keep device_list_status as an exclusive growing sibling. Preserve the original $index push only for verified array-to-slot correspondence, display a specific mapping problem otherwise, and require downstream validation before any write. Keep complete distinguishing labels accessible. | The viewport is suitable, but preserving $index alone cannot guarantee downstream identity. The existing empty test does not distinguish an inconsistent populated array with a false profile from a truly empty ready configuration. Proposal 2: panel · revise | Spindles populated body | Use one ordinary stretch column or a natural-height wrapping row stack inside the viewport. Compare two equal columns on 800 only with measured name minima; use one column for round and micro. Investigate the originating singular branch before any bypass. If there is one verified safe destination with no necessary status, push the identical device argument directly from that caller; retain direct entry and all error states. | panel defaults to grow 1, basis 0 and clip; an extra filling panel inside a scrolling column risks losing content height. The parent route and its single-device policy are not supplied in full. Proposal 3: label · additional | spindle_open identity fallback | Where a mapped label is blank or duplicated, expose a verified unique output identifier in the row or adjacent passive label; use a warning and no ambiguous activation if identity cannot be resolved. | Prevents selection by array position or an indistinguishable name. Checks/uncertainties: Use synthetic loading, error, unavailable, ready-empty, one, two and 16-device fixtures, with profile mismatch and removed slots. | Traverse to the last device by touch, wheel, keyboard, joystick, encoder and two buttons. Select it, return and resize while preserving identity and scroll. | Confirm selection, shortcut and focus cause no spindle requests and one Back returns to the correct caller. | Populated row geometry, unique identity fields and the upstream singular route need evidence. listbox and data_table require literal item/row definitions and are not substitutes for this dynamic repeat.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/spindles.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
