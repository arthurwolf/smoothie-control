# Detected hardware — screen design history

**Source:** [discovery.yaml](discovery.yaml) · ID `marlin-discovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `66f60262c97abbeb873ad691277fcf095f16742dfcfb2d8b7392c7d4dbefd2d8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Reads the controller's configuration and shows which machine types and peripherals were detected. The rest of the interface adapts to this.

- Route alias: `examples/shared-screens/machine-v1/connection/discovery.yaml` · [discovery.md](../../shared-screens/machine-v1/connection/discovery.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Settings] Settings and information > [Detect machine] Detected hardware
- Info screen > [Menu] Main > [Configuration] Configuration > [Machine detection] Detected hardware
- Info screen > [Tune] Tune job > [Adjust flow %] Override adjustment > [Machine configuration] Detected hardware

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1857/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+30/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1878).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−4).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/discovery.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/discovery.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/discovery.yaml 3 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../docs/research/screen-reviews/marlin/discovery.md). Historic evidence; reconcile actual current revision before acting.

# Machine and peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d771ef3edc9e8c21e21b1b0da600835f5c8c5fc30e430afa16790536382c2aed`). The heading ellipsizes to “Machine an…”. The explanation and full Read machine configuration action fit. The first configuration status card is partly below the fold. Back and Stop are separately visible. No request was sent. Current runtime, other geometries and interaction remain open. ## Historical initial 256×144 compact image match The retained JPEG is byte-identical to the [reviewed initial frame](../universal-large/discovery.md). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `dc02ddca74bbefcc54d5be110324562fa6cce4a3bb0dfe54278374b9c2ca533c`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `ff42a5d238791cc1a9cb7903000e0b2390c1a362d60931d8579d9fb326af4f6c` for marlin. The advisory, configuration action and simulated ready source fit. All five detected machine-family flags through Lathe are visible. More content follows the scroll cue. No control was activated. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

Related proposals on resolved shared body: [discovery.md](../../shared-screens/machine-v1/connection/discovery.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
