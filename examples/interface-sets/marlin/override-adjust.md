# Override adjustment — screen design history

**Source:** [override-adjust.yaml](override-adjust.yaml) · ID `marlin-override-adjust` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d5713de8f52d3c4f0922a2ae3085882c17ebe8da969aa2f29702ee6cdff9f622` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Change one running override (feed, flow or laser speed, chosen by parameter) in steps.

- Route alias: `examples/shared-screens/machine-v1/overrides/with-extruder/override-adjust.yaml` · [override-adjust.md](../../shared-screens/machine-v1/overrides/with-extruder/override-adjust.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Tune] Tune job > [Adjust flow %] Override adjustment
- Info screen > [Tune] Tune job > [Presets] Override presets > [Review draft] Override adjustment
- Info screen > [Menu] Main > [Filament settings] Filament > [Print flow] Override controls > [Precision adjustment] Override adjustment

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2847/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4818/−1746).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−5906).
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

2.41-inch marlin/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch marlin/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — panel-random-check.html #s23
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s23). Historic evidence; reconcile actual current revision before acting.

Feed adjustment: Identical · 0 pixels changed (0.00%) The value, step controls and disabled Apply button match exactly.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../docs/research/screen-reviews/marlin/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

# Feed % Historical round browser first frame at 360×360 with the synthetic profile (JPEG `983cc724ff2fc1288f4489c754390365f98f8e32793319c96700bcb3c8626ffd`). The editor presents the requested percentage, symmetric decrement and increment, and a separate dimmed Apply control. More readouts follow in the scroller. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical initial 1280×720 desktop image match The retained JPEG is byte-identical to the [reviewed initial frame](../laser/adjust-feed.md). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `ea8a09d8b8a4c5034b5c1b9aa7815d07f3ad7a3b3b11bfa6e531d0197ac7e4c1`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `027ce670e3f5ae4f802dcfcb350e8c662dde340798662ad93c7497dcf60b6970` for marlin. The requested percentage, 100 value, both adjustments and Apply fit above the scroll cue and fixed footer. No control was activated.

Related proposals on resolved shared body: [override-adjust.md](../../shared-screens/machine-v1/overrides/with-extruder/override-adjust.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
