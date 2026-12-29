# Cancel job? — screen design history

**Source:** [cancel-confirm.yaml](cancel-confirm.yaml) · ID `lathe-cancel-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6d2eef196497ed70d398a4d5d3b24016937c872ff4438ec70fe978c5caa46a6a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before ending the running job. It should make clear which job is affected and offer an obvious way to keep it.

- Route alias: `examples/shared-screens/machine-v1/common/cancel-confirm.yaml` · [cancel-confirm.md](../../shared-screens/machine-v1/common/cancel-confirm.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Cancel job…] Cancel job?
- Lathe operating modes > [Job] Job > [Turning monitor] Turning monitor > [Cancel…] Cancel job?
- Lathe operating modes > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Review cancellation] Cancel job?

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

3.49-inch bar, landscape lathe/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-7
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-7). Historic evidence; reconcile actual current revision before acting.

Cancel job?: The cancellation surface distinguishes pending, unsent, acknowledged and uncertain requests, and prevents duplicate submission while awaiting a result. Session transcript line 14676. Keep Back and Stop at the bottom of the jog screen, with Exact and Map available in the scrollable controls on standard-height displays. Before route examples/interface-sets/lathe/cancel-confirm.yaml · source SHA-256 6b603e93640cd5982b41531d5b34f114dca118475a9b007068317e1cc61e32fc After route examples/interface-sets/lathe/cancel-confirm.yaml · source SHA-256 c8d86764a0efd9591c371cda1ccb0874705490090dad847fc222f1d85074c24c

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../docs/research/screen-reviews/lathe/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

# Lathe cancel confirm ## Browser initial 256×144 Warning copy, disabled cancel and return are distinct. No control was activated. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. No controller action was exercised. ## Browser initial 360×360 round The heading renders as “Cancel…”. The frame predates the [shared two-line title repair](../shared-causes.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `b6d1e67eb225bf16d5480b5922779042cffa09fe801344143f1f1323b467e539`. ## Browser initial 1280×720 desktop The full title and both choices fit. The cancel choice is disabled in this fixture. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `356cac9124a7b6c78bebd7cd3ce1c16831921d3643fa94acd931daeef8df739d`.

Related proposals on resolved shared body: [cancel-confirm.md](../../shared-screens/machine-v1/common/cancel-confirm.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
