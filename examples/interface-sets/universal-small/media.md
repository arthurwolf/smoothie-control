# Media setup — screen design history

**Source:** [media.yaml](media.yaml) · ID `universal-small-media` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0625456e08edfee298350519873bf6c0b2b248f24d78608181a94c744d4428d8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of plotter media tasks (loading, pen, overrides, files, origin).

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `navigate` (42), `container` (38), `back` (6), `text` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Media setup`, `Align media`, `Pen setup`, `Inspect drawing origin`, `Select work system`, `Drawing speed`, `Choose plot`, `Back`, `Stop`, `Work system`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Files] Files > [Review] Review job > [Media setup] Media setup

Outgoing authored navigation targets (sample): `media-load.yaml`, `pen.yaml`, `coordinate-systems.yaml`, `work-offset.yaml`, `override-overview.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job-review.md](job-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1161/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2787/−347).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+330/−2280).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+25/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+11/−10).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+516/−286).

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

Catalogue case 420. The six-way Media setup menu is effective on 800×480: two columns, three rows, and distinct inspection and selection routes. The 360 single column fits all six. At 256×144 Inspect drawing… visibly loses its distinguishing noun, and Work system is a shorter label for selection. The 640×172 three-column grid fits but leaves small captions against tall surfaces. Its first two actions depend on plotter eligibility; the other four are independent. The current subject is navigation, not an editor, a single-choice picker or a sequence. A static menu_link would impose a 48 px row, fixed icon/marker and nonbindable text, losing useful compact geometry. Proposal 1: panel · revise | n6–n11 | Use the existing grid where effective. For 800 and 256 use two measured columns; at 640 use three for six links and compare two for four. Use explicit row stacks or measured panel wrapping with visible-only minima and nonshrinking button targets. On 256 prefer Inspect origin and Select system if they fit, with full accessible names. Center tall groups on the bar and retain scan-aligned round rows. Keep the plotter predicates and original order untouched. | A wrapping panel has no column-count property. Zero basis without a measured width/minimum can place an unintended number of cells in a line, and a four-item filtered bar can produce an oversized solitary last entry. The legacy compact Work system caption does not explicitly say selection. Proposal 2: scroll_area · accept | Media setup action grid | For layouts failing measured caption or hit-area minima, use one vertical fill viewport containing complete rows, with an affordance and permanent external exits. Do not nest it in an already scrolling panel. Maintain row-major focus across filtered items. | Keeps full route names and targets readable when even concise text will not fit, at the cost of scrolling only where necessary. Checks/uncertainties: Verify the actual variant-specific nodes by destination and ID; the compact Work system node is not necessarily the same numbered node as the wide inspection action. Test plotter true, false and flag changes with a focused item. | Compare all four sizes at cutovers, long translations, mirrored layout, native key hints and light/dark themes. Inspect every button's full label, especially Inspect origin, and use full-width scrollable rows rather than shrinking if it fails. | Verify pushes to media-load.yaml, pen.yaml, coordinate-systems.yaml, work-offset.yaml, override-overview.yaml with feed and jobs.yaml with pick. No automatic selection, job start or coordinate request. Check touchscreen, rotary, joystick, keyboard and two-button selection and return through job review. | Only the six-link simulation is visible; the four-link reflow, actual parent layout, minimum physical hit size and restoration of the prior reviewed file after a new picker visit are not evidenced.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/media.yaml 7 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/media.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/media.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/media.yaml 2 53.6 x 3.8

### Historical comparison or proposal — screen-layout-trials.html #saved48
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved48). Historic evidence; reconcile actual current revision before acting.

Media setup: Increase the short row labels while keeping the five destinations visible on a compact panel.

### Existing Markdown review (recorded at earlier revision) — media.md
Source: [media.md](../../../docs/research/screen-reviews/universal-small/media.md). Historic evidence; reconcile actual current revision before acting.

# Media Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Round browser initial frame at 360×360 (JPEG `b14f017976504bc9e860b350a02afbeae750d046d862dbcbd2cc618514e3e8d5`). Media setup and the visible choices fit; the footer stays visible. This capture predates the shared title and scroll-indicator repairs. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. Five media setup destinations fit above the fixed footer. No control was activated. JPEG SHA-256 `c7f0866aae260492e5566596cb6266f2db307b9dbc1474e796605ca9f0950076`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2c88c3e0c9caa56fe3203659a7011cf91928fe694580fca3896f473dfdf8373d` for universal-small. All five media setup links and both footer actions fit. The body takes the full width. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
