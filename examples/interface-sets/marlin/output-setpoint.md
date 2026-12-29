# Output setpoint — screen design history

**Source:** [output-setpoint.yaml](output-setpoint.yaml) · ID `marlin-output-setpoint` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `403d349fd9686da69386c376c2269250d5474342a620d21020342f0ec9c651eb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Enter an exact value for one output (chosen by parameter), for example a temperature or spindle speed, and send or zero it.

- Route alias: `examples/shared-screens/machine-v1/outputs/with-extruder/output-setpoint.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Tune] Tune job > [Fan] Cooling fan > [Numeric setpoint] Output setpoint
- Info screen > [Menu] Main > [Temperature] Temperature controls > [Hotend] Heater presets > [Numeric setpoint] Output setpoint
- Info screen > [Settings] Settings and information > [Health] Machine health > [All observations] Readings and controls > [Spindle] Spindle > [Spindle 0–1] Output setpoint

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+4026/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+8/−4026).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+13/−1).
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

3.49-inch bar, landscape marlin/output-setpoint.yaml 5 33.2 x 2.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/output-setpoint.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/output-setpoint.yaml 7 12.6 x 2.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/output-setpoint.yaml 7 9.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch marlin/output-setpoint.yaml 7 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/output-setpoint.yaml roobot-dark · 600 px 65.56 66.94 +1.381

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/output-setpoint.yaml · roobot-dark · 600 × 450 64.19 55.99 +12.8%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/output-setpoint.yaml · roobot-dark · 600 55.17 52.25 +5.3% 41

### Existing Markdown review (recorded at earlier revision) — output-setpoint.md
Source: [output-setpoint.md](../../../docs/research/screen-reviews/marlin/output-setpoint.md). Historic evidence; reconcile actual current revision before acting.

# Output setpoint default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e8797df9431b0a64a93210bf400fa89721c196314028abc6e69cf98cbd55ae2b`). The default Hotend °C title, zero input, signed five-degree steps and separate Apply and Off actions fit. Readbacks require scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/output-setpoint.md#browser-initial-1280720-desktop). SHA-256 `762366ae75efd42cc8b1973b6dafeb1cbadf933176707dd4d614cf70952a7253`. Interaction and alternate states require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `d160a3a814a2d09bef61dccdc893a3c531ac31511592280344615127cd5d7b88` for marlin. The 0 value, both adjustment buttons, Apply guidance, Apply and Off fit. The observations continue below the scroll cue. No control was activated. ## Research-led output delivery update **Disposition: improved, partially verified.** Source SHA-256 `6d93012d96aa48454b84a34a141cee6a0543e8ff8329dec0b367ae35f2170ec7`. The [screen design rules](../../../screen-design-rules.md) call for separating actual readings, draft values and delivery outcomes. The shared editor now fixes delivery feedback above its scrolling fields and guards repeated submissions while preserving access to Off. All 30 final-source simulated journeys passed across five output mappings and six display presets. They exercised draft cancellation, disconnect and reconnect, a single Apply, Off while Apply was pending, acknowledgment and refusal, and Back to the synthetic caller's focus. Both messages fit the clip rectangles while both requests were pending and after Off was acknowledged. No machine transport was used. The package's Hotend editor also passed the real browser text-paint check for concurrent feedback at four constrained geometries with the authored theme. See [coverage and packed-target evidence](../coverage.md#output-setpoint-feedback). Native panel painting, additional themes and physical input remain open. The editor now labels the input “Draft” beside the value. Updated source SHA-256 `3504ee23f54bb38952ff2406b7d0a003be972869be143b92c73bc1ba97056b27`. The same 30 simulated journeys passed on this revision and both delivery messages remained visible during concurrent feedback. The short-height layout now includes the 640×172 panel. Final source SHA-256 `d627d0148cb7ed3be6a5e56ccc65f471be8d5c26bc9238adcad74a3284d46d0c`. The five output journeys at this size passed on the updated source, and the Chromium Hotend check showed Draft and both mixed-status captions fully in view.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
