# Temperature controls — screen design history

**Source:** [temperature.yaml](temperature.yaml) · ID `laser-temperature` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c967f37250b41b95324d7c7ba12e1aff005a537f84cf28f363af77c0a7095f3b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Temperature controls hub, leading to hotend and bed presets.

- Route alias: `examples/shared-screens/machine-v1/common/temperature.yaml` · [temperature.md](../../shared-screens/machine-v1/common/temperature.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls
- Laser workflow > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Temperature controls] Temperature controls
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine > [Temperature] Temperature controls

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+981/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2124/−259).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−2852).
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


### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../docs/research/screen-reviews/laser/temperature.md). Historic evidence; reconcile actual current revision before acting.

# Temperature The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `28b750e332d8ff7a1a0e6e581a04686c3e55ffbd00072b72daa50af9388c84f2` | [Reviewed frame](../marlin/temperature.md) | Historical 144p browser replay JPEG SHA-256 `1db7d03437a3877606ffaa77229b4254945a514459c9b54b0c0b490f644e6d79` for laser. The initial viewport is byte-identical to the frame documented in the [marlin temperature review](../marlin/temperature.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `8f17ffea65f5c44ca005d58831bb809ef83ca97dd99b8445647cb2b65a9884ab` for laser. The initial viewport is byte-identical to the frame documented in the [marlin temperature review](../marlin/temperature.md). Interaction is tracked separately.

Related proposals on resolved shared body: [temperature.md](../../shared-screens/machine-v1/common/temperature.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
