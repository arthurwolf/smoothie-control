# Manual movement — screen design history

**Source:** [motion.yaml](motion.yaml) · ID `laser-motion` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8aa79d2e02148f7fbc326676adc7cee7c7f499996fba27fd64a05ed77df196ea` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Manual movement hub leading to jogging each axis, homing, work coordinates, Z offset and probe.

- Route alias: `examples/shared-screens/machine-v1/common/motion.yaml` · [motion.md](../../shared-screens/machine-v1/common/motion.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Move] Manual movement
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [Motion / offsets] Manual movement
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine > [Move axes] Manual movement

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+984/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+36/−6).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4173/−544).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+9/−4668).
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

3.49-inch bar, landscape laser/motion.yaml 10 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/motion.yaml 21 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/motion.yaml 12 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/motion.yaml 21 5.0 x 5.0

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../docs/research/screen-reviews/laser/motion.md). Historic evidence; reconcile actual current revision before acting.

# Motion Source is `examples/interface-sets/laser/motion.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `f026f7b4046a6ed4a237a18de811bd7dd9e1a1b8bf04abd79fbeccd5ee9caf75`). The historical title truncates. Fine positioning, Travel positioning and Jog X fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `b3389f8e94a04037b342fb1deb7cba9ac668852d386443083e46d9826b9b4e65` for laser. The initial viewport is byte-identical to the frame documented in the [plotter motion review](../plotter/motion.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `655dc57e6e0a2f32a76a990dd383deee79c552f640a0a8a1141be721925c7224`. Four movement destinations fit, and Jog Z starts at the scroll cue.

Related proposals on resolved shared body: [motion.md](../../shared-screens/machine-v1/common/motion.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.
