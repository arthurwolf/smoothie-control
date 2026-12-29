# Select work system — screen design history

**Source:** [work-offset.yaml](work-offset.yaml) · ID `prusa-work-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7b4b4ad7eff92ac176ef309b1a40d320e2531a19ba3cc79864170639a7f987cf` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See the active work coordinate system, switch between G54 to G59 and start setting an origin.

- Route alias: `examples/shared-screens/machine-v1/motion/work-offset.yaml` · [work-offset.md](../../shared-screens/machine-v1/motion/work-offset.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system
- Home > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates > [Work system] Select work system
- Home > [More controls] More controls > [All preparation] Prepare machine > [Work origin] Select work system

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

3.49-inch bar, landscape prusa/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch prusa/work-offset.yaml 2 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../docs/research/screen-reviews/prusa/work-offset.md). Historic evidence; reconcile actual current revision before acting.

# Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7c9b6e3086bb35df5d38d8b611ef3ab49115babd31650422f398f44622ff4d71`). The heading truncates. Select coordinate system, the unknown offset index and the complete text distinguishing selection from zeroing fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop tool and coordinate review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/work-offset.md#historical-desktop-tool-and-coordinate-review). No control was activated. JPEG SHA-256 `9ab81f2b9fb3ecddef0b9f48fd1560b75744c44ce07c6dca3d1f92c04618aea6`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `9e9086603b5fb1397bf63c84c48c39a18cf44f248bb3ad96a01a7e77ccd4b236` for prusa. The coordinate selector, unavailable index and separate-zeroing explanation fit above Back and Stop. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

Related proposals on resolved shared body: [work-offset.md](../../shared-screens/machine-v1/motion/work-offset.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
