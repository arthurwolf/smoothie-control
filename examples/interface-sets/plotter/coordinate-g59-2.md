# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `plotter-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a31401da93e48849d87c0ce4948a70967eba1478302056aa36324f47af60735a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Prepare] Drawing preparation > [Drawing origin] Inspect work systems > [G59.2] G59.2
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [G59.2] G59.2
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2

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
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 216. At 800×480 Select G59.2 and Set G59.2 origin… take most of the body while X/Y/Z are small dash-only cells along the bottom. At 360 the two-plus-one positions sit above a large unused band. The 256×144 and 640×172 versions retain both action labels, but have little capacity for longer readings or warnings. The missing n7 in the unknown fixture needs investigation; lack of an active-frame report is not the same as observing another frame. Proposal 1: tag · revise | n7 | Make the existing n7 condition null-safe and use an outlined Not active tag only for a known integral 1–9 value other than 8. Let n6 state the actual frame, Stale or No reading. For known 8, make the active state apparent without duplicate text. Use compact authored text where tags cannot fit. | Adding a separate Active or Frame unknown tag when n6 already communicates the same fact costs a fixed 20–26 px and can crowd compact roots. tag tone is static. Proposal 2: alert · accept | locked_work_offset | Retain the nonclosable capability warning and add mutually exclusive local reasons for blocked job state and pending work-coordinate delivery. Use small titleless alerts where space permits and equivalent wrapping text on micro roots. Preserve n8's complete enable expression and typed index 8. | Explains disabled controls without a transient notification or weakening a guard. Proposal 3: key_value · revise | n15 / n18 / n21 | Place the work readings directly beneath the active context, using equal-width mono pairs where measured. Retain centered authored text where required and use only configured axes. Gate each work_axes reading on known active index 8, mapping, validity, non-null value and unit. Show a single inactive-frame explanation otherwise, with distinct per-axis stale or missing states when active. | The expanded stacked pair is start-aligned and uses mono rather than a large centered metric style. Inactive coordinates should not consume three cells containing repeated explanations. Proposal 4: stack · accept | n8 / n10 | Use a small-gap row for the distinct buttons at 800 and 640 when measured labels fit; keep a column on the circle and micro panel. Give readings the recovered height; retain Back, Home and Stop positions. | Makes inspection easier while retaining named command and navigation surfaces. Checks/uncertainties: Exercise known indexes 1,7,8,9, missing, fractional, stale and out-of-range; verify the frame name and tag never contradict each other. | Check XY-only and XYZ plotters, remapped IDs, zero, long negatives and absent units at round chords and 144p. Verify no truncation or false Z. | Simulate every original Select guard including timestamp, Idle, excluded jobs, capability, pending and already-active state. Exactly one index-8 selection request, no zero_axes or request from n10. | Test touch and physical focus of both controls, Back from zero-g59-2.yaml and both menu histories, reconnection and context replacement. | No active or pending view, physical target measurement or correlated outcome metadata is supplied. Extra readiness messages must not imply permissions absent from the host contract.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/coordinate-g59-2.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/coordinate-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
