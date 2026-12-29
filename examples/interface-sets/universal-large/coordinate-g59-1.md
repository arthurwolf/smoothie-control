# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `universal-large-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b2283b33098cf4666e185a95614c727a5f84819bdc9b163724c8ba920681eb3d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `container` (39), `text` (36), `navigate` (14), `button` (12), `menu_link` (8), `divider` (4), `alert` (3), `back` (3), `icon` (3), `machine_request` (3), `set_work_offset` (3), `tag` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [G59.1] G59.1
- Universal workspace > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G59.1] G59.1
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `zero-g59-1.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-systems.md](coordinate-systems.md), [work-offset.md](work-offset.md), [zero-g59-1.md](zero-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1806/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+114/−61).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+278/−140).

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

Catalogue case 296. The 800×480 G59.1 workspace shows Coordinates selected in the rail, Active system: No reading, two dominant action strips and three dash tiles. At 360 round the three cells share one narrow row. The 640×172 view ends partway through Select and 256×144 exposes only job metadata. The missing n23 tag requires inspection, not an inference that the target is active. This page is also reached through Drawing preparation and Positions, so it must support inspection independently of selection. Proposal 1: tag · revise | n23 | Retain the validated integer mapping in n22 with distinct stale and missing text. Use a short outlined n23 tag such as G59.1 inactive only for known valid non-7, or an integrated equivalent in a constrained pane. Show active 7 through the fact itself; never infer selection from a request. | Always showing an Active tag beside an already explicit active-system fact adds repetition; a missing or stale report does not prove inactivity. Proposal 2: alert · accept | locked_work_offset, n24 | Use nonclosable short warnings for missing status, alarm, active/transitional job, non-Idle machine or unavailable capability when relevant. Separate unsupported from unreported and host denial. Preserve the original enable expression and already-active suppression. | Explains the faint disabled control without authorizing an unsafe change. Proposal 3: label · revise | n31, n34, n37 | Show a single frame-level reason when 7 is not confirmed. When active, use centered measured primitive text for mapped work_axes with exact signed values, reported units, stale/no-reading/unit-missing branches. Show pending from the evidenced key; require verified correlation for further target-specific results. | No captured request-target or result binding beyond session.work_coordinate_delivery pending is evidenced. label cannot guarantee centered inner text. Proposal 4: stack · revise | n22, n24, n26, n30–n37 | Order the main pane as active/target comparison, Work · G59.1 observations or their reason, blocker, then separately styled Select and origin-review actions. Equalize visible axis cells and keep the origin action a push to zero-g59-1.yaml only. | Putting the two large actions before observations continues to disadvantage inspection callers. Proposal 5: scroll_area · revise | n24, n26 | Audit eligibility first. Use one labeled vertical task viewport only for genuine overflow on admitted rectangles, preserving fixed rail and exits; route incompatible displays to an eligible family. | The compact captures are not proof of supported Universal Large layouts. Checks/uncertainties: Check active 7, other 1–9, fractional, missing and stale, XZ-only/remapped axes and signed extremes. Verify n17 current still pushes axis-info.yaml. | Simulate Idle, timestamp, all seven job exclusions, capability, host denial, pending and already-active guards. Only n24 sends index 7 without zero_axes; no request on inspection, origin, return or recovery. | Test all three callers with touch, wheel, keyboard, rotary, joystick and two buttons, resize and focus restoration. Compare 800×600, 1024×600 and larger eligibility and rail stability. | No qualifying workspace, valid frame, correlated result or scrolled interaction is demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/coordinate-g59-1.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/coordinate-g59-1.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/coordinate-g59-1.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/coordinate-g59-1.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-12
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-12). Historic evidence; reconcile actual current revision before acting.

G59.1: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — panel-random-check.html #s9
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s9). Historic evidence; reconcile actual current revision before acting.

G59.1 coordinates: Detail · 801 pixels changed (0.21%) The grid identifies coordinates and the sidebar now gives progress a percent unit. Baseline uses recovered icons. Missing paths were resolved from the shared folder.

### Historical comparison or proposal — astra-screen-design.html #coordinate-g59-1-10-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-g59-1-10-1). Historic evidence; reconcile actual current revision before acting.

Make the active coordinate system the visual anchor: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the live system beneath G59.1 so operators can compare the requested and active systems before selecting or reviewing zero. Center the review action to match Select on spacious displays. On 256 × 144, fit all three work readings across one row instead of hiding Z below the fold. On the narrow portrait display, give each axis a full-width row and enlarge the readings, using otherwise empty vertical space. Keep the round layout's wrapping and both landscape action rails. Center Idle in the large layout and place progress beside its value. Preserve disabled states, confirmation, scrolling, Back and Stop. Unpictured roots are assessed from their outlines only. Verify populated signed readings and units, conditional explanations, unavailable states, focus reveal, and rail continuity with companion frames. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum. The supplied images do not establish live position refresh or zeroing capabilities.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · G59.1: Job progress stays visible in the workspace while this page is open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
