# input — screen design history

**Source:** [input.yaml](input.yaml) · ID `input_lab` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a17c7848d6e8411e41abb3b9f9e4ec592a19cc9360cd023d34f87b5f6ed033db` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen exercising input components such as selectors and buttons.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (20), `section` (6), `machine_request` (3), `set_output` (3), `container` (2), `app_bar` (1), `button_group` (1), `checkbox` (1), `color_picker` (1), `combobox` (1), `date_picker` (1), `dropdown_button` (1), `fab` (1), `hold_button` (1), `icon_button` (1), `keyboard` (1), `knob` (1), `listbox` (1).
- Current visible labels from authored roots (sample, not a render): `Input lab`, `Input lab bar`, `Input lab content`, `Buttons`, `Stop the job`, `Coolant`, `Jog step size`, `0.1`, `10`, `100`, `Print quality`, `Draft`, `Normal`, `Fine`, `Ultra`, `Download file`.
- Addressable binding references (sample): `session.stop_pending ?? false`, `!(machine.connection_state == 'connected')`, `coolant_enabled`, `jog_step_choice`, `quality_choice`, `test_fire_held`, `machine.connection_state != 'connected'`, `spindle_armed`, `heat_bed_first`, `display_unit`, `speed_profile_key`, `sound_enabled`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- No route: standalone developer test screen, not part of any interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `7df5d5ff` · Add component library and UI manual with screenshot galleries (+414/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+7/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `d9762cf8` · Archive 39 machine components and refresh the active registry, control fixtures and manual (+1/−1).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-09 · Session input (authorship unverified), Claude 32570fb3-b3d3-45e1-97cb-6bd73c243ff7 item 0baf8a47-d0df-451c-88b5-a333a280d713: - component-lab: examples/component-lab/input.yaml, machine-a.yaml;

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
