# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `laser-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ae897e5b4d892be0a1a6ab38131b01b2c1a95b7340d6510f9e7c17a239558bb0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [G59.3] G59.3
- Laser workflow > [Prepare] Laser preparation > [Focus] Focus setup > [Set G59.3 Z origin…] Zero G59.3 > [Positions] G59.3
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.3] G59.3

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

Catalogue case 118. This G59.3 variant already centers the three passive position captions and values, unlike the neighboring extended-frame pages. Preserve that visual advantage. At 800×480 the oversized Select and origin route precede a row of dashes; 360 round uses X/Y then Z and leaves spare height. At 256×144 and 640×172 all three placeholders fit, which does not prove that signed positions and units fit. Active system: No reading and disabled Select do not establish that G59.3 is inactive. Proposal 1: label · revise | n14–n21 | Retain centered text nodes for captions and exact signed values, shortening captions to X/Y/Z beneath a verified Work heading. Use measured roles per size. Require known integral active index 9 and mapped known non-null work_axes with units; show Stale, No reading or Unit unavailable locally. Use one short frame-status alternative to the whole group when index 9 is not established. | label does not support text_align and its row fills with a growing text child. A metric label is not a safe replacement for these intentionally centered numeric pairs on narrow roots. Proposal 2: stack · accept | n6–n21 | Group configured axis caption/value pairs with centered columns and equal growth. Put work positions immediately below active-system context before the two actions. On 360 put X/Y over Z if necessary; on 256 allow a second measured row instead of clipping a sign or unit. Keep contrasting disabled Select and fixed exits. | Inspection becomes the first useful content while allocations stay stable as digits change. Proposal 3: tag · accept | n7 | Use a null-safe known-integral predicate to show G59.3 inactive for a known different frame. Keep n6 as the sole missing-frame explanation where a second unknown tag would repeat it; use compact equivalent text where necessary. | Separates confirmed mismatch from absence of telemetry without wasting micro height. Proposal 4: alert · revise | locked_work_offset / n8 | Bind the blocker to the actual failed prerequisite, distinguishing already active, waiting, job busy, non-Idle and unsupported. Use short nonclosable alerts where appropriate, with compact text fallback. Keep generic delivery facts separate until target and operation correlation are verified; preserve all existing n8 safeguards. | Neither denial nor a G59.3-specific selection result can be inferred from the capability lock or shared work-coordinate session value. Proposal 5: menu_link · accept | n10 | Use the normal navigational variant with the existing icon and explicit Set G59.3 origin… caption, retaining push to zero-g59-3.yaml. Keep a standard labeled fallback on a chord too narrow for the marker. | Distinguishes review navigation from immediate selection. Checks/uncertainties: Exercise active 9, known other 1/8, absent, stale and invalid offsets. Test remapped axes, known zero, negative and high-precision values, nonstandard units and measured widths across all four sizes. | Verify n8 issues only set_work_offset index 9 without zero_axes after the original guards and host authorization. No request on focus, scroll or origin link. | Check n10→zero-g59-3.yaml and the three Focus, Move and Inspect histories, including scope after returning through Positions. Preserve correct selection and focus on resize. | Inspect pending duplication, stale reports after acceptance, uncertain outcome and changed-controller recovery. | No populated active state, origin-return scope or correlated result is shown. A table or stat could lose the existing centered styling, dynamic units or precision.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/coordinate-g59-3.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/coordinate-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
