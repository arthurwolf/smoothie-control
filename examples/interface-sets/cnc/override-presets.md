# Override presets — screen design history

**Source:** [override-presets.yaml](override-presets.yaml) · ID `cnc-override-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `1d97c1873c85bdd2e05dda47dc0ce9789c53a908b3299adf631912dc8559e09f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap preset percentages for one override (chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/overrides/without-extruder/override-presets.yaml` · [override-presets.md](../../shared-screens/machine-v1/overrides/without-extruder/override-presets.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Tune] Tune job > [Presets] Override presets
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Presets] Override presets

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2305/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4713/−793).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−6213).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch cnc/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — panel-random-check.html #s2
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s2). Historic evidence; reconcile actual current revision before acting.

Feed presets: Identical · 0 pixels changed (0.00%) The five presets, draft and review action occupy exactly the same space.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../docs/research/screen-reviews/cnc/override-presets.md). Historic evidence; reconcile actual current revision before acting.

# CNC Override Presets Reviewed the historical initial browser previews in the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [capture matrix](browser-capture-matrix.md). The compact five-button strip wraps digits onto separate lines, making the requested values harder to read. Round wraps percent signs under the numbers and puts the final preset on another row. The review action and requested readout are present. No override was issued. See the [shared findings](../shared-causes.md). Current renders, alternate themes, editors, and physical behavior remain open where applicable. The [shared numeric preset repair](../host/numeric-preset-fit.md) records the current implementation and verification evidence.

Related proposals on resolved shared body: [override-presets.md](../../shared-screens/machine-v1/overrides/without-extruder/override-presets.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
