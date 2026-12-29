# Home Z offset — screen design history

**Source:** [z-offset.yaml](z-offset.yaml) · ID `printer-z-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d6ffdeac2d55495399a695cd612c50f82857982666319bbd38d40d369670ca81` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Route alias: `examples/shared-screens/machine-v1/common/z-offset-alt.yaml` · [z-offset-alt.md](../../shared-screens/machine-v1/common/z-offset-alt.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Z offset] Home Z offset
- Printer dashboard > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Home Z offset] Home Z offset
- Printer dashboard > [Hotend] Heater presets > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration > [Home Z offset] Home Z offset

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+541/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2283/−127).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+9/−2701).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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

2.41-inch printer/z-offset.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/z-offset.yaml 6 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/z-offset.yaml 3 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-10
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-10). Historic evidence; reconcile actual current revision before acting.

Home Z offset: Home Z offset follows the configured axis identifier so a renamed vertical axis can still use the correct mounted-machine position and edit action. Session transcript line 23771. Live Z adjustment and Home Z offset use the configured Z axis. Live Z remains available during a controller-reported hold when the profile allows in-job adjustment. Before route examples/interface-sets/printer/z-offset.yaml · source SHA-256 3bc406377046fc12b4de215b928ae2438d9cf5b7d089d4c4dfb2349b973192bf After route examples/interface-sets/printer/z-offset.yaml · source SHA-256 9cd29cbb8d15077d270ed255f4ca3583b3e98630aaf8748c23c63e34c018f168

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../docs/research/screen-reviews/printer/z-offset.md). Historic evidence; reconcile actual current revision before acting.

# Z offset Source is `examples/interface-sets/printer/z-offset.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `cc8f41a7122cd195d1ae1d31f4af88f414813b33e6d7c13e8246267a1ac79279`). The home offset warning and draft value fit. Apply and related controls require scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `7f23177154faf34b5b32008427b1e9159fdca3c2d7c33b6c2f093e954323d043`. The homing and persistence warning, zero draft and Apply action fit. Historical desktop Printer browser replay JPEG SHA-256 `db14baf086618d4c74c6b1a9f15b4f6141bae1ab8b1cfe53b85377a4ba238fac`. The warning, draft and Apply fit.

Related proposals on resolved shared body: [z-offset-alt.md](../../shared-screens/machine-v1/common/z-offset-alt.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
