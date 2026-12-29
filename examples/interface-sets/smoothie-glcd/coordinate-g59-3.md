# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `smoothie-glcd-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f729ce70b1a543d405ad665daed176186031068dd4661b1b5d3940ffd7a34d8d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [G59.3] G59.3
- Watch > [Menu] Main menu > [Probe] Probe and reference > [Inspect work systems] Inspect work systems > [G59.3] G59.3
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3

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

Catalogue case 273. The GLCD G59.3 root already centers its position captions and dashes, unlike the preceding G59.1/G59.2 examples. Preserve this alignment. The two large 800×480 actions precede the readings; the 360 circle has an underused band below its two-plus-one arrangement. At 256×144 and 640×172 the three small cells would be vulnerable to long signed coordinates, missing units or stale text. No reading is not a report of active index 9. Proposal 1: key_value · accept | n6 | Keep the inspected G59.3 heading; use a foreground Active system pair with its existing 1–9 integer validation and G-code conversion. Distinguish stale from absent data and use inline layout on short rectangles. | Allows a direct comparison with the page target without another heading. Proposal 2: tag · accept | n7 | Use a small outlined G59.3 inactive tag when a known valid frame is not 9. Avoid duplicate unknown copy when the frame pair already reports No reading. Apply the same logic to compact text variants. | Explains why valid positions of another frame are intentionally not displayed. Proposal 3: label · revise | n15 / n18 / n21 | Retain centered primitive value text with the largest measured safe role and exact mapped work_axes expressions. Show one Work · G59.3 heading, short configured axis letters and full signed value with unit. Only display values under known integral active 9. Resolve stale, null and missing unit independently, with one inactive/unknown explanation when the frame cannot be established. | The generic label expansion does not support centered text directly, and metric type everywhere could truncate values that currently fit only as dashes. Proposal 4: stack · accept | n14–n21 / n8 / n10 | Group centered axis captions and values with minimal internal gap before the action group. Share width among visible axes, retaining the two-row circular pattern if needed. Use equal growing action peers on wide roots, keeping the origin route visibly distinct. | Makes inspection faster without adding another screen; wide action peers need translated fit testing. Proposal 5: alert · accept | locked_work_offset | Use a persistent nonclosable selection-local warning when capability is absent in a reported snapshot, or a supported job lock, denial or uncertain delivery applies. Keep pending explicitly identified and distinguish already-active from blocked. | The operator need not deduce a reason from the faint Select surface. Proposal 6: scroll_area · additional | n6–n21 | Use a single labeled vertical body for additional warning or long-reading overflow, preserving persistent shell exits and full focused-row reveal. | Avoids trading exact coordinate reading for reduced command targets on 144p. Checks/uncertainties: Use 8, 9 and invalid 10 as boundary fixtures, plus null, fractions and stale; check the outlined tag against the actual chosen root and avoid duplicated unknown copy. | Exercise XZ-only, remapped XYZ, known zero, common-unit changes and signed extremes. Compare the centered round readings and both short rectangular forms in light/dark and mirrored layouts. | Preserve timestamp, Idle, all seven job exclusions, work_offset capability, host permission, pending and already-active suppression. Verify only Select sends index 9 without zero_axes. Entering zero-g59-3.yaml is a push only. | Check Prepare, Probe and Positions return histories; touch, wheel, encoder, joystick, arrow and two-button traversal, resize and recovery must not cause selection. | The supplied renders contain no verified active frame or populated coordinates. The host response correlation, exact digit fit and ability to scroll passive content remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/coordinate-g59-3.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/coordinate-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
