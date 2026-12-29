# Inspect work systems — screen design history

**Source:** [coordinate-systems.yaml](coordinate-systems.yaml) · ID `universal-large-coordinate-systems` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d3be42bd40608c56fcba32f86a9a399208be570d57b1a2c96ce108a7c42941e1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pick which of the work coordinate systems G54 to G59 to look at or use.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (38), `button` (33), `container` (27), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Inspect work systems`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `G54`, `G55`, `G56`, `G57`, `G58`, `G59`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 1 ? "G54 · active" : "G54"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 2 ? "G55 · active" : "G55"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 3 ? "G56 · active" : "G56"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 4 ? "G57 · active" : "G57"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 5 ? "G58 · active" : "G58"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 6 ? "G59 · active" : "G59"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 7 ? "G59.1 · active" : "G59.1"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 8 ? "G59.2 · active" : "G59.2"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 9 ? "G59.3 · active" : "G59.3"`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems
- Universal workspace > [Job] Job > [Review before start] Review job > [Work system] Inspect work systems
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `coordinate-system.yaml`, `coordinate-g59-1.yaml`, `coordinate-g59-2.yaml`, `coordinate-g59-3.yaml`, `stop.yaml`.

Direct incoming source references (6, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [job-review.md](job-review.md), [media.md](media.md), [probe.md](probe.md), [tool-detail.md](tool-detail.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1411/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+72/−24).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2589/−409).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+153/−2447).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+252/−9).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+381/−414).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+73/−18).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+231/−61).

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

Catalogue case 300. The 800×480 inspection menu shows only G54–G58 despite almost 500 px of task width. The 360 circle already presents all nine destinations in a readable 3×3 grid with no active marker in this fixture. The 640×172 bar fits the first three and part of another row; the 256×144 view presents no frame choice. These are nine navigation destinations with a controller-reported active attribute, not nine mutually exclusive local settings. Neither a segmented_control limited to five items nor a button_group limited to six can represent this task as one group. Proposal 1: panel · accept | n22–n30, n6–n14 | Use a plain row-wrapping panel or three equal rows of three growing controls in the roomy task pane, preserving row-major G54–G59.3 order. Keep all nine stable IDs, review the pinned 27/38 and 18/26 sizes against actual bounds, center each icon/caption pair and prioritize the G identifier on tight cells. | Brings the extended frames into view at 800×480 without reducing touch targets or converting routes to local selection. Proposal 2: key_value · revise | n4, n22–n30 | Use a compact inline Active system key_value in roomy layouts, binding its value to validated integer offsets 1–9 or explicit unknown/stale text. In narrow cells retain the full G identifier and provide a compact non-color active marker with an accessible name on the underlying button where supported. Use the summary instead of long repeated suffixes if needed, measuring all nine cells. | A new summary may displace the successful round grid. key_value has fixed labels and no bindable accessible item names; a detached summary alone can lose the active relationship. Proposal 3: scroll_area · revise | n22–n30 | Keep the fitting round grid outside a scroller. Put one ordered set of nonshrinking row stacks inside a labeled vertical fill scroll_area only on overflowing roots, with fade false if the existing continuation cue suffices. Preserve the existing fixed exits. | scroll_area expands to a nonshrinking content column, not a grid, and its default 20 px gradient can cover the bottom row. Checks/uncertainties: Check all nine offsets and invalid/null/stale values; active indication must follow telemetry, never focus or the most recently opened detail. | Confirm G54–G59 push coordinate-system.yaml with their exact system arguments; G59.1–G59.3 push their individual destinations. No set_work_offset here. | Measure pinned font/icon sizes, longest translated active label and round chords; traverse in both directions by keyboard, encoder, joystick and buttons, swipe without activation, and restore focus/scroll after Back and resize. | Audit 800×600, 1024×600 and larger eligible workspaces and supported alternative families. | The active-label fit and whether the current continuation cue reveals complete rows cannot be established from the unselected idle images.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/coordinate-systems.yaml 11 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/coordinate-systems.yaml 11 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/coordinate-systems.yaml 15 0.0 x 6.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/coordinate-systems.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #coordinate-systems-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-systems-2-1). Historic evidence; reconcile actual current revision before acting.

Nine origins at a glance: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Make the coordinate selector easier to scan and keep the final G59.3 choice visible on the square and 144p panels. Tighten row spacing before reducing touch height, center the large three-column tiles, and let portrait rows use the empty space above Back and Stop. Keep round lists left-aligned and scrollable. Center the short state and pair Progress with its value in the large interface. The 144p compromise uses 20-pixel rows. Unpictured variants and focus reveal require render verification. The narrow portrait and larger round headers lack a symbol, which needs a structural edit. Check the clipped vertical titles and rail continuity with companion frames. Review Universal Large eligibility against the requested threshold above 800 × 600, separately from the generator minimum of 600 × 400.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../docs/research/screen-reviews/universal-large/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

# Work coordinate systems Historical compact browser first frame at 256×144 (JPEG `fadc0ed8083bd4430591bd287ebd306b5abdc79278b30f51b69625c24c34d355`). Work origins and the first G54 action fit. The remaining systems continue in the scrolling viewport. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4c151543b877811a9ece522439b3a3b5062dd1f91cb0b6e3989d1d961ccc1442`). The Work origins card and G54 destination are readable. The historical header abbreviates before coordinate systems and G55 enters at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `9cf132046ea5251609d6a11a2d26b0c592da50a056862fb071b31d278578e52b` for universal-large. The Work origins guidance and all six coordinate system links fit beside the status sidebar. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
