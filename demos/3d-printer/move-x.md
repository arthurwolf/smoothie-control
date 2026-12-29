# Move X — screen design history

**Source:** [move-x.yaml](move-x.yaml) · ID `move-x` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f4f7c8f4f718337bd99e64326fa3e172731edab7343035c597cff129048160b2` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Old name that forwards straight to demo-move-axis.yaml (axis = x, return_path = history); the routes shown lead to that screen. Demo printer screen for moving one axis (given as a parameter) in exact steps. No machine commands are sent.

- Route alias: `demos/3d-printer/demo-move-axis.yaml` · [demo-move-axis.md](demo-move-axis.md).
- Argument overrides: `{"axis": "x", "return_path": "history"}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Move axes] Move axes > [Move X] Move axis

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+564/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+3/−561).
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


### Historical comparison or proposal — operator-screen-comparisons.html #comparison-31
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-31). Historic evidence; reconcile actual current revision before acting.

Move axis: The simulated X jog groups six immediate signed steps in two rows and keeps numeric entry or return to jogging in the footer. Session transcript line 5037. Compact printer-demo jog screens show the six steps in two rows, grouped by direction. Before route demos/3d-printer/move-x.yaml · source SHA-256 9f39a6fb4a3ae3e4bebac421451f263fdd58c858938005fd8f7eab61208e3fd5 After route demos/3d-printer/move-x.yaml · source SHA-256 4247844f3c0e94be34a3d0e9abd1c8c666f1504d99175c92c6e4af5bbce6037b Selected rendered-source diff

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-32
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-32). Historic evidence; reconcile actual current revision before acting.

Absolute move in the demo: The demo adds an XY work area and a numeric target editor reached on the first activation. The movement and reported position are simulated. Earlier workflow shown on Move axis . Session transcript line 5209. The printer demo's Absolute move screen opens numeric target entry on the first activation. Before route demos/3d-printer/move-x.yaml · source SHA-256 9f39a6fb4a3ae3e4bebac421451f263fdd58c858938005fd8f7eab61208e3fd5 After route demos/3d-printer/absolute-move.yaml · source SHA-256 f2072524b854d3657529b456245f71d95b6bb5531d70c9b85190ca4f02b9b76f

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-37
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-37). Historic evidence; reconcile actual current revision before acting.

Precise position in the demo: The demo has a compact exact-entry layout with a visible field. Axis selection leads back to the movement wheel. Earlier workflow shown on Move axis . Session transcript line 96332. The printer demonstration offers direct simulated exact-position entry from its movement wheel, with axis selection and return to the wheel; compact layouts keep the field visible and the wheel hint clear of movement labels. Before route demos/3d-printer/move-x.yaml · source SHA-256 9f39a6fb4a3ae3e4bebac421451f263fdd58c858938005fd8f7eab61208e3fd5 After route demos/3d-printer/demo-move-axis.yaml · source SHA-256 4247844f3c0e94be34a3d0e9abd1c8c666f1504d99175c92c6e4af5bbce6037b

### Existing Markdown review (recorded at earlier revision) — move-x.md
Source: [move-x.md](../../docs/research/screen-reviews/demo/move-x.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Move x alias Reviewed the initial 172×640 rectangular frame by opening `demos/3d-printer/move-x.yaml` with the historical Linux headless renderer. `axis=x` selects `demo-move-axis.yaml`. The capture required two source reads with zero read or asset errors. [Capture provenance](compact-scroll-instruction.md). Scene PNG SHA-256: `cf81fe826fa6e1f2a74846314084841f64ee6af222556db3ffeb253c3532e1ef`. The heading and Simulate home action show axis X. The local zero appears against the upper-left field border. The text explicitly says the demo issues no motion or command. Current native build, alternate viewports, input interaction and physical panel evidence remain pending.

Related proposals on resolved shared body: [demo-move-axis.md](demo-move-axis.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
