# Alarms — screen design history

**Source:** [alarms.yaml](alarms.yaml) · ID `marlin-alarms` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f4739555f8e0dc4f8c7507bed1b09719d5743dc1e25e300a4f38703ac6c67472` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the alarms the controller reports, with machine state, probe and door readings, so you can see why the machine stopped or refuses to run.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/alarms.yaml` · [alarms.md](../../shared-screens/machine-v1/diagnostics/alarms.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Stop] Software stop > [Inspect alarms] Alarms
- Info screen > [Settings] Settings and information > [Health] Machine health > [Alarms] Alarms
- Info screen > [Settings] Settings and information > [Connection] Connection > [Alarms] Alarms

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+951/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−963).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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

3.49-inch bar, landscape marlin/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/alarms.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../docs/research/screen-reviews/marlin/alarms.md). Historic evidence; reconcile actual current revision before acting.

# Marlin alarms ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/alarms.md). SHA-256 `a595c8b43eeb38eeef8384b94593c70a952f14b01d1f0909845e7e545d0e3b4f`. Alternate states and interactions need separate evidence. ## Historical compact browser review Headless 256×144 Material Dark preview with a synthetic connected controller. The Idle state and empty first-alarm value fit. The footer remains visible. Live alarm and long alarm-text states remain open. No machine action was used. Capture SHA-256 `2771e8fc09438d7dc2740da5a37c683173a33d912a41c9aed5eb274c2d0cdc0e`. ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and empty first-alarm value are legible. The down marker indicates more sensor content. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `2771e8fc09438d7dc2740da5a37c683173a33d912a41c9aed5eb274c2d0cdc0e`. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The header truncates at “Alarms and…”. The Idle, First alarm and Probe cards are visible, with further content indicated by the scroll cue. See the [shared round title work](../host/round-header-fit.md). No control was activated. JPEG SHA-256 `8be949acde883fa0396e2a4f3be7ecdaa53d4890ff7637b75625f77f2a0aafbc`.

Related proposals on resolved shared body: [alarms.md](../../shared-screens/machine-v1/diagnostics/alarms.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
