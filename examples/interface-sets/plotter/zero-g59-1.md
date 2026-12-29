# Zero G59.1 — screen design history

**Source:** [zero-g59-1.yaml](zero-g59-1.yaml) · ID `plotter-zero-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9acdf96056b75481fa83694975948c2909dca5bd9c4d14e2e335b654918d2933` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.1`, `Set G59.1 origin`, `Sets the chosen G59.1 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.1 X and Y`, `Zero G59.1 Z`, `Zero G59.1 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1
- Plot workflow > [Prepare] Drawing preparation > [Drawing origin] Inspect work systems > [G59.1] G59.1 > [Set G59.1 origin…] Zero G59.1

Outgoing authored navigation targets (sample): `coordinate-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-1.md](coordinate-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−431).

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

Catalogue case 235. On the plotter G59.1 origin confirmation, 800×480 displays both XY and Z commands side by side with a large Positions helper. The 360 version fits the vertical choices. At 256×144 and 640×172 the two-line Active system block leaves Z near or beyond the scroll edge and Positions out of view. The fixture's No reading is not evidence that the all-scope guard requires active G59.1. Proposal 1: key_value · revise | n8/n9 Active system | Use a bounded inline Active system pair with tone:foreground on short roots and retain the exact known-integral 1–9 conversion, adding Stale and No reading. Keep the effect and observed frame together on wide roots; use measured foreground primitive label text if the component caption is insufficient. Keep the G59.1 destination explicit on every confirmation. | key_value's label is muted by its internal theme part; there is no authored per-instance label-tone prop. Stretching the pair across the entire bar also separates observation and label unnecessarily. Proposal 2: alert · accept | locked_work_offset | Use one nonclosable local alert for the applicable capability, machine/job or pending reason; in scope z explain missing or different active G59.1. Show denial or uncertain delivery only from verified result bindings. Use small titleless messages on compact roots. | Explains disabled actions without assuming an unknown frame blocks scope all. Proposal 3: stack · accept | zero_choices | At 640×172 arrange the visible command pair in equal growing columns beneath a compact context row; keep Positions separate. At 800×480 reduce the helper row's dominance; retain one-column round and micro layouts. | Exposes both commands sooner while preserving their full axis descriptions. Proposal 4: scroll_area · accept | n6–n13 | Use a single vertical body viewport for overflow, with Back/Home/Stop outside, no nested scrolling and full focused-row reveal. | Makes Positions reachable without undersizing Z. Proposal 5: empty_state · accept | zero_choices | Replace only the empty command region with a small bound title such as No eligible axes or Z not configured, derived from final visibility and mapping evidence. | Distinguishes unavailable axes from disabled but supported requests. Checks/uncertainties: Exercise scope all and z from both the work-system menu and Drawing preparation inspection path. With z, require active known index 7 and an available mapped Z; with all, do not add that condition. | Check XY-only plotter, XYZ, incomplete mappings, exclusive-lathe XZ and mixed profiles. Zero commands require their original nonempty configured IDs and matching visibility; never invent a combined XYZ command. | Simulate Idle, positive timestamp, every excluded job state, capability/authority failure and pending work-coordinate request. Each permitted commitment must produce one set_work_offset index 7 with exactly the intended zero_axes. | Review disabled and empty regions, long warning text and focus reveal on compact roots. Verify Positions pushes coordinate-g59-1.yaml and returns with scope, scroll and focus restored. No request on swipe, Back or reconnect. | The shared session.work_coordinate_delivery field is not proof of a particular operation's outcome. Missing mapping versus unavailable observation needs actual profile evidence. The captures show neither scoped-only nor enabled commands.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/zero-g59-1.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/zero-g59-1.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/zero-g59-1.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/zero-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
