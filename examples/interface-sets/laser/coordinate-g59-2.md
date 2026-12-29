# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `laser-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a6150508c27dd9a15cf13484ef7fe30621f93b2f17ebd119eab32f9a5b36fe3d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [G59.2] G59.2
- Laser workflow > [Prepare] Laser preparation > [Focus] Focus setup > [Set G59.2 Z origin…] Zero G59.2 > [Positions] G59.2
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.2] G59.2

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

Catalogue case 117. G59.2 is named consistently, but the supplied 800×480 view has an unavailable active system, disabled Select, a dominant origin-navigation strip and three unexplained dashes. At 360 round X/Y are paired above a full-width Z cell. At 256×144 and 640×172 three abbreviated readings fit only in the dash fixture. The displayed state cannot establish the supported frame, selection availability or precision of real positions. The original n8 is an immediate selection request, not a local picker. Proposal 1: tag · accept | n7 | Drive the outlined relationship tag with a null-safe validated index. Mark G59.2 inactive when a known integral index differs from 8; for unknown use one clear message coordinated with n6. Keep compact text variants equivalent. | Makes target versus observed frame unmistakable without a second picker. Proposal 2: label · revise | n14–n21 | Keep n6 as the actual frame report, with n7 providing the relationship for a known different index. Replace the dash group with one short position-availability reason only if it adds information. For missing/stale frames show a distinct concise state and no foreign-frame values. | An inactive tag and a second label giving the same mismatch waste scarce height. The single growing child of label cannot ensure centered or wrapped text. Proposal 3: key_value · revise | n15/n18/n21 | Use short static axis labels and bindings.value built from the existing mapped work_axes observation only for validated active 8. Preserve signs and exact units, distinguish stale/no reading/unit unavailable, and use mismatch only with a verified unit contract. Use measured inline or custom centered text pairs when the expanded key_value cannot fit. | key_value has fixed caption and body/mono roles and its stacked value is start-aligned. The current checks establish a nonempty unit, not an expected unit against which to infer mismatch. Proposal 4: stack · accept | n6–n21 | Move the reading group ahead of Select and Set origin. Use equal rectangular cells with a small gap, and two centered rows on the circle where three values do not fit. Give disabled Select a visible border and preserve the original separate action targets. | Prioritizes inspection over oversized controls while keeping both subsequent decisions obvious. Proposal 5: menu_link · accept | n10 | Where marker and caption fit, use a normal origin navigation link with the existing focus symbol and activate→push zero-g59-2.yaml. Retain the full-caption compact button fallback. | Clarifies that opening the origin review does not select or zero G59.2. Proposal 6: alert · accept | locked_work_offset / n8 | Retain a nonclosable local prerequisite warning and distinguish unsupported capability from genuine denial. Include machine/job readiness and request-specific feedback when available; do not hide a new alarm behind a previous acceptance. | Operators can tell when to wait rather than retrying a selection. Checks/uncertainties: Simulate index 8, 7, 9, stale, null, fractional and out-of-range. Change the observed frame while open and immediately invalidate the G59.2 readings. | Test all configured axis subsets and remaps, wide signed values, known zero and unavailable readings. Inspect micro line endings and round chords in both themes. | Check Move, Inspect and Focus→Positions histories. n10 must push zero-g59-2.yaml only; n8 alone may send one authorized set_work_offset index 8 with no zero_axes. | Exercise all job exclusions, timestamp, Idle, capability, pending, delayed acknowledgment, uncertainty, physical navigation, touch cancellation and recovery without replay. | The appearance of the relationship tag when valid and the reason it is absent in the supplied unknown state need a populated fixture. Selection-specific delivery correlation and caller scope propagation have not been established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/coordinate-g59-2.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/coordinate-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
