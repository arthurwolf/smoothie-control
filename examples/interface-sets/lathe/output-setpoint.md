# Output setpoint — screen design history

**Source:** [output-setpoint.yaml](output-setpoint.yaml) · ID `lathe-output-setpoint` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ab619495cf659ce5b12f2797f883dd897370e03207af5cccd0851b5b3c132ea3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Enter an exact value for one output (chosen by parameter), for example a temperature or spindle speed, and send or zero it.

- Route alias: `examples/shared-screens/machine-v1/outputs/without-extruder/output-setpoint.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Turning setup] Turning setup > [Spindle] Spindle > [Spindle 0–1] Output setpoint
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Fan] Cooling fan > [Numeric setpoint] Output setpoint
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls > [Hotend] Heater presets > [Numeric setpoint] Output setpoint

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+4026/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+8/−4026).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+14/−2).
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

3.49-inch bar, landscape lathe/output-setpoint.yaml 1 69.5 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/output-setpoint.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/output-setpoint.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/output-setpoint.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/output-setpoint.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/output-setpoint.yaml roobot · 600 px 63.73 64.43 +0.707

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/output-setpoint.yaml · roobot · 600 × 450 62.32 54.54 +12.5%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/output-setpoint.yaml · roobot · 600 56.16 50.47 +10.1% 46

### Existing Markdown review (recorded at earlier revision) — output-setpoint.md
Source: [output-setpoint.md](../../../docs/research/screen-reviews/lathe/output-setpoint.md). Historic evidence; reconcile actual current revision before acting.

# Output setpoint Source is `examples/interface-sets/lathe/output-setpoint.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `1a9088eaceba6301d1116a409ac9e715ed826f327e20f605db0af3acb1d0abae`). The Hotend value, five-degree steps, Apply and Off fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `7aeed7ff48a2fdc95c5cfb4fc7aa9710ef4b3f6a4f0705877a2af570f6a06b4e`. The zero draft, both presets and Apply and Off fit. Historical desktop Lathe browser replay JPEG SHA-256 `03edcd01957eab271d69ca181d00574b8e6897de60b512f524362efcdfce64be`. The draft, presets, output actions and mapping readouts fit. ## Research-led output delivery update **Disposition: improved, partially verified.** Source SHA-256 `a198f390779ec89b31ad377dcb2a530722e6f3ebbebc8673d79ded5f31bf8152`. The [screen design rules](../../../screen-design-rules.md) call for separating actual readings, draft values and delivery outcomes. The shared editor now fixes delivery feedback above its scrolling fields and guards repeated submissions while preserving access to Off. All 30 final-source simulated journeys passed across five output mappings and six display presets. They exercised draft cancellation, disconnect and reconnect, a single Apply, Off while Apply was pending, acknowledgment and refusal, and Back to the synthetic caller's focus. Both messages fit the clip rectangles while both requests were pending and after Off was acknowledged. No machine transport was used. The package's Hotend editor also passed the real browser text-paint check for concurrent feedback at four constrained geometries with the authored theme. See [coverage and packed-target evidence](../coverage.md#output-setpoint-feedback). Native panel painting, additional themes and physical input remain open. The editor now labels the input “Draft” beside the value. Updated source SHA-256 `660c5ac1b326c243f1cca365dbe131ef2a8b4606746a0cd0d5027a19ac966ecf`. The same 30 simulated journeys passed on this revision and both delivery messages remained visible during concurrent feedback. The short-height layout now includes the 640×172 panel. Final source SHA-256 `36fc0a1668f733e9ec33cbdd11f60000af555b1c1ba6e6b6ea213cbb94a32e14`. The five output journeys at this size passed on the updated source, and the Chromium Hotend check showed Draft and both mixed-status captions fully in view.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
