# Interface preferences — screen design history

**Source:** [preferences.yaml](preferences.yaml) · ID `laser-preferences` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `027ffb1be0500bdcccde6d809aad9df9faefaf5975aa8a78ccb684717e069d1d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Interface preferences such as the jog step and a feedback tone test.

- Route alias: `examples/shared-screens/machine-v1/preferences.yaml` · [preferences.md](../../shared-screens/machine-v1/preferences.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Move] Manual movement > [Exact preset] Interface preferences
- Laser workflow > [Settings] Settings and information > [Interface preferences] Interface preferences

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

3.49-inch bar, landscape laser/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/preferences.yaml 6 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/laser/preferences.md). Historic evidence; reconcile actual current revision before acting.

# Preferences Source is `examples/interface-sets/laser/preferences.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `afc84476226e73c5f761729818f98fba9cafcda9f54fc5757a3091c01a42705e`). The historical title truncates. Both explanations and four presets are visible. The first hint touches text and the units wrap. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `b68bf4e5d20c0aaa4305fdc1f3a159102c65dce771b3356c40c80dd2a03e6d58` for laser. The initial viewport is byte-identical to the frame documented in the [marlin preferences review](../marlin/preferences.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `aed06f2b102887d3380bbf959da818c9bc73e2710c10c9764e65e87bb6e2b450`. Historical compact jog presets wrap their units and the bottoms of the labels are clipped. The selected value remains readable. See the [shared numeric preset repair](../host/numeric-preset-fit.md).

Related proposals on resolved shared body: [preferences.md](../../shared-screens/machine-v1/preferences.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
