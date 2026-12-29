# Interface preferences — screen design history

**Source:** [preferences.yaml](preferences.yaml) · ID `universal-preferences` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ddb0541f6ddc0a369d8b84ca63a63fb6ef769a59a71df3a9ca1a5cc7661c80b4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Interface preferences such as the jog step and a feedback tone test.

- Route alias: `examples/shared-screens/machine-v1/preferences.yaml` · [preferences.md](../../shared-screens/machine-v1/preferences.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Exact preset] Interface preferences
- Machine dashboard > [Settings] Settings and information > [Interface preferences] Interface preferences

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+882/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−888).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−1).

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

3.49-inch bar, landscape universal/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-24
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-24). Historic evidence; reconcile actual current revision before acting.

Interface preferences: Interface preferences opens with jog-step choices and shows the selected step in millimetres. Session transcript line 68017. Interface preferences puts the jog-step choices first and shows the selected step in millimetres. Before route examples/interface-sets/universal/preferences.yaml · source SHA-256 718aca23d5a119e614eda7a53d2f18411746f0ce22f4c7d1fbf83afe3808f29c After route examples/interface-sets/universal/preferences.yaml · source SHA-256 cb3f77f27e39225a2c6c5dece8f7bd00b627cc14b2d97b6f2437f10e2df688fd Selected rendered-source diff

### Historical comparison or proposal — panel-design-study.html #s26
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s26). Historic evidence; reconcile actual current revision before acting.

Interface preferences: The current step has more weight. The four presets grow into the available height and a speaker identifies the separate sound test.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/universal/preferences.md). Historic evidence; reconcile actual current revision before acting.

# Preferences Source is `examples/interface-sets/universal/preferences.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `29cb06ef1c5b66bd914aa815ea0e725eb25a2af4a1a0ec641b4b00ee20f60372`). Both explanatory cards are readable. The historical first preset key hint touches 0.01. See the [shared hint findings](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `387fcc4a49fc14fe420c7d616ddcaeae2a0e7b11ae6717a30387bdd9caa00b79`. The advisory, four concise presets and selected value fit. Historical desktop Universal browser replay JPEG SHA-256 `d631e897b2e9f773c2128fc323f216c46df2d459200edd91c5375f2489578685`. Step choices, current value and feedback action fit.

Related proposals on resolved shared body: [preferences.md](../../shared-screens/machine-v1/preferences.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
