# Manual console — screen design history

**Source:** [console.yaml](console.yaml) · ID `printer-console` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `787ea687d6395112bdc1f5afb296c2c54abe49f025271104d82e33b2d08a65e9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Type a raw command and send it to the controller, for users who need something no screen offers.

- Route alias: `examples/shared-screens/machine-v1/connection/console.yaml` · [console.md](../../shared-screens/machine-v1/connection/console.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Settings] Settings and information > [Manual console] Manual console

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

3.49-inch bar, landscape printer/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #saved7
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved7). Historic evidence; reconcile actual current revision before acting.

Manual console: Access status blended with the editor. Group the field and actions around a stronger status line. The generic Unknown fallback still lacks a subject.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../docs/research/screen-reviews/printer/console.md). Historic evidence; reconcile actual current revision before acting.

# Printer console ## Browser initial 256×144 Warning, inactive send control and empty field fit. Focus cue is visible. No command was entered or sent. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `ae9376b35acb2fc862e5bdb3e6fa1839b17e370f599b7c3812f9eb5344c7b517`. ## Browser initial 1280×720 desktop The empty field, disabled Send action and guidance fit. No command was entered. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `b0277c1cb2d939c2da98915273f880b638a0c607c68b463d26c03609fae1ff0f`. ## Browser initial 360×360 round The two-line heading still ends with an ellipsis after “Manual command”. The warning and empty command field fit. Send is below the scroll boundary. No command was entered. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `30dd20b27ea0253aa22a47747ad13843c255a04773b6ef6e0fb5dd64f6c1b73b`.

Related proposals on resolved shared body: [console.md](../../shared-screens/machine-v1/connection/console.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
