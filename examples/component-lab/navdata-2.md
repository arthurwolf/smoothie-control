# navdata-2 — screen design history

**Source:** [navdata-2.yaml](navdata-2.yaml) · ID `data_lab` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bfb4e4db406d97919fc421e3e6186681ab6598aa5d24e8ab667580fe05e74269` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen for data components such as tables and definition lists.

- Root kind: `container`.
- Component/node kinds in current source: `label` (10), `set_state` (2), `app_bar` (1), `bar_chart` (1), `container` (1), `data_table` (1), `definition_list` (1), `donut_chart` (1), `histogram` (1), `line_chart` (1), `pie_chart` (1), `progress_steps` (1), `scroll_area` (1), `table` (1), `timeline_chart` (1).
- Current visible labels from authored roots (sample, not a render): `Data lab`, `Data lab bar`, `Data lab content`, `Data table`, `Job`, `Time`, `State`, `Recent jobs`, `Table`, `Tool`, `Tool offsets in millimetres`, `Definition list`, `Firmware`, `Uptime`, `Bed`, `File`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- No route: standalone developer test screen, not part of any interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `7df5d5ff` · Add component library and UI manual with screenshot galleries (+225/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+7/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence

No exact source-mapped review found in this pass. This is not a claim the screen was never reviewed. Check the project review index and the shared target, if one exists.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
