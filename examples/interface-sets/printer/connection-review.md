# Connection review — screen design history

**Source:** [connection-review.yaml](connection-review.yaml) · ID `printer-connection-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6afba1ddced76e940442dcc1959ae7f72883d51527d27feed9e9f9ffa317d45c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows whether the controller is connected and links to connection and alarm details.

- Route alias: `examples/shared-screens/machine-v1/connection/review.yaml` · [review.md](../../shared-screens/machine-v1/connection/review.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Settings] Settings and information > [Connection] Connection > [Overview] Connection review

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+642/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−642).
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

3.49-inch bar, landscape printer/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/connection-review.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../docs/research/screen-reviews/printer/connection-review.md). Historic evidence; reconcile actual current revision before acting.

# Printer connection review ## Browser initial 256×144 Intro and first inspection card fit. Later content requires scrolling. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `c5dc7e1466fa1dde96282fca25100d0d15d9888fd431a14b97f7cba654696cae`. ## Browser initial 1280×720 desktop Both inspection sections and the related-controls link fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `c9824d65ac651fdf434815213ff158d119d25d54867416804f058ef3617adcdb`. ## Browser initial 360×360 round The complete title, both inspection sections and the related-controls link fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `1b1ab1080d0492dd79dc280941ff9b67a9c3c7f2f33cc9141897106e90e6392f`. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Related proposals on resolved shared body: [review.md](../../shared-screens/machine-v1/connection/review.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
