# Reference axes — screen design history

**Source:** [homing.yaml](homing.yaml) · ID `marlin-homing` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `96f290bcfd6b99c237ab77bd8d5d193b84b381a9dd7f655e873afa76306ee309` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Home each axis and see which axes are currently referenced.

- Route alias: `examples/shared-screens/machine-v1/common/homing.yaml` · [homing.md](../../shared-screens/machine-v1/common/homing.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Motion] Manual movement > [Reference] Reference axes
- Info screen > [Menu] Main > [Motion] Manual movement > [Jog X] Jog axis > [Reference X] Reference axes
- Info screen > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Reference] Reference axes

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+624/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+54/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3098/−259).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3489).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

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

3.49-inch bar, landscape marlin/homing.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/homing.yaml 6 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/homing.yaml 6 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/homing.yaml 6 6.9 x 3.7

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../docs/research/screen-reviews/marlin/homing.md). Historic evidence; reconcile actual current revision before acting.

# Reference / home Historical round browser first frame at 360×360 with the synthetic profile (JPEG `444324757c699f44dae07dd4cfe7445c9db85a00e9cf5f5092fe6b638730477c`). The header ends at “Reference /…”. The travel-clearance warning and Home X fit. Home Y is partly visible and the next axis is below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/homing.md#browser-initial-256144-compact). SHA-256 `ae3f344fb20633a614346ec9fca981ac5aaad297e28e58e037dd545d9142f631`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/homing.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `ae9efa5764c205766176166500afb4b632c7576222900f41dad230f066193c08`. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

Related proposals on resolved shared body: [homing.md](../../shared-screens/machine-v1/common/homing.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.


### V08 — Reference request indicator (2026-12-26)

Arthur requested a visible in-icon spinner while a home/reference request is pending, across all applicable families and sizes. See [V08 scoped candidate and coverage](../../../docs/research/v08-reference-spinner.md). Shared typed presentation preserves the existing request, guard, warning, caption and delivery meanings; no inference of physical progress. Candidate staged, not applied or visually verified.
