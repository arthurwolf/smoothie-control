# navdata — screen design history

**Source:** [navdata.yaml](navdata.yaml) · ID `navigation_lab` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `38f271c2e78c030e1e0bb20d28baa9d43302d2427064e7f3c8ad11324b12814b` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen for navigation components such as tabs and accordions.

- Root kind: `container`.
- Component/node kinds in current source: `label` (20), `set_state` (11), `text` (4), `accordion` (1), `app_bar` (1), `breadcrumbs` (1), `carousel` (1), `container` (1), `page_indicator` (1), `pagination` (1), `scroll_area` (1), `stepper` (1), `tabs` (1), `timeline` (1), `tree_view` (1), `wizard` (1).
- Current visible labels from authored roots (sample, not a render): `Navigation lab`, `Navigation lab bar`, `Navigation lab content`, `Tabs`, `Status`, `Temps`, `Motion`, `Printer views`, `Idle`, `Hotend 215 °C`, `X 120 Y 80`, `Accordion`, `Heating`, `Network`, `Settings groups`, `Speed 120 mm/s`.
- Addressable binding references (sample): `screen.quick_start_slide`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- No route: standalone developer test screen, not part of any interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `7df5d5ff` · Add component library and UI manual with screenshot galleries (+222/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+11/−4).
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
