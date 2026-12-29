# Inspect work systems — screen design history

**Source:** [coordinate-systems.yaml](coordinate-systems.yaml) · ID `printer-coordinate-systems` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `116bf480f8da025d70841aaf1fbfc45207da2b46cb70bf26258185585c932430` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pick which of the work coordinate systems G54 to G59 to look at or use.

- Route alias: `examples/shared-screens/machine-v1/motion/coordinate-systems.yaml` · [coordinate-systems.md](../../shared-screens/machine-v1/motion/coordinate-systems.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems
- Printer dashboard > [Move] Manual movement > [Probe] Probe and reference > [Inspect work systems] Inspect work systems
- Printer dashboard > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates > [Tool selection] Tool selection > [T0 details] Tool > [Work coordinate systems] Inspect work systems

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+873/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−909).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+19/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−3).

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

3.49-inch bar, landscape printer/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #trial1
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#trial1). Historic evidence; reconcile actual current revision before acting.

Work coordinate systems: My assessment Missed improvement. Compact spacing brings G59.1 and G59.2 fully above the footer at 360 px. The count rises from eight complete buttons to ten. The larger labels also differ despite the model’s explanation. Kilo The labels version is unchanged from the original and compact shrinks the G-code buttons, so neither improves label readability.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../docs/research/screen-reviews/printer/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

# Coordinate systems Source is `examples/interface-sets/printer/coordinate-systems.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `661356e2548e077231f6a1c5c3e4a651ecb76c2ba8579feb4465cad7f037324d`). The historical title is truncated after Work coordinate…. The Work origins card and G54 link are readable. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The rebuilt browser with the shared round title layout paints the complete Work coordinate systems title on two lines at 360×360. Work origins, G54 and the footer remain visible. Matched configuration at 256×144 and 1280×720 paints the full title on one line. Scene PNG SHA256 values are `0cfb59d8512f2abd2dabc3592fb7f5b59854949ea617373ff6ea3750a34ca875` (round), `2ffcfe6ae21713737ada2991c7e612b12f2599e904a5cde8501b3bc22ddd152a` (compact) and `fbf4d31ace8b5db8158a3b6817c15e90fe96be2d027492792c1df71c73175b2f` (wide). This is an additional consumer of the [shared heading repair](../host/round-header-fit.md). Historical compact Printer browser replay JPEG SHA-256 `24d68d8508423630360162df33278cf7576ac50942f80b8dddb56da5837a8708`. Origin guidance and G54 fit above the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `a6c7f1f6d8cdb2c23154a576d1c9a7d758d9a178e0b4db9b4a07e2bf901e56d7`. All six coordinate links fit.

Related proposals on resolved shared body: [coordinate-systems.md](../../shared-screens/machine-v1/motion/coordinate-systems.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
