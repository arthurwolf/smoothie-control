# Tune job — screen design history

**Source:** [tune.yaml](tune.yaml) · ID `marlin-tune` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3df0e050d33e6dcc290ec0e56db90bb7c6165241c75054374717a0c6ccc2ed72` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Route alias: `examples/shared-screens/machine-v1/common/tune-alt.yaml` · [tune-alt.md](../../shared-screens/machine-v1/common/tune-alt.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Tune] Tune job
- Info screen > [Menu] Main > [Tune] Tune job
- Info screen > [Menu] Main > [Choose file] Files > [Current job] Job > [Tune] Tune job

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+924/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3761/−463).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+9/−4253).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/tune.yaml 7 33.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/tune.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/tune.yaml 9 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/tune.yaml 6 9.5 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-2
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-2). Historic evidence; reconcile actual current revision before acting.

Tune job: The tuning menu adds reported percentages to its override editor links, so the operator sees the current setting before opening an editor. Session transcript line 1672. Tune job shows current reported percentages on the corresponding override editor links. Before route examples/interface-sets/marlin/tune.yaml · source SHA-256 acc3b408189e4b9b47a841d7ae91095bde8329f2a6d10583a71186e0faf9b636 After route examples/interface-sets/marlin/tune.yaml · source SHA-256 4d5b766a23279d93009aaf3c736a8eba17d3159326d3c568200e313da0f27b05 Selected rendered-source diff

### Historical comparison or proposal — panel-random-check.html #s6
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s6). Historic evidence; reconcile actual current revision before acting.

Tune job: Detail · 397 pixels changed (0.17%) Fan and switch symbols distinguish two rows that previously shared the same arrow.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../docs/research/screen-reviews/marlin/tune.md). Historic evidence; reconcile actual current revision before acting.

# Tune Historical round browser first frame at 360×360 with the synthetic profile (JPEG `70caf05eac052d74b2f5d4ef5aeacae4b9506a3d3d287191b225a0a4b32a1ea3`). The historical title is truncated and the feed labels repeat. See the current label repair in [Shared causes](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2240f24b0bd20e2a138b62badb0486e6770e9ffdaedec372661ddb88b38b44e9` for marlin. The historical first four choices repeat Extrusion flow and Feed override. The [shared caption repair](../shared-causes.md) distinguishes the direct editors from the overview destinations. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e180e2cf50a454a4d8b3c53af730fe411107cf951bab35248a9e6bb044e5135a` for marlin. The running adjustments menu repeats labels in its historical capture. The next route starts at the scroll edge above Back and Stop. No control was activated.

Related proposals on resolved shared body: [tune-alt.md](../../shared-screens/machine-v1/common/tune-alt.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
