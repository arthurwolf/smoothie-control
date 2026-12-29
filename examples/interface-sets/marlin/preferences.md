# Interface preferences — screen design history

**Source:** [preferences.yaml](preferences.yaml) · ID `marlin-preferences` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2fece3ff7ba7ad1892a14ba583d3931512234dd03b2be566ff98b561a8a46d7a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Interface preferences such as the jog step and a feedback tone test.

- Route alias: `examples/shared-screens/machine-v1/preferences.yaml` · [preferences.md](../../shared-screens/machine-v1/preferences.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Settings] Settings and information > [Interface preferences] Interface preferences
- Info screen > [Menu] Main > [Motion] Manual movement > [Exact preset] Interface preferences
- Info screen > [Menu] Main > [Configuration] Configuration > [UI preferences] Interface preferences

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+882/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−888).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+19/−0).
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

3.49-inch bar, landscape marlin/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/preferences.yaml 6 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/marlin/preferences.md). Historic evidence; reconcile actual current revision before acting.

# Interface preferences Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e5df604559dc8f61527ae7f0e00f63a6218f9429744d74267038bee674b478bb`). The historical header truncates and mm wraps onto its own line on each preset where the first key hint competes with the number. The two explanation blocks fit. Recheck the [shared title, hint and preset repairs](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. The session-local preferences and selected 0.1 reading fit. The 0.01 mm preset wraps and its key hint crowds the text. See the [shared preset findings](../shared-causes.md). No action was invoked. JPEG SHA-256 `b68bf4e5d20c0aaa4305fdc1f3a159102c65dce771b3356c40c80dd2a03e6d58`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `ff20c353e65b5b8d3bf3fcfcdfc459e4cff558481f7618fb42076369e615d7ca` for marlin. Historical jog presets wrap and clip units, and the first key hint crowds its value. The selected-step card fits. See the [shared preset and hint findings](../shared-causes.md). No control was activated.

Related proposals on resolved shared body: [preferences.md](../../shared-screens/machine-v1/preferences.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
