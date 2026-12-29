# Job timing — screen design history

**Source:** [live-job-time.yaml](live-job-time.yaml) · ID `marlin-live-job-time` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bab99dc6b1ec5551ca949641110e1f08a2b1f715f932ba554fc258a471d67053` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Elapsed, remaining and processed amounts for the running job.

- Route alias: `examples/shared-screens/machine-v1/information/live-job-time.yaml` · [live-job-time.md](../../shared-screens/machine-v1/information/live-job-time.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Choose file] Files > [Current job] Job > [Detailed timing] Job timing

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1137/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+6/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1143).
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

3.49-inch bar, landscape marlin/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/live-job-time.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../docs/research/screen-reviews/marlin/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

# Job timing Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3a7558d25b378c304c63a80faa93a01fa2d6459bd7e0bbcbe5340f1a070bd937`). The full heading and the readout warning fit. Elapsed and Remaining show Unknown rather than inferred values. The byte totals require scrolling or the denser layout. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The title repeats within the status card. The unknown-value advisory fits, and time cards begin at the lower clip. No control was activated. JPEG SHA-256 `a65c4c819840d9cb072a9b7e9c7f0b99ac9ad1eef974fe59a246c426757c749c`. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-job-time.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `fffce8f3e53882b8174478cc429f77356ce94fdc799381c96b0ffbd87b07eb68`.

Related proposals on resolved shared body: [live-job-time.md](../../shared-screens/machine-v1/information/live-job-time.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
