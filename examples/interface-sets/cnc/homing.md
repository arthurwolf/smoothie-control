# Reference axes — screen design history

**Source:** [homing.yaml](homing.yaml) · ID `cnc-homing` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a104865cc788f088216654daaf4b13d837f3f155ba2474087b18e8da307faa70` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Home each axis and see which axes are currently referenced.

- Route alias: `examples/shared-screens/machine-v1/common/homing.yaml` · [homing.md](../../shared-screens/machine-v1/common/homing.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Reference] Reference axes
- CNC operating modes > [Setup] Milling preparation > [Reference] Reference axes
- CNC operating modes > [Jog] Manual movement > [Jog X] Jog axis > [Reference X] Reference axes

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+624/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+54/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3098/−259).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3489).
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

3.49-inch bar, landscape cnc/homing.yaml 6 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/homing.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/homing.yaml 8 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/homing.yaml 8 6.9 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-11
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-11). Historic evidence; reconcile actual current revision before acting.

Reference axes: Reference controls use configured axis identifiers for both reported status and the requested Home action. A renamed axis retains its corresponding command. Session transcript line 27610. Reference axes, machine status and probe and calibration screens use the configured axis identifiers. Homing sends the selected configured axis, and position readings show their reported units. Before route examples/interface-sets/cnc/homing.yaml · source SHA-256 9a1f659b71d8f577b70d35a18f4683c92022e5622a6008035c68130ba10fb302 After route examples/interface-sets/cnc/homing.yaml · source SHA-256 2ab5614965b58bce9b03d7015ab00755dfd53036ff95cca7a6c4f843f472587f

### Historical comparison or proposal — research-screen-comparisons.html #comparison-19
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-19). Historic evidence; reconcile actual current revision before acting.

Reference axes: Reference axes keeps reference status beside the corresponding Home action and fits the Refresh caption on one line. Session transcript line 91081. Reference axes keeps the axis status readable beside each Home action and fits the Refresh footer label on one line in full-size layouts. Before route examples/interface-sets/cnc/homing.yaml · source SHA-256 9a1f659b71d8f577b70d35a18f4683c92022e5622a6008035c68130ba10fb302 After route examples/interface-sets/cnc/homing.yaml · source SHA-256 2ab5614965b58bce9b03d7015ab00755dfd53036ff95cca7a6c4f843f472587f

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../docs/research/screen-reviews/cnc/homing.md). Historic evidence; reconcile actual current revision before acting.

# CNC Homing Reviewed the initial default-theme browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG. Round and landscape were checked in scaled previews. Exact hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). Round truncates Reference / home and places the marker over the bottom of Home Y. Compact and landscape show Home X, Y and Z. No homing action was sent. See the [shared findings](../shared-causes.md) for the round heading and scroll marker. Alternate themes, scrolled, focused and native states remain open where applicable. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

Related proposals on resolved shared body: [homing.md](../../shared-screens/machine-v1/common/homing.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.


### V08 — Reference request indicator (2026-12-26)

Arthur requested a visible in-icon spinner while a home/reference request is pending, across all applicable families and sizes. See [V08 scoped candidate and coverage](../../../docs/research/v08-reference-spinner.md). Shared typed presentation preserves the existing request, guard, warning, caption and delivery meanings; no inference of physical progress. Candidate staged, not applied or visually verified.
