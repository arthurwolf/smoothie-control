# machine-a — screen design history

**Source:** [machine-a.yaml](machine-a.yaml) · ID `machine_a_lab` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `123e00fe08da5424abb7d4c9c8ffed8c587f3f8d394f9c5f577ef986dff0a522` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen for machine components such as temperature, mesh and jog controls.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (4), `text` (3), `container` (2), `axis_pad` (1), `joystick` (1), `leveling_heatmap` (1), `temperature_graph` (1), `temperature_view` (1), `z_control` (1).
- Current visible labels from authored roots (sample, not a render): `Temperature`, `Bed`, `Bed temperature`, `Bed temperature history`, `Position`, `Bed leveling mesh of seven by five points`, `Jogging`, `XY jog pad for the table`, `Fine joystick`, `Z axis control with a floor`.
- Addressable binding references (sample): `screen.bed_target`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- No route: standalone developer test screen, not part of any interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `7df5d5ff` · Add component library and UI manual with screenshot galleries (+679/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+515/−501).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `d9762cf8` · Archive 39 machine components and refresh the active registry, control fixtures and manual (+1/−354).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/component-lab/machine-a.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence

No exact source-mapped review found in this pass. This is not a claim the screen was never reviewed. Check the project review index and the shared target, if one exists.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
