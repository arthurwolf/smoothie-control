# Filament — screen design history

**Source:** [filament.yaml](filament.yaml) · ID `smoothie-glcd-filament` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `98aa5cb9800b38a653f8e83e948a28a69f22f93eba6c277525132dc2579799e1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Entry point for printer filament work, leading to preheating and extrusion override.

- Route alias: `examples/shared-screens/machine-v1/common/filament.yaml` · [filament.md](../../shared-screens/machine-v1/common/filament.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [Extruder] Filament
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Filament] Filament
- Watch > [Menu] Main menu > [Jog] Jog increment > [10 mm] Manual movement > [Filament setup] Filament

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1101/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3214/−337).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3983).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−4).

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


### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../docs/research/screen-reviews/smoothie-glcd/filament.md). Historic evidence; reconcile actual current revision before acting.

# Filament Historical round browser first frame at 360×360 with the synthetic profile (JPEG `f24c70bbd212db4d30b4af84febee35a2ab524c34392da1d726db3755f645031`). Both navigation links fit. The historical title truncates and the long cold-extrusion policy note continues below the initial scroller edge. See the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 256×144 compact Both links and both guidance statements are readable. The load/unload action appears disabled, with the policy requirement fully visible above it. The fixed footer fits. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `edbbbb6b9013326e4b54a1a8ae7d7b16ea8c40adbda0f05887b0851399e09e30`. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The temperature and flow destinations, cold-extrusion advisory and subdued load/unload row fit. No control was activated. JPEG SHA-256 `7ed23fd7e7bfaecaee0de21e07180109cd151d3bdbb423a8a64c6f827fd86fa5`.

Related proposals on resolved shared body: [filament.md](../../shared-screens/machine-v1/common/filament.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
