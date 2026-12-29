# Work coordinates — screen design history

**Source:** [coordinate-system.yaml](coordinate-system.yaml) · ID `universal-coordinate-system` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `036e1bf4d7fdd51ce566ce7c930b9087c48b58a3f89ffce3e36ac9b9c29c3603` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select one work coordinate system (G54 to G59, passed in as a parameter) and review zeroing its origin.

- Route alias: `examples/shared-screens/machine-v1/motion/coordinate-system.yaml` · [coordinate-system.md](../../shared-screens/machine-v1/motion/coordinate-system.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [G54] Work coordinates
- Machine dashboard > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G54] Work coordinates
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [Set G55 origin…] Zero work origin > [Positions] Work coordinates

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+1932/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3491/−1878).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3534).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−1).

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

3.49-inch bar, landscape universal/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/coordinate-system.yaml 2 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../docs/research/screen-reviews/universal/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

# Coordinate system Historical compact browser first frame at 256×144 (JPEG `68e27ca8fb059a254a40a6e6d9caff04a38887d997c18977f62dfd8c42bae7c8`). The G54 label, zeroing consequence and review action are readable. Select G54 is disabled in the fixture. No coordinate action was invoked. Historical 720p browser replay JPEG SHA-256 `9bcf47df6afdcd2bea084184aea1f054a52711c5f259f045b4816b4c24add8d0` for universal. The initial viewport is byte-identical to the frame documented in the [printer coordinate-g54 review](../printer/coordinate-g54.md). Interaction is tracked separately. Historical round Universal browser replay JPEG SHA-256 `68853430a0304d51a91482b29bbc54d24f5e04cd4e91dd6c9f8b66f05b5f981f`. Bound G54 matches the direct route. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

Related proposals on resolved shared body: [coordinate-system.md](../../shared-screens/machine-v1/motion/coordinate-system.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
