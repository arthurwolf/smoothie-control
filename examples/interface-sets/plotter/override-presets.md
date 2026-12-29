# Override presets — screen design history

**Source:** [override-presets.yaml](override-presets.yaml) · ID `plotter-override-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `226640b74aa0b8a069bba2fe1748416c157f05d2c472849c6a61464dcdd9fe51` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap preset percentages for one override (chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/overrides/without-extruder/override-presets.yaml` · [override-presets.md](../../shared-screens/machine-v1/overrides/without-extruder/override-presets.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Plot workflow > [Job] Job > [Tune] Tune job > [Presets] Override presets
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Presets] Override presets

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

2.41-inch plotter/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch plotter/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — screen-layout-trials.html #saved27
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved27). Historic evidence; reconcile actual current revision before acting.

Feed presets: The percentages and draft label were small compared with the blank area. Enlarge the numbers and center the review link.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../docs/research/screen-reviews/plotter/override-presets.md). Historic evidence; reconcile actual current revision before acting.

# Feed % presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c61079c13cb99621969ed95c7b1a5d07463ffe8b071bb71b28843c917fbb32b2`). The historical five-button row breaks every percent sign onto another line and the first hint competes with its text. Review and apply is a separate destination. Recheck the [shared numeric preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-presets.md#browser-initial-256144-compact). SHA-256 `27704381bf919822cf4c5d1162c0840490e8e1a094607a9cfdaaf46265c5cdc3`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-presets.md#browser-initial-1280720-desktop). SHA-256 `8213d681e4f1cc83216489f4f4409dac585b7cd408372465b811f8868de24397`. Alternate states and interaction require separate evidence.

Related proposals on resolved shared body: [override-presets.md](../../shared-screens/machine-v1/overrides/without-extruder/override-presets.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
