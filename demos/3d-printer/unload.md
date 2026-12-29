# Unload filament — screen design history

**Source:** [unload.yaml](unload.yaml) · ID `unload` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `69f34848a282184c82b9c70afbae3e5843b7308a815cd000a040f5047366d5a4` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Old name that forwards straight to filament-guide.yaml (operation = unload, return_path = history); the routes shown lead to that screen. Demo step-by-step screen for loading or unloading filament (chosen by parameter).

- Route alias: `demos/3d-printer/filament-guide.yaml` · [filament-guide.md](filament-guide.md).
- Argument overrides: `{"operation": "unload", "return_path": "history"}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer status > [Paused] Print paused > [Change filament] Filament > [Load filament] Filament guide
- Printer status > [Settings] Printer settings > [Extrusion settings] Extrusion settings > [Load filament] Filament guide

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+534/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+3/−531).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+7/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Existing Markdown review (recorded at earlier revision) — unload.md
Source: [unload.md](../../docs/research/screen-reviews/demo/unload.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Unload alias Reviewed the initial 172×640 rectangular frame by opening `demos/3d-printer/unload.yaml` with the historical Linux headless renderer. `operation=unload` selects `filament-guide.yaml`. The capture required two source reads with zero read or asset errors. [Capture provenance](compact-scroll-instruction.md). Scene PNG SHA-256: `ce240ad5a1af33d26f4d2f272fa89836a0a3e93daf47d89e8eefc9b7bdd92b14`. The heading and instruction sequence match unload. The primary action wraps to two readable lines. Return to filament runs close to the button edge. Current native build, alternate viewports, input interaction and physical panel evidence remain pending. Direct entry through the unload alias passed keyboard replay on all 20 profiles with the bundled engine. Completion updates filament and session status and announces the result. Return opens Filament. The [filament guide review](filament-guide.md#direct-entry-with-no-job) records the missing-status regression and remaining host checks.

Related proposals on resolved shared body: [filament-guide.md](filament-guide.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
