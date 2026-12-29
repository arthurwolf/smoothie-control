# Drawing preparation — screen design history

**Source:** [drawing-preflight.yaml](drawing-preflight.yaml) · ID `universal-large-drawing-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5c7a5dbd678a51a3895122ad51133c47b46ccfda70b6114ef95c2ea1d5eef123` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a pen plotter job, covering media, pen, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (26), `container` (24), `button` (21), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Drawing preparation`, `Machine type not detected`, `Detect machine`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Media`, `Pen`, `Drawing origin`, `Choose file`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Drawing preparation
- Universal workspace > [Tasks] Choose operation > [Plotting] Drawing preparation
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Drawing preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `media-load.yaml`, `pen.yaml`, `coordinate-systems.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2129/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3463/−1059).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+622/−4085).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+129/−63).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+210/−21).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 303. At 800×480 four centered icon-and-caption links already fill the right pane cleanly. On the 360 circle Choose file is partially visible at the scroll edge; on 640×172 only Media is fully exposed. At 256×144 State and File supplant the preparation task. Media and Pen depend on the plotter flag whereas Drawing origin and Choose file do not. This is a menu with last-viewed session state, not a mandatory four-step sequence or evidence of setup completion. Proposal 1: panel · accept | n22–n25 | Use a plain wrapping two-column panel for the four visible preparation links, with equal growth and minimum target widths. Center each symbol/caption as one group; measure Drawing origin and Choose file across all peers. If plotter controls are filtered, reflow the remaining two without blank cells; use full-width rows if translated labels require them. | Exposes the full preparation choice sooner than four tall strips, without claiming a required sequence. Proposal 2: alert · revise | prepare-machine-unknown, prepare-detect | Use a small nonclosable warning with bindings.text for waiting/loading/error and action_text Detect machine, events.action pushing discovery.yaml, only if the expanded button fits and remains independently focusable. Otherwise retain prepare-detect beside the warning. Preserve both existing plotter predicates and unrestricted links. | An alert's action is a text button beneath the message, with no guaranteed 44 px minimum or inherited button icon. The literal action_text is limited to 16 characters. Proposal 3: scroll_area · revise | n22–n25, prepare-detect | Use a single labeled vertical scroll_area only on overflowing roots. Inside it use nonshrinking measured rows or a content-sized wrapping stack, with no additional scroll owner. Preserve shell exits and ensure the last Choose file row clears the continuation cue. | A wrapping panel with overflow scroll scrolls along its main axis; a row-wrapping panel should not own the vertical task scroll. Checks/uncertainties: Compare the unchanged wide column with the proposed two-column alternative; retain the former if its longer labels, touch bounds or focus order are better. Check the real top and bottom chords and both bar orientations. | Exercise ready plotter, mixed, nonplotter, loading and error profiles. Media pushes media-load.yaml, Pen pushes pen.yaml, Drawing origin pushes coordinate-systems.yaml and Choose file pushes jobs.yaml with file_mode=pick; no job start. | Verify session.last_preparation retains plotter:session_id:connection_epoch at the original lifecycle point. Check all three callers, discovery detours, touch scrolling, physical offscreen focus, resize and Back. | The selected profile, actual filtered arrangement and delivery-free navigation have not been exercised. Compact eligibility and the requested larger rectangular workspace boundary remain separate issues.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/drawing-preflight.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/drawing-preflight.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/drawing-preflight.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/drawing-preflight.yaml 10 0.0 x 17.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/drawing-preflight.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-03
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-03). Historic evidence; reconcile actual current revision before acting.

Drawing preparation: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #drawing-preflight-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#drawing-preflight-3-1). Historic evidence; reconcile actual current revision before acting.

Give drawing setup a compact job dashboard: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Drawing preparation is a choice between four peer setup actions, with Back and Stop always available. On Universal Large, place State and Progress beside their live values to recover vertical space for job navigation while keeping the filename on its own full-width line. On the narrow portrait display, use the generous tile height for stacked symbols and larger exits. On the long landscape bar, center the four action groups and enlarge their lettering while retaining the right exit rail. Give the shortest rectangular display clearer separation below the title and above the exits. Preserve the balanced square, normal panel and round layouts. The narrow portrait title lacks a symbol and cannot gain one through presentation edits. Unpictured compact rectangular and round variants remain unverified, particularly round-edge key hints. Check companion frames for rail movement, long job names and populated running states. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Drawing preparation: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — drawing-preflight.md
Source: [drawing-preflight.md](../../../docs/research/screen-reviews/universal-large/drawing-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Drawing preflight Source is `examples/interface-sets/universal-large/drawing-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `9680eff20092dae1bfe12976cb9fb145dca8fb478b161500804ee03f74402a81`). The historical title truncates. Setup and Media fit, with Pen at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `a7b061be6a86bcbe61541b1166c0571826c3eb62cb3eb47c975c2e7b6a667866` for universal-large. The media alignment and drawing-origin guidance and first preparation card fit. Later steps start below the scroll cue. The historical heading repeats in the body. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `58ce0850651f5d149e8e1e040957f490a181e94c5c2f12ea6c98417446955d3e` for universal-large. The alignment guidance, Media, Pen and Origin steps and four destination links fit. The historical title repeats. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B18
Actual synthetic static review at 360×360: Universal-large round drawing preparation clips Choose file behind the footer; Home is visibly overlapped by its icon and Stop text wraps into a vertical fragment. This is a concrete layout regression, not an assertion about action reachability. High priority: reproduce footer bounds and actual scroll, then stage same-size compact navigation using correct round footer variants and verify multiple sizes. See docs/research/shift-notes.html#ref-R12-B18.
