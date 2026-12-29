# Move axis — screen design history

**Source:** [move-axis.yaml](move-axis.yaml) · ID `laser-move-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `06d9cf018060782744572819823fb829a842fcadffc8069a33059afc12a5a17f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis with fine or travel steps (both chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/motion/move-axis.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Laser workflow > [Move] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2565/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+6405/−2489).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−6470).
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

3.49-inch bar, landscape laser/move-axis.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/move-axis.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/move-axis.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/move-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/move-axis.yaml 4 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — move-axis.md
Source: [move-axis.md](../../../docs/research/screen-reviews/laser/move-axis.md). Historic evidence; reconcile actual current revision before acting.

# Move axis Source is `examples/interface-sets/laser/move-axis.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `17da3fa338e9665f646a44711c1df918af272fd6890a1c9e14227b6d108898c7`). The fine captions split after “configured” and the last word is clipped. The position and configured-units guidance remain readable. The [shared A-axis caption repair](../cnc/axis-move-caption-fit.md) covers the complete shorter captions. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `0f86109ef593690ab6fc4767e680a4d91f808e52ea6de2c3707bf933514e5789` for laser. The initial viewport is byte-identical to the frame documented in the [marlin move-a-fine review](../marlin/move-a-fine.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `3f0b8bfd705f89e65c5f5273d9fc4710b732b70023a59623ad534ac63e3aa619`. The fine A labels wrap and the second line is clipped by the button. See the [shared generated caption repair](../cnc/axis-move-caption-fit.md) for the 11 consumers and existing replay coverage.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M183/M184 fine/coarse and coordinate frame comparison
Actual retained laser Z route: 9/9 fine, coarse and return, explicit destination increment and mode; switch focus reveals it. Machine reading/label is clipped in 8/18 initial fine/coarse layouts; active work system not shown. Isolated paired-row v1 loses the other reading on an absent map, rejected. V2 shows both frames with G55 in 9/9 known layouts and preserves independent readings in 9/9 missing-state cases. Motion action geometry and gates unchanged; no movement activation, owner and compositor review pending. [Evidence and exact patch](../../../docs/research/shift-notes-iris-20261224/M183-M184-FINE-COARSE-PAIRED-COORDINATE-20261229.json).
