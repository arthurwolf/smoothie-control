# Readings and controls — screen design history

**Source:** [observation-center.yaml](observation-center.yaml) · ID `universal-observation-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ef5d780688a4abba2b23b63b210bed41707582767e721fa17f27c07414f368b8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of read-only machine observations (axes, temperature, fan, spindle, probe, configuration).

- Route alias: `examples/shared-screens/machine-v1/information/overview.yaml` · [overview.md](../../shared-screens/machine-v1/information/overview.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls
- Machine dashboard > [Settings] Settings and information > [Health] Machine health > [All observations] Readings and controls
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Readings and controls] Readings and controls

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+738/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−744).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−4).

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

2.41-inch universal/observation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/observation-center.yaml 8 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/observation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s25
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s25). Historic evidence; reconcile actual current revision before acting.

Observed machine state: A shorter axis label fits beside its icon without touching the opposite edge. The eye marks observation and the configuration label fits its column.

### Existing Markdown review (recorded at earlier revision) — observation-center.md
Source: [observation-center.md](../../../docs/research/screen-reviews/universal/observation-center.md). Historic evidence; reconcile actual current revision before acting.

# Observation center Source is `examples/interface-sets/universal/observation-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `70f23171db262f6f4043b11c524d559e7f4b02c02dafd578c4fc58e24fff9186`). The two-line title and first three links fit. The axis reference caption wraps cleanly. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `2e7d5497b7762123bc585d812d4045cd3d03bd237245d09fd998089cbfc75cb6`. Four destinations fit. Probe input begins at the scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `05c95b40e64e217d856da60e6c06763790b38d113861c71998dcd44324a7cc85`. All six observation destinations fit.

Related proposals on resolved shared body: [overview.md](../../shared-screens/machine-v1/information/overview.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
