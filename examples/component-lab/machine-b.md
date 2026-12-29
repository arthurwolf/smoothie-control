# machine-b — screen design history

**Source:** [machine-b.yaml](machine-b.yaml) · ID `machine_b_lab` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `74b5ec7c566c361a33b2d9552664fd2be9a92a8e8738163ac143c4f19ab2f33e` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen for machine status, connectivity and console controls.

- Root kind: `container`.
- Component/node kinds in current source: `container` (2), `clock` (1), `console_log` (1), `network_status` (1), `power_status` (1), `sd_status` (1), `set_state` (1), `time_remaining` (1), `wifi_status` (1).
- Current visible labels from authored roots (sample, not a render): `Left`, `Machine link`, `Shop Wi-Fi`, `SD`, `PSU`, `Shop clock`, `ok
X:120.5 Y:80.2 Z:12.4
ok T:21.4 /0.0 B:20.9 /0.0`, `Terminal`, `Position`, `Temps`.
- Addressable binding references (sample): `session.time_left ?? 3909`, `session.time_done ?? 1800`, `session.finish_time ?? '14:35'`, `session.link ?? 'connected'`, `session.ssid ?? 'workshop'`, `session.rssi ?? -58`, `session.card ?? 'ready'`, `session.card_used ?? 37`, `session.supply_voltage ?? 24.1`, `session.supply_current ?? 3.25`, `session.time ?? '14:35'`, `session.date ?? '2026-10-14'`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- No route: standalone developer test screen, not part of any interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `7df5d5ff` · Add component library and UI manual with screenshot galleries (+256/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+258/−247).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `d9762cf8` · Archive 39 machine components and refresh the active registry, control fixtures and manual (+2/−211).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-10-15 · User request, Codex 01a13c80-effe-7a60-8842-650d36a662fc item item-281: - **Example file edited:** I edited `examples/component-lab/machine-b.yaml`. The console_log `line_1..3` bindings no longer exist, so the 084 lab-decode test failed. I replaced them with a literal `text:` value.
- 2026-10-15 · User request, Codex 01a13c80-effe-7a60-8842-650d36a662fc item item-369: - It also edited `examples/component-lab/machine-b.yaml`.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence

No exact source-mapped review found in this pass. This is not a claim the screen was never reviewed. Check the project review index and the shared target, if one exists.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
