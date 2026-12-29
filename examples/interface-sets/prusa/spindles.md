# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `prusa-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `88853db4df7001397232c1ea01b6eeed7058097205aee213de9f014a1b2fb4e2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `back` (7), `empty_state` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [More controls] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

Outgoing authored navigation targets (sample): `shared/machine-v1/common/spindle-alt.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1189/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+19/−19).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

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

Catalogue case 265. No spindles available is already centered at 800×480, 360 round, 256×144 and between the 640×172 rails. The compact and wide titles remain identifiable. The Prusa route is Home → More controls → Installed peripherals, so a zero-device preview is plausible but not proof of a machine limitation. The repeated spindle_open is a bound navigation button, not a selector that changes an active spindle or a control that starts it. Proposal 1: scroll_area · accept | spindle_open | Use one vertical fill viewport for visible repeated spindle buttons, with a scrollbar or trailing cue and the existing external navigation. Leave the centered empty_state outside the scrolling content. Preserve each push to spindle-alt.yaml with device:$index. | Provides uninterrupted access to all 16 possible devices without sacrificing target size. Proposal 2: stack · revise | Spindles | Use a stretched, small-gap column of nonshrinking bound buttons by default. Trial a wide wrapping row only with measured minimum widths and preserved item order, including an odd final entry. Keep the circle in its safe central band. Inspect both actual navigation endpoints before changing symbols or bypassing one eligible entry at the caller; retain ordinary direct entry otherwise. | A simple wrapping stack cannot guarantee two equal peers for arbitrary dynamic labels and an odd final item. The caller and destination are not supplied to establish singleton bypass safety. Checks/uncertainties: Simulate loading, failed, unavailable and ready configurations with empty, one, several and 16 records, including a false spindle profile with records. Verify the existing combined membership predicate and no stale selectable row. | Test long common prefixes and duplicate names, translated labels and controls at the limits of both circle chords. Confirm distinguishable complete captions and usable height, including the final item under the scroll cue. | Traverse via touch swipe, mouse wheel, keys, rotary, joystick and two buttons. Verify exactly one push to shared/machine-v1/common/spindle-alt.yaml with the original device:$index, no command, and a matching current device after reorder or removal. | Inspect singleton navigation, direct entry, cycles and one Back to Installed peripherals; retain selection and scroll through resize. Keep Stop independent. | There is no populated example, stable-key restoration contract or evidence that spindle-alt resolves remapped devices safely. A listbox's fixed items and a knob's numeric state do not meet this chooser's requirements.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/spindles.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
