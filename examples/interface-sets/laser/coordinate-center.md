# Motion and coordinates — screen design history

**Source:** [coordinate-center.yaml](coordinate-center.yaml) · ID `laser-coordinate-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `abe748d946b807084a2a5c41d9f00e154a84fcf724878044e2e038d4fb94b80c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Route alias: `examples/shared-screens/machine-v1/common/coordinate-center-alt.yaml` · [coordinate-center-alt.md](../../shared-screens/machine-v1/common/coordinate-center-alt.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+669/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1671/−239).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−2091).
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

2.41-inch laser/coordinate-center.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/coordinate-center.yaml 2 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/coordinate-center.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../docs/research/screen-reviews/laser/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

# Laser coordinate center ## Browser initial 256×144 The first four navigation links fit before the footer. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `1099a2cb1fae3eafe540a38a64c921a8556d50c79c484980afe05db4f9401a6c`. ## Browser initial 360×360 round Three navigation links fit. The next link starts at the scroll boundary. The historical heading ellipsizes. See the [shared standard title repair](../host/round-header-fit.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `3e2aa65d7d7b420acb7eaae4dc5e776edb6015000d3053cb212703cab2ebed25`. Historical 720p browser replay JPEG SHA-256 `444480a980cb37e949a6cb88086684fc3736d34efc4fabc18bd7331acb195712` for laser. The initial viewport is byte-identical to the frame documented in the [plotter coordinate-center review](../plotter/coordinate-center.md). Interaction is tracked separately.

Related proposals on resolved shared body: [coordinate-center-alt.md](../../shared-screens/machine-v1/common/coordinate-center-alt.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
