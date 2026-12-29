# More controls — screen design history

**Source:** [extensions.yaml](extensions.yaml) · ID `universal-large-extensions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8ea4bdbefbdc5aa5fbc7ad63606c6ae15ae0d0d490e0156224d782cc35a4c1df` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Catch-all menu of other tasks (status, jobs, preparation, motion, peripherals, tuning, settings).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (35), `button` (30), `container` (28), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `More controls`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `All tasks`, `Status`, `Files`, `Files on the controller`, `All preparation`, `Motion / offsets`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls
- Universal workspace > [Hotend] Heater presets > [Available tools] More controls
- Universal workspace > [Hotend] Heater presets > [Numeric setpoint] Output setpoint > [Available tools] More controls

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `workspace-guide.yaml`, `status.yaml`, `jobs.yaml`, `prepare.yaml`, `peripherals.yaml`, `tune.yaml`, `stop.yaml`.

Direct incoming source references (8, not a reachability claim): [fan.md](fan.md), [heater-presets.md](heater-presets.md), [operation-center.md](operation-center.md), [output-setpoint.md](output-setpoint.md), [override-adjust.md](override-adjust.md), [override-overview.md](override-overview.md), [override-presets.md](override-presets.md), [preflight-center.md](preflight-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1455/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2989/−490).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+192/−2759).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+115/−65).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+82/−16).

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

Catalogue case 304. More controls is a fixed navigation menu, not an editor or a set of configurable shortcuts. At 800×480 the first four destinations and most of Motion / offsets are visible; Installed peripherals, Tune and Settings require scrolling. At 360 the two-column cells visibly cut Motion / offsets and Installed peripherals inside their own surfaces, distinct from the final row legitimately crossing the scroll boundary. At 640×172 All tasks and Status fit together. At 256×144 the rail facts consume the available body instead of the first choices. Proposal 1: panel · accept | n22–n29 | Use two equal-width columns and four measured rows on roomy rectangular bodies. Size all eight button labels together, including Installed peripherals and Motion / offsets. Where this fails on round layouts, switch to full-width inline rows or measured multiline buttons with sufficient height, never an internal scrollbar. Keep original IDs, sequence and icons. | Shows more choices on wide panels and restores complete distinguishing names on circles, accepting real scrolling rather than clipped labels. Proposal 2: scroll_area · revise | n22–n29 | Keep a fitting grid in a measured non-scrolling parent. On overflow use one labeled vertical scroll_area with sizing fill and nonshrinking rows; use fade false with a separate runtime continuation cue. Keep Back/Home/Stop outside and place task links first wherever constrained layouts are actually retained. | A permanent default fade can obscure the final caption, while an unnecessary scrolling wrapper can prevent growing rows from using the available height. Checks/uncertainties: Check every push: workspace-guide.yaml, status.yaml, jobs.yaml, prepare.yaml, motion.yaml, peripherals.yaml, tune.yaml and settings.yaml. Preserve the distinction between Files and the rail Job, and between All tasks and All preparation. | Fit all eight peers together in both themes and mirrored text. Compare a 2×4 wide grid against the current column; use full-width round rows if multiline captions cannot fit without clipping or internal button scrolling. | Traverse to Tune and Settings by touch, wheel, keyboard, encoder, joystick and two-button input. Check initial focus, return position and resize from both heater fallback paths, retaining unsent drafts without issuing commands. | Confirm Universal Large eligibility above both dimensions of 800×600 and test the alternative family rather than compressing the sidebar. | The available-tools entry label differs from More controls. Whether it is an intentional generic fallback label needs caller review; the screenshots do not establish history restoration. A menu_link substitution would impose 48 px single-line ellipsized labels, so it is not a general fix for the long round captions.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/extensions.yaml 10 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/extensions.yaml 10 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/extensions.yaml 14 0.0 x 8.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/extensions.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-08
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-08). Historic evidence; reconcile actual current revision before acting.

More controls: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #extensions-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#extensions-2-1). Historic evidence; reconcile actual current revision before acting.

Give long destinations room to breathe: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The More controls menu should let users identify a destination immediately while keeping Back and Stop accessible. On the narrow portrait bar, turn each pair into two full-width rows, using the available height to recover truncated labels. On square displays, reduce the oversized gutters and use smaller inline typography for Installed peripherals. On the shortest landscape display, give that destination a little more width. Preserve the readable round list, normal panel grid and existing action rails. On Universal Large, place the progress value beside its percentage label and let destination buttons expand on tall displays. The narrow portrait title lacks a symbol, which requires a structural edit outside this patch. Unpictured compact round and shallow rectangular variants remain unverified. Check rail movement with companion destination frames, and review Universal Large eligibility against the requested threshold above 800 × 600, distinct from the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · More controls: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/universal-large/extensions.md). Historic evidence; reconcile actual current revision before acting.

# Extended Smoothie controls Historical compact browser first frame at 256×144 (JPEG `ac8a2b415670494c5ea1974c3f8fdcf1e09754797b1f40c11aeb4397c8b42e81`). Task library, Status, Jobs and All preparation fit. The old scroll marker crosses the clipped Motion / offsets link; see the [shared scroll-indicator repair](../host/shared-scroll-indicator.md). Historical round browser first frame at 360×360 (JPEG `0f5a69e0b6dac504c6d7b773da83632c8986756291ac97c700f093dc5e20aef5`). The heading reduces to “Extended…”. Only the first three full links are visible and the next link grazes the historical lower marker. Back and Stop remain separately visible. Interaction was not invoked in this capture. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0f5a69e0b6dac504c6d7b773da83632c8986756291ac97c700f093dc5e20aef5`). The first three navigation rows are distinct and fit. The historical title truncates after Extended and the next destination continues below the marker. Recheck the [shared round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `ecdd2ccc92a6b7ede68234cf0ac9cb2532dd0ba15956879fb2b3d619961f3055` for universal-large. All destinations fit. The historical body and footer both offer Stop. See the shared repair in the route note. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
