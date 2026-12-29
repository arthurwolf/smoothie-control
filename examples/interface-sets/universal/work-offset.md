# Select work system — screen design history

**Source:** [work-offset.yaml](work-offset.yaml) · ID `universal-work-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f52e80b314af3e5a0a8786eeea11074cebeecb4390c65e43d7a46b654bdcfc7c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See the active work coordinate system, switch between G54 to G59 and start setting an origin.

- Route alias: `examples/shared-screens/machine-v1/motion/work-offset.yaml` · [work-offset.md](../../shared-screens/machine-v1/motion/work-offset.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Work system] Select work system
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system
- Machine dashboard > [Tasks] Turning preparation > [Select work system] Select work system

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1041/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+63/−21).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−1083).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−4).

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

3.49-inch bar, landscape universal/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/work-offset.yaml 2 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../docs/research/screen-reviews/universal/work-offset.md). Historic evidence; reconcile actual current revision before acting.

# Work offset Source is `examples/interface-sets/universal/work-offset.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `36f6b43a222a0c0668dee025fead0da61a73d7b2da0c63b282b66f942e2a021f`). The historical title truncates. Select coordinate system and the unknown index fit. The separate zeroing warning reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `5e13b252c10cdb7dc2440252de6ab03d3f9d6abd696698654cca16cad232777e`. Offset status and zeroing guidance fit; a partial next label sits behind scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `bade5e1a96ced756c1cb7dc6e206094bc5f6d34ec4ea1272ba414e4484b38cc3`. All six coordinate actions, status and zero-review link fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

Related proposals on resolved shared body: [work-offset.md](../../shared-screens/machine-v1/motion/work-offset.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
