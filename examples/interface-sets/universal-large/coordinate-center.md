# Motion and coordinates — screen design history

**Source:** [coordinate-center.yaml](coordinate-center.yaml) · ID `universal-large-coordinate-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b596af18e8af66d92b152a81b0633387f2109107844730702a80f289b070e034` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu grouping everything about positioning, such as jogging, homing, axis readings, work coordinates and Z offset.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (26), `container` (24), `button` (21), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Motion and coordinates`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Jog X`, `Reference`, `Axis positions`, `Select work system`, `Home Z offset`, `Back`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `shared/machine-v1/motion/jog-axis.yaml`, `homing.yaml`, `work-offset.yaml`, `z-offset.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1135/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2232/−384).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+72/−1910).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+122/−72).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+104/−17).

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

Catalogue case 295. At 800×480 Motion and coordinates already displays five clear, evenly spaced scan rows beside a Settings-highlighted workspace rail. Jog X precedes Reference, Axis positions, Select work system and Home Z offset. The 360 circle shows four complete links and an overflow cue. At 640×172 only Jog X is fully visible; at 256×144 generic job facts displace every task link. The highlighted Settings origin and the separate Motion rail destination have different meanings. This is a navigation hub, not a jog pad. Proposal 1: panel · revise | n22–n26 | Retain the measured 800-style scan layout as a comparison control. On eligible rectangular workspaces use a plain panel only if it improves spacing, with direction:column, align:stretch, explicit small gap and zero-padding where already inset. Give visible children equal growth and usable minima. Preserve conditional Jog X and the pure-lathe X · Radial binding. Trial two columns only where supported width and label fitting justify them. | The current wide list is already balanced. panel adds an inner growing container and defaults to overflow:clip, with no demonstrated improvement. Short-grid optimization may target devices outside Universal Large eligibility. Proposal 2: scroll_area · revise | n6, n7, n8, n10, n22–n26 | Use exactly one labeled vertical fill viewport for genuine overflow with nonshrinking buttons, preserving the full Motion and coordinates identity where possible and fixed exits. Keep the current rail on eligible workspaces; resolve unsupported small family selection rather than repurposing the sidebar. | A scrolling panel and a nested vertical scroll_area would conflict. Shortening the title to Motion risks confusion with the distinct rail route. Checks/uncertainties: Audit family eligibility and alternatives at 800×600, 1024×600 and larger, including both boundary axes. Compare consecutive Job, Motion and Settings rail geometries and highlight behavior. | Test X present, absent and remapped, pure lathe versus hybrid. Verify shared jog-axis.yaml receives axis:x; Reference, Axis positions, work system and Z offset retain the exact local targets. No home, jog or coordinate request occurs on navigation. | Inspect actual selected IDs across variants, long translations, 18/26 overrides, normal-state surfaces, focus gutters and measured physical hit bounds. Test swipe, wheel, encoder, joystick, keyboard and two-button final-item reveal, Back and resize when Jog X disappears. | Keep job file provenance, validated progress and countdown separate from the task links. | Effective package selectors, genuine workspace renders, populated lathe profiles and final scroll behavior are absent.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/coordinate-center.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/coordinate-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/coordinate-center.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/coordinate-center.yaml 11 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/coordinate-center.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-26
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-26). Historic evidence; reconcile actual current revision before acting.

Motion and coordinates: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-large/coordinate-center.yaml · botify · 800 9.19 9.13 +0.7% 33

### Historical comparison or proposal — astra-screen-design.html #coordinate-center-6-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-center-6-1). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Motion and coordinates is a destination picker. Keep Jog, Reference axes, Axis positions and the work coordinate selector easy to distinguish, with Home Z offset visible where configured and Back and Stop fixed. Tighten the five-action square lists so the last destination clears the footer. Release the portrait height caps that leave nearly half the narrow display empty. On 144p and short rectangular variants, give Work coordinate system more horizontal space than its shorter neighbour. Center the icon and label together on large grid tiles, including the full-width offset action. Keep the clean round layouts, four-action square and landscape action rails unchanged. In Universal Large, compact the action gaps and place Progress beside its reading while retaining independent scrolling. The narrow portrait label may still truncate, and the unequal micro-panel columns need confirmation with the actual font. Unpictured roots, conditional states, focus reveal, rail continuity between destinations and the largest resolutions remain unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No navigation, readings or bindings change.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Motion and coordinates: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../docs/research/screen-reviews/universal-large/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

# Universal Large coordinate center ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/coordinate-center.md). SHA-256 `6e653421556344c91d131ae181d975aea3ce3300eeab8319020abd874a661d14`. Alternate states and interactions need separate evidence. ### Historical Universal Large round initial viewport Browser replay JPEG SHA-256 `9c4baa2106c18ad6c40672f0298611a1a2374e3ad3fcaa3cbcf7231a85d6d511` for universal-large. The title truncates to “Motion and…”. Jog increments, Machine reference and Coordinate systems fit above the scroll cue. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `5c2b5028de82935c967b5ccb9d76f2e6c4b9203fbbca038ee7651e6624d87905` for universal-large. All five Motion and coordinates links fit beside the status sidebar. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
