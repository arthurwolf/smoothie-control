# Tools and coordinates — screen design history

**Source:** [machine-settings.yaml](machine-settings.yaml) · ID `cnc-machine-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `efa6864d37b10f0ee6bd89f1e438b59d0c07982ebef1e10760570192ef0e0728` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for machine setup (configuration readback, tools, work coordinates).

- Route alias: `examples/shared-screens/machine-v1/machine-settings.yaml` · [machine-settings.md](../../shared-screens/machine-v1/machine-settings.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates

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


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Long-bar tool settings fits detected hardware, tool selection and work system, but labels tiny relative to tile area. recommendation: Increase text relative to available space and compare readable button stack.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-23
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-23). Historic evidence; reconcile actual current revision before acting.

Machine configuration: Machine setup names configuration readback as a destination and moves settings changes into explicit controller-maintenance guidance. Session transcript line 67571. Machine setup identifies configuration readback as a destination and explains how to change settings through controller maintenance. Before route examples/interface-sets/cnc/machine-settings.yaml · source SHA-256 0b0aeb7fe8d357db0b4c882550f9e757b77d2d5eb10a6bb03a08527890988c04 After route examples/interface-sets/cnc/machine-settings.yaml · source SHA-256 60c05f78cad7bfc54805ee07296dbf69528f5cdb01076e91786df23a2df6ea7a

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-d8617b44937370af531be54b
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-d8617b44937370af531be54b). Historic evidence; reconcile actual current revision before acting.

cnc/machine-settings.yaml: shared/machine-v1/machine-settings.yaml · synthetic-connected-idle-v1 Observed: Long-bar tool settings fits detected hardware, tool selection and work system, but labels tiny relative to tile area. Recommendation: Increase text relative to available space and compare readable button stack.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/cnc/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

# CNC Machine Settings Reviewed the initial browser frames with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the capture harness JPEG to target dimensions. Round and landscape were reviewed in scaled previews. Reproduction and frame hashes are in the [browser capture matrix](browser-capture-matrix.md). The round header truncates to “Machine…”. Read installed configuration wraps visibly, and the marker touches the partially visible disabled configuration control. Compact shows the three navigation choices, but the longer disabled section meets the marker at the fold. Landscape shows the disabled action and explanation in full. See [shared findings](../shared-causes.md) for heading and scroll indicator issues. Alternate themes, focus, scrolled and native states remain open where applicable.

Related proposals on resolved shared body: [machine-settings.md](../../shared-screens/machine-v1/machine-settings.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
