# Manual console — screen design history

**Source:** [console.yaml](console.yaml) · ID `laser-console` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d6caed7092cb31245bd43218b73569b85ea15367639ac0fc52d2854e36390320` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Type a raw command and send it to the controller, for users who need something no screen offers.

- Route alias: `examples/shared-screens/machine-v1/connection/console.yaml` · [console.md](../../shared-screens/machine-v1/connection/console.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Settings] Settings and information > [Manual console] Manual console

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+571/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−604).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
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

3.49-inch bar, landscape laser/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/console.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../docs/research/screen-reviews/laser/console.md). Historic evidence; reconcile actual current revision before acting.

# Laser console ## Browser initial 256×144 The caution, empty command field, disabled Send action and host guidance fit. No command was entered. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. ## Browser initial 360×360 round The caution and empty field fit, with the Send action below the scroll boundary. No command was entered. The historical heading ellipsizes. See the [shared standard title repair](../host/round-header-fit.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `24961d5da4a156b045d0b323f188c54f4184fa3331a7c92b6f73ef49b9028756`. Historical 720p browser replay JPEG SHA-256 `088dc392a6e1774d3ff75bfe4ab3798b16c4b362ded89ebfff918aed25814bca` for laser. The initial viewport is byte-identical to the frame documented in the [marlin console review](../marlin/console.md). Interaction is tracked separately.

Related proposals on resolved shared body: [console.md](../../shared-screens/machine-v1/connection/console.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
