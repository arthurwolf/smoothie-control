# More controls — screen design history

**Source:** [extensions.yaml](extensions.yaml) · ID `smoothie-glcd-extensions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `373d0b71e5d3e00aa935f0a223dcc7bec147615c651ea2fcc2d478e2447c693e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Catch-all menu of other tasks (status, jobs, preparation, motion, peripherals, tuning, settings).

- Route alias: `examples/shared-screens/machine-v1/extensions.yaml` · [extensions.md](../../shared-screens/machine-v1/extensions.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [More controls] More controls
- Watch > [Tune] Tune job > [Adjust flow %] Override adjustment > [Available tools] More controls
- Watch > [Tune] Tune job > [Presets] Override presets > [Available tools] More controls

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+906/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−906).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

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


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/extensions.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/smoothie-glcd/extensions.md). Historic evidence; reconcile actual current revision before acting.

# Extended Smoothie controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b87c83b1acba284d81b3d4e0daadbb9c401c664bbc1c387a393b82ca55385c46`). The first three navigation rows are distinct and fit. The historical title truncates after Extended and the next destination continues below the marker. Recheck the [shared round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The eight destinations fit, but a full-width Stop row repeats the fixed footer Stop. Both authored actions route to the same Stop request screen. See the [shared duplicate finding](../shared-causes.md#duplicate-stop-on-more-controls). No control was activated. JPEG SHA-256 `666eec64f932c0f2a466bffa14bff4adac2d998b3f00e998d699b026c0f0ce2a`. ## Matched fixed Stop replay Use the same browser qualification bundle for both runs (build receipt `16505e96514e4a00891b05b030a7357c`). Select Smoothieware GLCD and open More controls. For the candidate, serve the regenerated `extensions.yaml` in place of the bundled asset. The controller remains disconnected. The render model reports two baseline Stop buttons and one candidate Stop button at each preset. Keyboard activation of the fixed footer reached Stop request and showed Send stop now in all six runs. Send stop now was left untouched. The inspected desktop pair shows the redundant body Stop removed. Compact and round first frames retain Back, Stop and the scroll cue. | Engine viewport | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | 256×144 | `62e0205f4c0bb958a6cc5e77c8045a9bc6fa734bf67d3a0af5f69531e88648f9` | `b4a2d448d7785ab6652f1b3f0672a94b3ec6b2b8d23e0db2b6cf3567b67d3453` | | 360×360 round | `94195424078b28892582d9ba9107204884348db737c13be22b08b7b667be4938` | `93a39508b5c8640c9e15b890c87ae4836a95b8476d5b277771424892d9af9db6` | | 1280×720 | `e914b1eba981404f1c28371163dd89ee915f5d42ad0e0905256958005b60c126` | `b0aee988091bbfd1b1a4bac70543df7d98321fa0c9e0bcc009cb8e8f39e80fd0` | ### Scrolled menu comparison A browser wheel event over the list reaches its lower boundary in both small presets. The final Settings row occupies the former body Stop position and is fully visible. The fixed Back and Stop bounds and clip rectangles match the baseline exactly. Keyboard activation again opens Stop request. Send stop now remains untouched. | Engine viewport | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | 256×144 | `5461743c3db0c4e74dfcce2f09b3e653b952b548ace68a4db4603beb3c526c5f` | `d4cf87fd05bb5148d378993809a08676e1afdec14903872232a777abe8af268c` | | 360×360 round | `8c1b6179de59e78a8a08b97b292b2ec0437fb3778749a41071ab202bf6c13d69` | `15d9461925d20cb2493fd9ed2cc04a1a78e9f2e5ed94168b5fc88b6378cc2563` | ### Historical compact initial viewport Browser replay JPEG SHA-256 `95f011940769f3a5eaf0549787dbbb3ed735ec3890c752a2b3d6270d053da394` for smoothie-glcd. Task library through All preparation fit. Motion / offsets meets the scroll edge, and Back and Stop remain visible. The current shared destination is More controls. No control was activated.

Related proposals on resolved shared body: [extensions.md](../../shared-screens/machine-v1/extensions.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
