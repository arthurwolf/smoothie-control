# Tools and coordinates — screen design history

**Source:** [machine-settings.yaml](machine-settings.yaml) · ID `universal-machine-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `dff0c8c8deb9e4ec11bff694ae346344accf8d064da13020bade65d107f14d9e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for machine setup (configuration readback, tools, work coordinates).

- Route alias: `examples/shared-screens/machine-v1/machine-settings.yaml` · [machine-settings.md](../../shared-screens/machine-v1/machine-settings.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+633/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−642).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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

2.41-inch universal/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/machine-settings.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/universal/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

# Machine settings Source is `examples/interface-sets/universal/machine-settings.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `2e6574caacc09cec2046802cc5c622bee1860538573754da65b91de05c0723fb`). The configuration, tool and coordinate links fit. The disabled writes text starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `469fb446b71b88451c750b23c27d4574fb6adc1f26eaf047b178e4eaaeeaa6fe`. Three links and the subdued write action fit. The explanation continues below. Historical desktop Universal browser replay JPEG SHA-256 `a44a0f505f881839ca43523815503aae008cad8080a83c24f6ba385ef741ff2d`. Read action, destinations, disabled writes and wrapped policy copy fit.

Related proposals on resolved shared body: [machine-settings.md](../../shared-screens/machine-v1/machine-settings.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
