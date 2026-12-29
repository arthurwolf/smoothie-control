# Manual console — screen design history

**Source:** [console.yaml](console.yaml) · ID `cnc-console` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0b2ffe584e26a817c70a52ac56a958c2b15d92f6004a67bae0569d65e89064de` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Type a raw command and send it to the controller, for users who need something no screen offers.

- Route alias: `examples/shared-screens/machine-v1/connection/console.yaml` · [console.md](../../shared-screens/machine-v1/connection/console.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Settings] Settings and information > [Manual console] Manual console

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+571/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−604).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/console.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../docs/research/screen-reviews/cnc/console.md). Historic evidence; reconcile actual current revision before acting.

# CNC Console Reviewed the default-theme browser start frame at 256×144, 360×360 round and 1280×720 from the synthetic controller fixture. The compact contact sheet scales the 384×216 harness JPEG to target dimensions. Round and landscape were checked in scaled previews. See the [capture matrix](browser-capture-matrix.md) for the scene hash and reproduction. The disabled command field and send button are visible between the authorization warning and status note. No commands were entered or sent. Round truncates the header and the marker touches the disabled send label. Landscape shows the warning, field, button and status note. Alternate theme, scrolled, focused and native states remain open where applicable. See the [shared cause ledger](../shared-causes.md) for the overflow marker.

Related proposals on resolved shared body: [console.md](../../shared-screens/machine-v1/connection/console.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B1
Actual synthetic static review at 480×800: Console access unknown, disabled send control clearly visible. Header and actions read well; the tall portrait view wastes large vertical space and exposes no contextual explanation of why console access is unreported. Observation; investigate compact contextual help and existing alert component, not a rendered proposal. See docs/research/shift-notes.html#ref-R12-B1.
