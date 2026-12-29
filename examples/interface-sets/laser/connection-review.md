# Connection review — screen design history

**Source:** [connection-review.yaml](connection-review.yaml) · ID `laser-connection-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8b4803cf906b5745f499bde89c0312c43014345696497a1791506b5c612936fb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows whether the controller is connected and links to connection and alarm details.

- Route alias: `examples/shared-screens/machine-v1/connection/review.yaml` · [review.md](../../shared-screens/machine-v1/connection/review.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Settings] Settings and information > [Connection] Connection > [Overview] Connection review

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

3.49-inch bar, landscape laser/connection-review.yaml 3 22.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/connection-review.yaml 5 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/connection-review.yaml 2 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #saved23
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved23). Historic evidence; reconcile actual current revision before acting.

Connection review: The state and controls occupied one corner. Center the group and emphasize the live state. The repeated connection text remains.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../docs/research/screen-reviews/laser/connection-review.md). Historic evidence; reconcile actual current revision before acting.

# Laser connection review ## Browser initial 256×144 The warning and first inspection step fit. The scroll indicator signals more content. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `46907e042654d7a678e2de143f78d6eb800567a03740b27601e2c521c87396da`. ## Browser initial 360×360 round Both review cards and the related controls link fit. The historical heading ellipsizes. See the [shared standard title repair](../host/round-header-fit.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `a3e5b0fffc430e96dfb83e0a8ed2ccd81d3f4dc19bc10232e80cef120e76d9ee`. Historical 720p browser replay JPEG SHA-256 `d21f647d462bb9b5504d60e4691754ec88b3806c3eb5c3e753663c709b1ef90c` for laser. The initial viewport is byte-identical to the frame documented in the [marlin connection-review review](../marlin/connection-review.md). Interaction is tracked separately. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

Related proposals on resolved shared body: [review.md](../../shared-screens/machine-v1/connection/review.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B8
Actual synthetic static review at 360×360: Round laser connection overview fits all text in the circle, and explicitly distinguishes No response yet, configuration not reported and work system unavailable. Connected · Idle alone should not imply readiness. Positive example; retain explicit unavailable states and compare only if a functional issue is observed. See docs/research/shift-notes.html#ref-R12-B8.
