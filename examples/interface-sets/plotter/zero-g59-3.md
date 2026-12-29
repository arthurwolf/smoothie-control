# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `plotter-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cf302d37d5076dfaa39e289851b65e2e3b296eab31fb5b08c8eb4b8d77a0697a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3
- Plot workflow > [Prepare] Drawing preparation > [Drawing origin] Inspect work systems > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

Outgoing authored navigation targets (sample): `coordinate-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-3.md](coordinate-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−24).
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

Catalogue case 237. At 800×480 G59.3 has a readable confirmation statement and two muted commands, but Positions occupies an equally tall, much brighter strip. On 360 the three actions are reachable in the sample. At 256×144 and 640×172 the passive active-frame box consumes valuable vertical space; Z falls at the viewport edge and Positions is not initially visible. The upper work-system index is a category, not a numeric quantity to adjust. Proposal 1: alert · accept | locked_work_offset | Keep the capability warning and add mutually prioritized, nonclosable local messages for an outstanding request, blocked job/machine and Z-only active-frame prerequisite. Distinguish unavailable data from denied permission; use verified delivery states only. | Makes the next corrective action clearer than a disabled gray button alone. Proposal 2: key_value · accept | n9 Active system | Use inline layout on compact rectangles and stronger foreground value on large roots, preserving known integer conversion through G59.3, with stale and missing states explicit. | Restores room for choices and emphasizes the observed frame without turning it into a selector. Proposal 3: stack · accept | zero_choices | Use a horizontal stretched stack on the long bar and landscape with equal grow/basis for visible peers, vertical on circle and micro. Use a smaller independent Positions row and keep n6 adjacent to active context. | Reduces scrolling and balances navigation against consequential actions. Proposal 4: empty_state · accept | zero_choices | Render a compact unavailable title only when final scope/profile/axis visibility leaves no commands; distinguish missing Z mapping from absent observations when known. | Leaves Positions accessible instead of showing an unexplained gap. Proposal 5: scroll_area · accept | n6–n13 | Use one vertical viewport for overflow, with a visible affordance and fixed surrounding navigation. | Gives touch and physical controls complete access without shrinking command labels. Checks/uncertainties: Validate active-system mapping for known integers 1–9, 9 as G59.3, neighboring 8, invalid 10, fractions, stale and missing values. Use tone:foreground for the pair's value; retain a stronger authored caption if the internal muted label is insufficient. | Compare all and z. Require known active 9 only in z scope, suppress XY and XZ there, keep XY subject to the original non-exclusive-lathe predicate, and XZ restricted to the exclusive-lathe branch with both mapped axes. | Preserve Idle, positive timestamp, running/starting/pause_requested/resume_requested/cancelling/suspended/paused exclusions, work_offset capability, host authorization and session pending lock. Only a deliberate eligible activation may produce set_work_offset index 9 with its original exact zero_axes list. | Check absent axis records separately from empty configuration and from disabled commands. Keep state messages short, nonclosable and independent of the command targets; only correlate results with verified request context. | Measure 640 side-by-side controls with one or two visible choices, 360 chords, 256 scroll clearance and 800 helper sizing. Exercise touch drag, wheel, keyboard, rotary, buttons and joystick; verify coordinate-g59-3.yaml navigation and return from both entry histories with scope and focus retained. | No active, authorized, lathe or empty-axis fixture is supplied. The session delivery field does not identify a particular origin write. Safety and hit testing remain unverified. A multiselect, button_group or slide-only replacement would change the independent per-action predicates or physical access without a demonstrated benefit.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/zero-g59-3.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/zero-g59-3.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/zero-g59-3.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/zero-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
