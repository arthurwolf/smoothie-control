# Inspect work systems — screen design history

**Source:** [coordinate-systems.yaml](coordinate-systems.yaml) · ID `cnc-coordinate-systems` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2f1eb2750d94f3fd158ae43378703fe6db17649f0bd800dd12b5badfcfe8ec9b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pick which of the work coordinate systems G54 to G59 to look at or use.

- Route alias: `examples/shared-screens/machine-v1/motion/coordinate-systems.yaml` · [coordinate-systems.md](../../shared-screens/machine-v1/motion/coordinate-systems.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems
- CNC operating modes > [Jog] Manual movement > [Probe] Probe and reference > [Inspect work systems] Inspect work systems
- CNC operating modes > [Files] Files > [Review] Review job > [Work system] Inspect work systems

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+873/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−909).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4/−4).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes/b7/examples/interface-sets; python3 ../../../t2.py root cnc/coordinate-systems.yaml cnc/live-network.yaml cnc/axis-info.yaml cnc/cancel-confirm.yaml printer/override-adjust.yaml printer/override-presets.yaml printer/filament.yaml | cut -c1-420 # nofilter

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

3.49-inch bar, landscape cnc/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s20
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s20). Historic evidence; reconcile actual current revision before acting.

Work coordinate systems: Removing a repeated introduction brings all nine choices into view at this size. The grid symbol matches the selector and the footer stays visible.

### Historical comparison or proposal — shift-notes.html #iris-screen-63a0cf25241dc830b7b82aad
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-63a0cf25241dc830b7b82aad). Historic evidence; reconcile actual current revision before acting.

Work system inspection has no current-system cue in this view: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 · blueprint-dark Observed: 800×480 grid shows all G54 through G59.3 equally. G54 has a down glyph indicating input hint; that is not proof G54 is active. No current system evidence visible in this frame. Recommendation: When reported active frame exists, show a distinct text badge (Active) without changing selection; if absent explicitly say active system not reported. Preserve inspection vs activation. This is a follow-up of older work-system notes; compare reported and unavailable cases, not a new independent bug. Component: badge · draft render requested. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-63a0cf25241dc830b7b82aad
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-63a0cf25241dc830b7b82aad). Historic evidence; reconcile actual current revision before acting.

Active work-system ambiguity reproduced: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Observed: All nine tiles are equally styled; G54 has a focus/control hint, not an active-system marker. Recommendation: Repair and render proposed explicit unavailable-state cue. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-1b4678bbe2c2e38f2922196f
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-1b4678bbe2c2e38f2922196f). Historic evidence; reconcile actual current revision before acting.

Round work-system list truncates final options: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Observed: G54 through G59.1 fit; lower entries are clipped with a small down hint. There is no explicit indication of current active system. Recommendation: Keep list with a visible scroll cue and distinguish active/unknown state from focus; verify all nine reachable by real input on round display. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-63a0cf25241dc830b7b82aad
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r6-screen-63a0cf25241dc830b7b82aad). Historic evidence; reconcile actual current revision before acting.

CNC work-system baseline reproduced: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Observed: Exact R5 PNG: all nine systems fit but unknown active system is not explicit. Recommendation: Repair candidate alert ID and verify whether all nine system controls remain available without new clipping. Component candidate: alert. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../docs/research/screen-reviews/cnc/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

# CNC Coordinate Systems Reviewed the default-theme initial browser renders at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized from the harness JPEG to target dimensions, and the two larger geometries were checked in scaled previews. Exact hashes and reproduction are in the [capture matrix](browser-capture-matrix.md). Compact and round show the overflow marker over G55. Round truncates the title to “Work…”. The landscape preview shows G54 through G59. See the [shared cause ledger](../shared-causes.md) for the scroll marker and round title. Alternate themes, focus, scrolling and native behavior remain open where applicable.

Related proposals on resolved shared body: [coordinate-systems.md](../../shared-screens/machine-v1/motion/coordinate-systems.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
