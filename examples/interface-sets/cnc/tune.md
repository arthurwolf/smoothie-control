# Tune job — screen design history

**Source:** [tune.yaml](tune.yaml) · ID `cnc-tune` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a7a6ce59aebc349edc29704bfdd8eca5efefb073ce19f6d08246d2df2a2c063e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Adjust a running job (feed, flow or laser overrides, temperatures, fan, live Z).

- Route alias: `examples/shared-screens/machine-v1/common/tune.yaml` · [tune.md](../../shared-screens/machine-v1/common/tune.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Tune] Tune job

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2568/−444).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3082).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/tune.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/tune.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/tune.yaml 5 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/tune.yaml 4 9.5 x 3.7

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../docs/research/screen-reviews/cnc/tune.md). Historic evidence; reconcile actual current revision before acting.

# CNC Running adjustments Historical default-theme browser replay of `tune.yaml` with the synthetic profile. The [capture matrix](browser-capture-matrix-2.md) records the 256×144, 360×360 round and 1280×720 evidence. Feed override and Extrusion flow each appear twice. The paired labels lead to distinct overview and numeric editor routes, so visual repetition makes the operator guess the destination. Both routes should have distinct captions. Round also truncates the heading. Additional themes, native rendering and physical input remain open. ## Shared generator repair The generator now calls the numeric editor links Adjust feed %, Adjust flow % and Adjust laser %. The overview links retain Feed override, Extrusion flow and Laser power scale. All 11 consumers were regenerated. A parsed comparison found exactly 102 editor link labels and their accessible equivalents changed. Targets, arguments, enabled/visible conditions and IDs stayed identical. Both routes remain independently reachable. Replay the browser qualification harness from build receipt `c9ba73d59b204e04811b52e8f43fbb1d`, swapping in the current generated `tune.yaml` for CNC, Laser and Universal. Set Preview to the synthetic capability-rich profile. All nine candidate renders had distinct button labels. In each case, focus and activate the two Feed links and confirm they arrive at the numeric editor and the overview respectively. Only navigation was exercised. The current round title comes from the separate [standard title repair](../host/round-header-fit.md). The Laser 360×360 scene PNG changed from `5a31c05f2335c97cc969846b6dedba969ca54fc55be1807e94f2f0256e5e939d` to `84a4801fc1e7028ffec04713220d3f900a913a2992a7a403f1733d60f28a8804`. All 55 packs compiled on the five target modes and passed file header and size readback, build receipt `c1eccfb6c43143be8e3011b0ddbdc444`. The other family renderings, other display modes and physical input remain open. ## Native rectangular and long-bar initial states Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings. | Viewport | Observation | PNG SHA-256 | | --- | --- | --- | | 600×450 | Both adjustment links and the footer fit. | `dec674a231250c0999712c917d1e026daadb390d38eff7ee6f51750103e8f7ba` | | 800×480 | Both adjustment links and the footer fit. | `2fcbbad2b798751e9253712fa329ca5cf6a1e53ea52ca6b397aaeeaecbac108d` | | 640×172 | Adjust feed is visible. The second link requires scrolling. | `b61c2d56ae29b1e66160b0af11c659f2785bf5921d76a778ce9b1327a99d563d` | | 172×640 | The title ellipsizes to “Running…”. Both links fit. | `ef97ac7b8fe4d6d3cc47032e365d546bffeac70f2f975b80e555a16b8a56016b` | A keyboard replay at 640×172 revealed the complete focused control. At 360×160 the bottom of the outline still clips. See the [short landscape boundary replay](../inventory/geometry-boundaries.md#focus-at-the-short-landscape-boundary) for the neighboring sizes.

Related proposals on resolved shared body: [tune.md](../../shared-screens/machine-v1/common/tune.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
