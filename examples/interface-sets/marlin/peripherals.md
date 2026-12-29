# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `marlin-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `79f785ea4f2b21d49c7d5e6a68d20eb3422abea201cb152ab8552c6bf7fbf578` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Route alias: `examples/shared-screens/machine-v1/common/peripherals.yaml` · [peripherals.md](../../shared-screens/machine-v1/common/peripherals.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Info screen > [Menu] Main > [Configuration] Configuration > [More controls] More controls > [Installed peripherals] Installed peripherals

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+930/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1933/−423).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−2442).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/peripherals.yaml 5 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/peripherals.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/peripherals.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/peripherals.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../docs/research/screen-reviews/marlin/peripherals.md). Historic evidence; reconcile actual current revision before acting.

# Installed peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c812ead7ef2c6aca160fd06c6e07babd1c2455fa0827e29729067475c067272b`). The heading truncates. Precision output controls, Hotend and Heated bed fit. The next link meets the historical scroll marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/peripherals.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `8f6e615cc4caa17b863fe12a799e0fc5e0b400500e653b4a89194bb66f0dcbe8`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `7fa31f00e365fb1ae674e06afba0c85594e57d82aa3fbf592349c344cadf9ba3` for marlin. Four peripheral links fit. Spindle reaches the scroll edge above Back and Stop. No control was activated.

Related proposals on resolved shared body: [peripherals.md](../../shared-screens/machine-v1/common/peripherals.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
