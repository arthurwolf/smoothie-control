# Cancel job? — screen design history

**Source:** [cancel-confirm.yaml](cancel-confirm.yaml) · ID `printer-cancel-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `721df70eb74a18cfa85037a489ca1232f88eff4b0f88296106d6057e49455034` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before ending the running job. It should make clear which job is affected and offer an obvious way to keep it.

- Route alias: `examples/shared-screens/machine-v1/common/cancel-confirm.yaml` · [cancel-confirm.md](../../shared-screens/machine-v1/common/cancel-confirm.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Job] Job > [Cancel job…] Cancel job?
- Printer dashboard > [Job] Job > [Print monitor] Print monitor > [Cancel…] Cancel job?
- Printer dashboard > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Review cancellation] Cancel job?

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+519/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+32/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+12/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1853/−188).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−2197).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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

3.49-inch bar, landscape printer/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/cancel-confirm.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../docs/research/screen-reviews/printer/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

# Printer cancel confirm ## Browser initial 256×144 The explanatory copy, disabled cancel and enabled return are distinguishable. A selected active job remains a separate fixture. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `8740c9882c682f814fe8250d249a3fdff250512f6f57813ec40c0cbb130daff8`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay The disabled cancellation and enabled return remain distinguishable. The longer title wraps to two lines. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `a61eb6e6420fbe7d8020fc892a75e36b082a2e7015b04ec8295f1ab5e8c6c3c3`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 Warning and both actions fit. Cancelling remains disabled with the idle fixture. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `c551487c7d3a7458c52b142a2caab8788271f5ccaf0723737183151677dc379b`. Viewed in the desktop overview. No active controller.

Related proposals on resolved shared body: [cancel-confirm.md](../../shared-screens/machine-v1/common/cancel-confirm.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
