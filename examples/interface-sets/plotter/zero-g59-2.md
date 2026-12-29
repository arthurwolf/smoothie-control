# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `plotter-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a22e9ed41a6aceb0791a04a49d4c9112e9de531584505bc5a74e2e89cf2dc6d1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Move] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2
- Plot workflow > [Prepare] Drawing preparation > [Drawing origin] Inspect work systems > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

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

Catalogue case 236. The G59.2 target is clearly named on all four sizes, including the rotated 640×172 title. At 800×480 the consequence is prominent but the active-system caption is small relative to the huge Positions row. The 360 vertical controls already fit. On 256×144 Z is only partially exposed below XY and the bar puts Positions below the visible area. Improve context density while preserving the separate confirmation action for each axis set. Proposal 1: key_value · accept | Active system | Use an inline foreground pair on the short bar and micro root, with a compact but legible label; retain the known-integer frame mapping and add explicit stale handling. Keep target G59.2 in the heading and commands. | Reduces the current two-line block and prevents confusing a target with an observed frame. Proposal 2: stack · accept | origin_context/zero_choices | Place the consequence and active pair side by side where measured widths permit. At 640×172 put XY and Z in equal-width, separated row children; let a lone child grow. At 360 and 256 keep vertically ordered choices and a distinct Positions link. | Uses wide geometry to make Positions easier to find without conflating navigation with a write. Proposal 3: alert · revise | locked_work_offset | Keep all original Idle, timestamp, capability, pending, mapping and explicit job-state exclusions unchanged. Use a compact nonclosable readiness alert with a distinct z-only active-index-8 reason. Show a generic outstanding coordinate-request state while pending. Attribute failed, denied, accepted or uncertain outcomes only from a verified matching request, without equating acknowledgment with a new observed origin. | The receipt field is shared, and the existing work-coordinate enabled_when excludes active job phases but does not exclude the completed state. A generic delivery value cannot be represented as a confirmed failure of this particular origin selection. Proposal 4: scroll_area · accept | n10–n13 | Bound the command/Positions body vertically with continuous scrolling and an accessible region label; keep shell exits outside and allow warning content to remain readable. | Avoids hidden controls or paging when an extra warning appears. Proposal 5: empty_state · accept | zero_choices | When no supported action remains after scope and profile filtering, show a small axis-specific unavailable title in its place, preserving Positions. | Explains an empty choice set without inventing an axis or combined operation. Checks/uncertainties: Check integer 1–9 frame mapping, especially 7,8,9, and malformed, missing or stale offsets. Preserve target G59.2 regardless of the observed active frame. | Test scope z with known 8 and an available Z, different frame, missing Z and stale frame. In all scope preserve XY/Z or pure-lathe Z/XZ visibility and configured ID aliases. | Capture one eligible set_work_offset index 8 with exactly the chosen axis list. Check repeated input, host denial, pending lock and recovery requiring fresh activation, never automatic selection or homing. | At 640 measure paired command widths after side rails. At 256 and 360 test swipe and physical traversal to Positions, coordinate-g59-2.yaml push and Back restoration after resize. Check expanded warning and empty-state clearance. | Only all-scope unknown-state renders are supplied. Alternate equipment profiles, actual request association and native text measurements remain unverified. An empty_state must be conditioned on no visible command, not on every command being disabled.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/zero-g59-2.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/zero-g59-2.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/zero-g59-2.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/zero-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
