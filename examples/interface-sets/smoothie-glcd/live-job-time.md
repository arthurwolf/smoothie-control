# Job timing — screen design history

**Source:** [live-job-time.yaml](live-job-time.yaml) · ID `smoothie-glcd-live-job-time` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `572a3e853874ca539d488e18df89e453d9c255a40f3a608ca50c5b53c91e4bfc` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Elapsed, remaining and processed amounts for the running job.

- Route alias: `examples/shared-screens/machine-v1/information/live-job-time.yaml` · [live-job-time.md](../../shared-screens/machine-v1/information/live-job-time.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [Choose file] Files > [Current job] Job > [Detailed timing] Job timing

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

3.49-inch bar, landscape smoothie-glcd/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/live-job-time.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../docs/research/screen-reviews/smoothie-glcd/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

# Job timing Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3a7558d25b378c304c63a80faa93a01fa2d6459bd7e0bbcbe5340f1a070bd937`). The full heading and the readout warning fit. Elapsed and Remaining show Unknown rather than inferred values. The byte totals require scrolling or the denser layout. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. Elapsed and remaining are explicitly Unknown. Both byte counts are unreported. The status card repeats the Job timing heading. No control was activated. JPEG SHA-256 `fffce8f3e53882b8174478cc429f77356ce94fdc799381c96b0ffbd87b07eb68`. ## Matched title comparison The disconnected browser replay substituted only the regenerated Job timing asset in the qualification bundle (build receipt `16505e96514e4a00891b05b030a7357c`). At 256×144, 360×360 round and 1280×720, the render model changed from two title nodes to one and retained the guidance, four readings, Refresh observations, Back and Stop. No control was activated. The same Linux renderer opened both sources with `frame_dump --run PACKAGE live-job-time.yaml OUT WIDTH HEIGHT --theme themes/blueprint-dark.yaml`. The inspected compact pair shows Elapsed and Remaining entering the initial view. Both larger pairs show all four readings, the subdued Refresh action and the fixed footer. All six runs report zero missing assets or failed reads. | Surface | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | Linux 256×144 | `53ca04f9334400928bbe257a4ab5ee6cb39a62e2c66bbb9035c546aba063cfb2` | `40de49669cb60ce7eef6bd15008d013c6aaa126cb2dff121d7dea8786ced6d1c` | | Linux 600×450 | `41a8967af81a5d73e38b067b371a33da2c704b67ae11ac4a01cfcc7f56b2ad66` | `17e82b19347c800f866cbb188766708ee6fb6b2eb80ed306e4c828bcead7d380` | | Linux 800×480 | `5edd163464821166f7cb568117e32ea66d8849a2ae1df02ad4add943b015a1cf` | `88c6ffc6f3a9bd0c24d5199770832d7d38fce4854ec3ad660c1be149a88d6388` | | Browser 144p | `b311cf1329ebc3e447dbbd09ba4d72ef1a6d5edd8a943422e265df7767f85e18` | `fc6cbb9787ecf0273fbc2ffb9c1a6b090618617ae8cdde46e573ad2619f9792e` | | Browser esp-round | `01ae46a21138a79bbf02672422a295fbac518ab5e54cf84304a3273a8212b3fe` | `9b49648b447fe3a010342c1495378c3a8f466aeab159b7b3ed74b6fa1b3ecf1a` | | Browser 720p | `6d8fd57530af996659a353214dc4d503671498e36e36eb77d7f175ba27d3b75a` | `4c37dd505ef9e9913ec859129b619a1258109203f88a4da15c129e27286cf140` | ### Historical compact initial viewport Browser replay JPEG SHA-256 `7ad45b4ca6a1d74e53bac0e4ecfa8b3d45a05fd2762d2d17f6b53b9640114591` for smoothie-glcd. The historical title repeats in the lead card. The unknown-value explanation fits. Elapsed and Remaining start at the scroll edge. No control was activated.

Related proposals on resolved shared body: [live-job-time.md](../../shared-screens/machine-v1/information/live-job-time.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
