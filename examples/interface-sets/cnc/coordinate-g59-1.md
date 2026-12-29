# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `cnc-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `741c3f485060c1e899b9cb53e3314c0ee75268f49cf4fd555a27ee8cbbb2d086` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [G59.1] G59.1
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.1] G59.1

Outgoing authored navigation targets (sample): `zero-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-1.md](zero-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+49/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+477/−295).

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

Catalogue case 53. All four CNC views show Active system: No reading, a disabled Select G59.1, an available Set G59.1 origin… route and three dash-filled position tiles. The expected unknown-state tag is not visible in the captures. At 800×480 the origin route is disproportionately prominent; the circle has unused room after its two-plus-one tiles. On 256×144 and 640×172 the small tiles need complete state reasons rather than ambiguous dashes. Selection requests index 7; origin is navigation, not the same operation. Proposal 1: alert · revise | locked_work_offset | Keep the complete existing Select guard and recheck its conditions at dispatch. Use nonclosable bounded alerts or compact text for missing status, busy/job state, unsupported or unreported capability and independently verified denial. Render pending/not_sent/uncertain/acknowledged only with the request identity actually available, never as proof of index 7 becoming active. Require reconciliation and fresh review after uncertain delivery or context change. | The supplied session.work_coordinate_delivery is shared and has no demonstrated request index, permission outcome or timestamp correlation. The original alert combines unreported capability with denial. A single warning cannot reliably represent both the immediate blocker and confirmed activation. Proposal 2: tag · revise | n7 | Use a null-safe validated index predicate consistently in n6 and n7. Show the current frame name once and, where useful, a small neutral outlined tag with bindings.text for G59.1 active or Different system. On unknown show one complete foreground Active system unknown state rather than duplicate tags. Inspect the actual selected root and visibility result before claiming a fix. | The existing n7 visibility uses a non-null-safe negated expression, which may resolve to unknown rather than true. Tag tone, size and variant are static; its text is capped at 30 characters and fixed height can waste short-panel space. Proposal 3: label · accept | n15 | For n15/n18/n21 show positions only for known active index 7, configured mapping, known value and reported unit. Replace dashes with No reading or Stale for missing active-axis data; use one clear Positions require active G59.1 reason when inactive, rather than implying three broken sensors. | Distinguishes an unavailable frame from one missing reading and preserves zero. Proposal 4: stack · accept | n14 | Center axis letter and value together in equal growing groups. Retain the round two-plus-one arrangement where needed. On roomy roots give position text more prominence and align the origin icon-caption group within its surface; strengthen disabled Select boundaries without changing enablement. | Makes active values easier to scan while retaining command-versus-navigation separation. Checks/uncertainties: Test indices 1–9, null, fractional, out-of-range and stale offsets. Show Work positions only for known active 7, with configured-axis identity, reported units and individual valid values; preserve zero and signed precision. | Check Idle with a positive timestamp, every excluded job phase, unsupported capability, denial and pending/reconnect behavior. Only explicit eligible activation issues set_work_offset index 7; no duplicate or assumed completion. | Verify Set G59.1 origin… only pushes zero-g59-1.yaml and leaves its safeguards intact. Test returning from selection, inspection and origin routes, plus Back/Home/Stop. | Measure populated three-axis layouts and inactive explanations with touch and physical navigation on all four geometries, including the narrow rotation and translated text. | Only the unknown fixture is visible. Delivery correlation, origin-page interlocks, freshness support and the cause of the missing n7 status cannot be verified from these excerpts.

### Historical comparison or proposal — component-adoption-gallery.html #unknown-frame
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#unknown-frame). Historic evidence; reconcile actual current revision before acting.

Check why G59.1 cannot be selected: The permission warning fits on one line above Select G59.1. The position fields stay blank because the controller has not identified the active frame. Select remains disabled. Set G59.1 origin opens a separate review.

### Historical comparison or proposal — component-adoption-gallery.html #work-alert
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#work-alert). Historic evidence; reconcile actual current revision before acting.

Read the active work position: Earlier version. The screen source has changed since this capture. The permission warning is separate from the position readings. G59.1 now shows the reported X, Y and Z positions even when selecting a different system is locked. Matched browser captures. Checked action order, guard expressions and outgoing intent definitions against the source snapshot.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/coordinate-g59-1.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/coordinate-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
