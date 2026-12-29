# Alarms — screen design history

**Source:** [alarms.yaml](alarms.yaml) · ID `printer-alarms` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2112276d5a1700fdda9b024d0b301efbe742e5765beaae48d6c8a5d8604e044b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the alarms the controller reports, with machine state, probe and door readings, so you can see why the machine stopped or refuses to run.

- Route alias: `examples/shared-screens/machine-v1/diagnostics/alarms.yaml` · [alarms.md](../../shared-screens/machine-v1/diagnostics/alarms.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Stop] Software stop > [Inspect alarms] Alarms
- Printer dashboard > [Job] Job > [Job recovery] Job recovery > [Alarms] Alarms
- Printer dashboard > [Settings] Settings and information > [Health] Machine health > [Alarms] Alarms

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+951/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−963).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1/−1).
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

3.49-inch bar, landscape printer/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/alarms.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../docs/research/screen-reviews/printer/alarms.md). Historic evidence; reconcile actual current revision before acting.

# Printer alarms ## Browser initial 256×144 Machine state and first alarm fit. The next card starts at the scroll edge. An actual alarm remains a separate fixture. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `8d3cd615134c7f1e1a3364afdbdc555cfe28e83b533c74a9b52e7e69d16f383e`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay Machine state and first alarm cards fit. Only part of the Probe card is visible. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `eeb81d06dbaa4ab489def285056ddd3c3e18e01e4494f68968e7f138bc728390`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 The four readouts, Refresh and the disabled reset action fit. An alarm state remains open. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `963c4cf68d3d88424d5b65cf7e67e84ff61cd82d908200508765d494b870fab4`. Viewed in the desktop overview. No active controller.

Related proposals on resolved shared body: [alarms.md](../../shared-screens/machine-v1/diagnostics/alarms.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
