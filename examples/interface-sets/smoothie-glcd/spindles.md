# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `smoothie-glcd-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4784c18f66aec39dadacf6e6fef71dbb52f0ca44eacbe9c2708e0a106faaa6fd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `back` (7), `empty_state` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [More controls] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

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

Catalogue case 282. The GLCD Spindles page has a centered No spindles available result at 800×480, 360 round and 256×144. The 640×172 bar preserves a left rotated title and right exit rail. The pictured state is appropriate for the chooser and does not justify a spindle speed indicator or activation control. The actual task begins only with a profile-enabled nonempty machine.devices.spindle collection; the source permits 16 entries and passes an index to the detail route. Proposal 1: scroll_area · accept | spindle_open | Wrap only populated repeated buttons in one labeled vertical fill viewport with continuous scroll and visible overflow affordance; reserve shell controls and title. Use full configured labels or readable wrapped alternatives, retaining the item-to-index relationship and guarding against device changes on return. | Makes all 16 potential entries reachable without premature truncation, and avoids implying control of an unseen device. Proposal 2: stack · revise | spindle_open | Use a measured small-gap stretched column with complete bound labels as the baseline. Compare two equal-width wrapping peers on a roomy rectangular variant only when both distinguishing labels and key gutters fit. Center short groups only when they fit and start overflow at the first entry. Validate a safe single-entry caller-side bypass with the exact index and original Back behavior before adopting it. | A wrapping stack cannot infer whether arbitrary device names fit or guarantee stable columns after a live reorder. Singleton bypass must be decided at the Installed peripherals caller, not by automatically activating a newly visible row. Checks/uncertainties: Simulate unavailable, loading, error and ready states; profile false with records; 0, 1, several and 16 devices. Confirm the current empty predicate remains the complement of final visible membership. | Test long near-identical names, untranslated suffixes and duplicate labels. Check case where a focused spindle is removed or its index changes; re-resolve the intended device or require reselection. | At 256 and 800, on the actual round chords and between bar rails, use swipe, wheel, arrows, encoder, joystick and two-button traversal to the last item. Activate and return after resizing with scroll and valid identity restored. | Verify the exact push to shared/machine-v1/common/spindle-alt.yaml with device:$index. Direct entry, configuration switches and Back must not activate hardware. Reject a static listbox, menu_link or editable knob as a substitute for live navigation. | No populated chooser, spindle identity contract, supported units, route-consumer inventory or verified focus restoration is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/spindles.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
