# Home Z offset — screen design history

**Source:** [z-offset.yaml](z-offset.yaml) · ID `smoothie-glcd-z-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7c8ecd87dac6dd267ad915fc23f57a2f4eeb4e730d9b9bf5e41eec98b3f9abb1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Route alias: `examples/shared-screens/machine-v1/common/z-offset-alt.yaml` · [z-offset-alt.md](../../shared-screens/machine-v1/common/z-offset-alt.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [Jog] Jog increment > [10 mm] Manual movement > [Z offset] Home Z offset
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Bed / calibration] Bed and calibration > [Home Z offset] Home Z offset
- Watch > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Home Z offset] Home Z offset

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+541/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2283/−127).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−2700).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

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

2.41-inch smoothie-glcd/z-offset.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/z-offset.yaml 6 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/z-offset.yaml 3 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../docs/research/screen-reviews/smoothie-glcd/z-offset.md). Historic evidence; reconcile actual current revision before acting.

# Z offset Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b9df737c0acf6e629a868eb6e5c54b2ff78e7429741687dc8eeb85d355e2eca1`). The whole warning and zero draft are readable. The lower scroll marker indicates that Apply sits farther down. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The advisory and empty-state value are readable. The baseline Apply row is visually prominent. See the [current disabled styling comparison](../universal-large/z-offset.md#disabled-accent-comparison). No control was activated. JPEG SHA-256 `9253054afdc93e1291e3cdca6c81759258127e57265aac4d204fcfea9ad1e9ad`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `cabc664cf086ab4a98cb3d6da66abe5cd14b3bbf6d92641be9bb05528b02b848` for smoothie-glcd. The historical M206 guidance, zero value and Apply action fit. Apply uses a visually prominent accent treatment. No control was activated.

Related proposals on resolved shared body: [z-offset-alt.md](../../shared-screens/machine-v1/common/z-offset-alt.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
