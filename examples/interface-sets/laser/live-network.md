# Network observations — screen design history

**Source:** [live-network.yaml](live-network.yaml) · ID `laser-live-network` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f2c1e4681dad22b2ed64b8dbf3c28afab8c9c7cfc4c9dda5447deb116a96954b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The controller's network connection, address and signal.

- Route alias: `examples/shared-screens/machine-v1/information/live-network.yaml` · [live-network.md](../../shared-screens/machine-v1/information/live-network.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Settings] Settings and information > [Health] Machine health > [Network observations] Network observations
- Laser workflow > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Network] Network observations

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1080/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1080).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+19/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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


### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Host IP and Wi-Fi explicitly unknown; header controller connection clear; large unused portrait area. recommendation: Keep network unknown states; group host vs controller context near the top and avoid oversized empty space.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/live-network.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/live-network.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/live-network.yaml 3 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/live-network.yaml 2 10.7 x 3.7

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-283e02c6ea15256eed72172b
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-283e02c6ea15256eed72172b). Historic evidence; reconcile actual current revision before acting.

laser/live-network.yaml: shared/machine-v1/information/live-network.yaml · synthetic-connected-idle-v1 Observed: Host IP and Wi-Fi explicitly unknown; header controller connection clear; large unused portrait area. Recommendation: Keep network unknown states; group host vs controller context near the top and avoid oversized empty space.

### Existing Markdown review (recorded at earlier revision) — live-network.md
Source: [live-network.md](../../../docs/research/screen-reviews/laser/live-network.md). Historic evidence; reconcile actual current revision before acting.

# Live network The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 256×144 compact | `6cb736d269f25fbc69c56b1ee73952a2bd5387e80a5e98f30cd1ff4676eb35d6` | [Reviewed frame](../plotter/live-network.md) | Historical 720p browser replay JPEG SHA-256 `127453115ff43317a7c1d4e4b59b8c1a746a2d66e4d99fbf29abadb7e1bab3ae` for laser. The initial viewport is byte-identical to the frame documented in the [marlin live-network review](../marlin/live-network.md). Interaction is tracked separately. Historical round Laser browser replay JPEG SHA-256 `f9380fb8ebc7f5358a8e31e54c20de7285c4be26642e7e84e49bfb65f9a965c1`. The historical heading ellipsizes. The missing address is readable and the next card begins at the scroll edge. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Related proposals on resolved shared body: [live-network.md](../../shared-screens/machine-v1/information/live-network.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
