# Move axis — screen design history

**Source:** [move-axis.yaml](move-axis.yaml) · ID `cnc-move-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8e79f6e048514c3f2b6621bfca3197737f344836874ac49cc56ab4e6849702e3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis with fine or travel steps (both chosen by parameter).

- Route alias: `examples/shared-screens/machine-v1/motion/move-axis.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis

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

3.49-inch bar, landscape cnc/move-axis.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/move-axis.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/move-axis.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/move-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch cnc/move-axis.yaml 4 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — move-axis.md
Source: [move-axis.md](../../../docs/research/screen-reviews/cnc/move-axis.md). Historic evidence; reconcile actual current revision before acting.

# CNC Move Axis Reviewed the initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md). The synthetic fixture resolves this route to A fine, matching the axis-specific alias. The configured-units captions wrap on compact and lose their last line on round. Landscape shows both move labels and observations. See the [shared findings](../shared-causes.md). Alternate themes, focused, scrolled, disabled and native states remain open where applicable. See the [shared A-axis caption repair](axis-move-caption-fit.md) for the current browser evidence and open native checks. ## Current A coarse browser frames With source SHA-256 `1cb61000fe064adbc4dc21338302aae4d1285ba844d4e633bf6129b5d30f34f6` and a synthetic degree-configured A axis, the 256 × 144 and 360 × 360 frames showed the position in degrees, the Jog A destination and the explanation that rotary movement uses degree steps. The visible captions and Back/Stop controls fit in both inspected frames. PNG hashes were `9d596e0ef88d9c00af5fc1eb314a3e009162647ff126d90613bce158a4619972` and `2abd8586accc85f81b833e31459da9f0e44024934bf1c473366f684d95414008`; the browser reported no console or network errors. These frames do not verify actual controller support, input activation or physical panel readability.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
