# Move Z — screen design history

**Source:** [move-z.yaml](move-z.yaml) · ID `move-z` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `07f85e254dff8dcf9721a6aa30016fd6a8ea24cd44a81fb8006cada00f50a18b` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Old name that forwards straight to demo-move-axis.yaml (axis = z, return_path = history); the routes shown lead to that screen. Demo printer screen for moving one axis (given as a parameter) in exact steps. No machine commands are sent.

- Route alias: `demos/3d-printer/demo-move-axis.yaml` · [demo-move-axis.md](demo-move-axis.md).
- Argument overrides: `{"axis": "z", "return_path": "history"}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Move axes] Move axes > [Move X] Move axis

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+568/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+3/−565).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+6/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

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


### Existing Markdown review (recorded at earlier revision) — move-z.md
Source: [move-z.md](../../docs/research/screen-reviews/demo/move-z.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Move z alias Reviewed the initial 172×640 rectangular frame by opening `demos/3d-printer/move-z.yaml` with the historical Linux headless renderer. `axis=z` selects `demo-move-axis.yaml`. The capture required two source reads with zero read or asset errors. [Capture provenance](compact-scroll-instruction.md). Scene PNG SHA-256: `84c60fa0a0a55da2accee7f247bb9650fc60e049a0e964f433b58bcc053ae1d8`. The heading and Simulate home action show axis Z. The local zero appears against the upper-left field border. The text explicitly says the demo issues no motion or command. Current native build, alternate viewports, input interaction and physical panel evidence remain pending.

Related proposals on resolved shared body: [demo-move-axis.md](demo-move-axis.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
