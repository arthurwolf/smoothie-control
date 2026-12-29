# Media setup — screen design history

**Source:** [media.yaml](media.yaml) · ID `universal-large-media` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7f09f6499757ea122ab467fd7919cbad2122e966d589cf5e3deb941d571f35c9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of plotter media tasks (loading, pen, overrides, files, origin).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (29), `container` (27), `button` (24), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Media setup`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Align media`, `Pen setup`, `Inspect drawing origin`, `Select work system`, `Drawing speed`, `Choose plot`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Review before start] Review job > [Media setup] Media setup

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `media-load.yaml`, `pen.yaml`, `coordinate-systems.yaml`, `work-offset.yaml`, `override-overview.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job-review.md](job-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1633/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3309/−711).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+681/−3777).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+160/−110).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+341/−174).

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

Catalogue case 330. At 800×480 five of six navigation rows fit; Choose plot is below the fold. The 360 grid genuinely clips Inspect drawing origin, Select work system and Drawing speed inside their own cells, unlike the 640×172 bar's legitimate continuation below Align media and Pen setup. The micro view shows no task choices. The two origin-related destinations must remain distinguishable: inspection opens coordinate-systems.yaml, while selection opens work-offset.yaml. Drawing speed opens a feed override and Choose plot opens a picker, not playback. Proposal 1: panel · accept | n22–n27 | Use a plain wrapping panel with small gaps, measured minimum widths and equal peer growth. At 800×480 trial two columns by three rows only if Inspect drawing origin and Select work system fit completely; otherwise fit six full-width rows by reducing surplus height, not hit minima. On 360 use full-width rows when the two-column captions clip. Recheck the pinned Pen setup font against its peers. | Makes Choose plot easier to find while preserving the distinction between origin inspection and selection; narrower roots may scroll more. Proposal 2: scroll_area · revise | Media setup | Retain one vertical scroll owner only for overflowing content. Use a labeled fill scroll_area with a content-sized set of nonshrinking rows, fade false where the runtime provides its own cue, and enough trailing inset for full focus reveal. Keep shell exits outside and ensure compact layouts begin with Media setup choices. | The gradient in scroll_area is a fixed 20 px visual overlay, not proof of an accessible scrollbar. It can aggravate the already obscured final row and is unnecessary in a fitting wide grid. Checks/uncertainties: Compare a measured three-row wide grid with six equal full-width rows. Require both origin names and Drawing speed to fit, including translated variants, fixed Pen setup sizing and key hints. Prefer the full-width round list over the current clipped grid. | Check plotter true and false, removal of both conditional links and no blank cells. Preserve media-load.yaml, pen.yaml, coordinate-systems.yaml, work-offset.yaml, override-overview.yaml with override=feed and jobs.yaml with file_mode=pick. | Exercise touch drags, wheel, keyboard, encoder, joystick and two-button traversal through Choose plot, return, resize, selected-file retention and job-review context invalidation if the selection changed. | Confirm no request occurs from these links; assess the large workspace's eligibility independently of the supplied compact roots. | The full list, filtered profile and long translated layouts are not shown. A dropdown or tabs would hide distinct existing routes and introduce local state without solving label fit.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/media.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/media.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/media.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/media.yaml 11 0.0 x 8.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/media.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #media-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#media-3-1). Historic evidence; reconcile actual current revision before acting.

Keep Choose plot in sight: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The final setup action disappears below the square display and is clipped on the large split panel. Tighter spacing and modestly smaller minimum heights give all five actions a chance to fit while retaining scrolling. Taller portrait displays can use their spare height for equal, larger touch targets. On wide panels, let buttons fill their rows and center the icon-label groups so Choose plot reads as the final full-width action. Match the short landscape rows to their buttons to prevent overlap. Keep the round layout and smallest landscape grid unchanged. The narrow portrait title lacks an icon, which cannot be added through presentation fields. Unpictured roots and larger sizes need render verification. Check Universal Large eligibility above 800 × 600 separately from the generator minimum of 600 × 400, and compare companion destinations for rail stability.

### Existing Markdown review (recorded at earlier revision) — media.md
Source: [media.md](../../../docs/research/screen-reviews/universal-large/media.md). Historic evidence; reconcile actual current revision before acting.

# Media Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Round browser initial frame at 360×360 (JPEG `1283c17fc3ed147b5829e95c0333cbf39bb9094909203adf05ecc9eaa694936c`). Media setup and the visible choices fit; the footer stays visible. This capture predates the shared title and scroll-indicator repairs. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../universal-small/media.md#historical-compact-browser-followup). No control was activated. JPEG SHA-256 `c7f0866aae260492e5566596cb6266f2db307b9dbc1474e796605ca9f0950076`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `0e8fe467fe7041bacb2feef7191aa955a83a5f691b85cea3ed3802eca5388420` for universal-large. All five media setup links and both footer actions fit. The status sidebar is visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
