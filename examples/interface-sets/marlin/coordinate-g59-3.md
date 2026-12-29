# G59.3 — screen design history

**Source:** [coordinate-g59-3.yaml](coordinate-g59-3.yaml) · ID `marlin-coordinate-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `87da129c15e653e72648e5bc26444a0eecffbee544f62c755d3f5da18ae2f82a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.3`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.3`, `Set G59.3 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [G59.3] G59.3
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3 > [Positions] G59.3
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.3] G59.3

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

Catalogue case 184. The centered G59.3 axes are worth retaining on all sizes. At 800×480 the three dash tiles lie below two tall action strips, and at 360 the centered X/Y and Z layout leaves space for more legible real values. The 256×144 version fits only very short cell content; the 640×172 bar has more horizontal room, but not much vertical room for feedback. No reading in the active-system line means that three dash tiles are not evidence of three failing sensors. The actual work_offset must be known integral index 9 before showing these work positions. Proposal 1: empty_state · revise | n14–n21 | On roomy roots use a small title-only empty_state inside the position allocation. For a known other frame use G59.3 not active; for stale or missing reports use a single corresponding active-system status with n7 suppressed if redundant. Use measured wrapping primitive text instead on micro or bar when necessary. Retain both actions and the actual-frame observation. | empty_state's wide padding and growing column may not fit the existing narrow position region. An invalid report and a known other frame need explicit, distinct wording. Proposal 2: label · revise | n14/n15, n17/n18, n20/n21 | Use centered primitive text with measured foreground metric role where it fits and exact value-plus-unit bindings. Group applicable X/Y/Z under a short Work context, preserving frame-aware accessible names. Check stale before missing and require known nonnull readings with units. Allow reflow rather than numeric ellipsis; keep each readout passive. | label has no centered-text prop for its expanding child. Replacing the existing centered primitive values would risk losing the strongest feature of this variant. Proposal 3: alert · revise | locked_work_offset / n8 | Keep an independent nonclosable capability/blocker warning and a separate compact delivery line. Render actual pending, acknowledged, not-sent and uncertain results; identify the target only with matching request context. Use the small text fallback for 144p. Preserve index 9, all n8 guards and n10's push without zeroing. | One feedback allocation must not suppress a current restriction or confuse a shared session outcome with this specific selection. Checks/uncertainties: Exercise 8, 9, 10, fractional, null and stale work_offset, and a mapping change while inspecting. Test zero, long signed precision, unit absence and optional Y. | Check all excluded job states, Alarm, timestamp zero, pending/denied and acknowledged without observed activation. Verify one eligible request and none on focus or reconnect. | Compare all four sizes with touch, arrows, joystick, encoder and buttons, including return from zero-g59-3.yaml and the other two callers. | Only unknown/disabled examples are visible; no identified delivery association or enabled-action layout is shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/coordinate-g59-3.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/coordinate-g59-3.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/coordinate-g59-3.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/coordinate-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
