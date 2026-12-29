# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `marlin-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b3dd7e2a2885c7b83c86bfd09e493ff7936beb172c84546b79bc038b5e4fba14` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

Outgoing authored navigation targets (sample): `coordinate-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-2.md](coordinate-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−428).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 213. The G59.2 title and effect sentence identify the edited frame correctly. The 800×480 active-frame pair is visually subordinate, while Positions dominates the lower body. The circle shows all three routes. On 256×144 the second command crosses the scroll boundary and 640×172 uses a tall passive context block, leaving Positions outside the first view. Retain confirmation as an explicit operator decision, not a numerical frame picker. Proposal 1: key_value · revise | n9 / Active system | Use an inline bounded-width Active system pair on short roots and a compact adjacent pair on wide ones. Preserve the complete G54–G59.3 mapping from known integral 1–9, Stale and No reading. Retain authored foreground caption text where necessary to meet contrast. Keep G59.2 visible independently of the reported frame. | An inline key_value provides a muted caption and foreground value, not independent per-node label styling. It also distributes its two children to opposite ends. Proposal 2: alert · revise | locked_work_offset / locked-work-offset | Use a single local warning for the highest applicable prerequisite failure, derived from the current guard and visibility predicates. Keep generic pending work-coordinate feedback separate; report specific denial or uncertain delivery only when correlated. For scope z explain the known-active-8 requirement; do not impose it for all. | The existing global work-coordinate delivery field cannot establish which zero or select operation produced a result. Proposal 3: stack · accept | origin_context / zero_choices / n13 | Use a small-gap horizontal context and paired equal growing XY/Z buttons on the bar when measured to fit; use XZ/Z only for the pure-lathe branch. Keep the round vertical arrangement and compact the secondary Positions action at 800×480. Apply persistent boundaries to muted commands without changing enabled_when. | Reclaims height for the second confirmation and makes Positions visibly secondary without sacrificing its access. Proposal 4: scroll_area · accept | Zero G59.2 Z / Positions | Provide one vertical overflow viewport for the conditional choices and navigation below the context, retaining shell and a visible overflow cue. Reveal a whole focused action whenever its height permits. | Preserves usable confirmation targets on the 144p panel even with the lock warning present. Proposal 5: empty_state · additional | zero_choices | Replace only a genuinely absent command group with a small concise scope-specific state when no original command passes visibility filtering. Keep disabled supported choices visible and Positions outside the empty region. | Prevents confusion between unavailable axes and a supported but temporarily blocked origin change. Checks/uncertainties: Exercise direct and coordinate-detail entry, both scopes, work offsets 7/8/9, invalid values, unavailable axes and mapped aliases. | Test pure lathe Z/XZ versus mixed-profile XY/Z, non-Idle and every excluded job state, missing capability, authorization and pending duplicate suppression. | Capture exactly one permitted set_work_offset index 8 with the original zero_axes; Positions must only push coordinate-g59-2.yaml. Re-review after context replacement. | Measure the compact warning with 144p shell, 640 rail and round chords. Use touch, wheel, rotary, buttons and joystick to reveal the entire focused control, return and resize. | The simulated all-scope sample does not demonstrate the reason for disabled controls, actual command acceptance or any per-request status association.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/zero-g59-2.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/zero-g59-2.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/zero-g59-2.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/zero-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
