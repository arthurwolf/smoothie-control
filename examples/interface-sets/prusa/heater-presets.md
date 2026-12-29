# Heater presets — screen design history

**Source:** [heater-presets.yaml](heater-presets.yaml) · ID `prusa-heater-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ab5ebe4e20f47471a54b3766897ea1b2cddb44a56575092527bdbf6668d65cb0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap temperature presets for the hotend or heated bed (chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/outputs/with-extruder/heater-presets.yaml` · [heater-presets.md](../../shared-screens/machine-v1/outputs/with-extruder/heater-presets.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Preheat] Temperature controls > [Hotend] Heater presets
- Home > [Filament] Filament > [Hotend controls] Heater presets
- Home > [Preheat] Temperature controls > [Heaters] Heaters > [Hotend] Heater presets

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2364/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4093/−2332).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−4112).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1/−1).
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

3.49-inch bar, landscape prusa/heater-presets.yaml 7 10.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/heater-presets.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/heater-presets.yaml 9 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/heater-presets.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch prusa/heater-presets.yaml 2 52.9 x 5.4

### Historical comparison or proposal — research-screen-comparisons.html #comparison-29
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-29). Historic evidence; reconcile actual current revision before acting.

Heater presets: Small round Heater presets keeps the reported target readable next to measured temperature. Session transcript line 140542. Compact round heater setpoints keep the controller-reported target readable beside the measured temperature. Before route examples/interface-sets/prusa/heater-presets.yaml · source SHA-256 4c4bbf575201b1d3a7fe58733640b3e61213440f2db6c568fff46579d111b86a After route examples/interface-sets/prusa/heater-presets.yaml · source SHA-256 5e07809fb01384482fca1f4b14f992cfd696853101bfce97d931de45e65150ee

### Existing Markdown review (recorded at earlier revision) — heater-presets.md
Source: [heater-presets.md](../../../docs/research/screen-reviews/prusa/heater-presets.md). Historic evidence; reconcile actual current revision before acting.

# Heater presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0c9e67671101f2d298243f75098a0c010659d4b93020ea338e490ac5c19b8e83`). This alias opens the Hotend page. The title, numeric editor link and mapping warning are readable. The mapping value and presets need a scrolled replay. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/heater-presets.md#browser-initial-1280720-desktop). SHA-256 `35a2cc967d41894b1410ac3e52d3a19af6ddfc541b622f0d969b0b9230fd98ad`. Alternate states and interaction require separate evidence. ## Historical compact operations review 12 256×144 engine viewport, 384×216 retained image, synthetic fixture. The route resolves to Hotend. The numeric setpoint link, mapping warning and hotend mapping fit. No control was activated. JPEG SHA-256 `5ce1d522bed39dd8639c16d39e327b68fbe44e31c15dd9cfcc543fdb49382d2b`. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `9338c7c9a84277a3f22ec7d53c68d59bee33c8418ac081092c2b5af2b8f12d74`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Related proposals on resolved shared body: [heater-presets.md](../../shared-screens/machine-v1/outputs/with-extruder/heater-presets.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
