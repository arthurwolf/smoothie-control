# Connection review — screen design history

**Source:** [connection-review.yaml](connection-review.yaml) · ID `smoothie-glcd-connection-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `899374f1a169d09f87b64ad0b2d3278999b9360d206f48a3681288fb9f16cd5e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows whether the controller is connected and links to connection and alarm details.

- Route alias: `examples/shared-screens/machine-v1/connection/review.yaml` · [review.md](../../shared-screens/machine-v1/connection/review.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Settings] Settings and information > [Connection] Connection > [Overview] Connection review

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

3.49-inch bar, landscape smoothie-glcd/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/connection-review.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../docs/research/screen-reviews/smoothie-glcd/connection-review.md). Historic evidence; reconcile actual current revision before acting.

# Smoothie Glcd connection review ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/connection-review.md). SHA-256 `a3e5b0fffc430e96dfb83e0a8ed2ccd81d3f4dc19bc10232e80cef120e76d9ee`. Alternate states and interactions need separate evidence. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The title appears twice, with complete readiness and next-step guidance. See the [shared guide heading repair](../shared/guide-heading-duplication.md). No control was activated. JPEG SHA-256 `d21f647d462bb9b5504d60e4691754ec88b3806c3eb5c3e753663c709b1ef90c`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `43db60d1d0afb9b607ded95ef4c6adb1abda9dcfa3af839125f33018c0e2ab57` for smoothie-glcd. The historical body repeats the title. The readiness caution and the connection, refresh and alarm guidance fit. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Related proposals on resolved shared body: [review.md](../../shared-screens/machine-v1/connection/review.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B17
Actual synthetic static review at 256×144: Tiny GLCD connection overview fits Connected · Idle, No response yet, configuration not reported, job idle and work system unavailable. These labels make uncertainty explicit despite tiny geometry; footer interrupts little of the text. Retain uncertainty; test refresh and alarm navigation, and confirm whether all fields remain visible in alternate states. See docs/research/shift-notes.html#ref-R12-B17.
