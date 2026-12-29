# Reference axes — screen design history

**Source:** [homing.yaml](homing.yaml) · ID `printer-homing` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bb4eca09847bfa69889ee82391f2e98580bfd1f75e2cc39517e138f733b3e499` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Home each axis and see which axes are currently referenced.

- Route alias: `examples/shared-screens/machine-v1/common/homing.yaml` · [homing.md](../../shared-screens/machine-v1/common/homing.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Move] Manual movement > [Reference] Reference axes
- Printer dashboard > [Move] Manual movement > [Jog X] Jog axis > [Reference X] Reference axes
- Printer dashboard > [Hotend] Heater presets > [Available tools] More controls > [All preparation] Prepare machine > [Reference] Reference axes

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+624/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+54/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3098/−259).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3489).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-09 · Session input (authorship unverified), Claude c0017e38-2133-4f8c-ba7b-030baebd06db item 63288e98-5009-4757-beb0-26ccafdfa7ce: directly continues "I was exploring the review UI DOM ... to automate screenshots" for the goal: "show as many screenshots/screen renders as needed to understad for wit was before and how it would be aafter". Targets: `examples/interface-sets/printer/homing.yaml`, `.../universal/axis-info.yaml` (or `printer`/`cnc` equivalents that exist), and `.../printer/peripherals.yaml`, at `layout-panel`, `layout-round`, `layout-micro`, `layout-short`, `layout-long-bar`, `layout-narrow`, `layout-workspace`. Then verify the peripherals fan list (1, 2 and 3 fans), then assemble the HTML page. If you need specific detai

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

3.49-inch bar, landscape printer/homing.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/homing.yaml 6 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/homing.yaml 6 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/homing.yaml 6 6.9 x 3.7

### Historical comparison or proposal — panel-design-study.html #s8
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s8). Historic evidence; reconcile actual current revision before acting.

Reference axes: The home symbol ties the heading to the axis commands. Each reading and its button share a row that can grow into the spare height.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../docs/research/screen-reviews/printer/homing.md). Historic evidence; reconcile actual current revision before acting.

# Homing Source is `examples/interface-sets/printer/homing.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `1282be1a0df05fdbed419ce15b9dd897b1d652bc12c6b64a6f28cf867678fe34`). The physical-movement warning and Home X fit. Home Y reaches the scrolling boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `bef61f9c14bf2a4e1e3b5f235237c460a9b9c4f59c0c8e8ef2b2d61c7cc73e79`. The travel warning and all three home actions fit. Historical desktop Printer browser replay JPEG SHA-256 `3984be81c5b4bbad43e27ca5ed4abfa381a757396854e44e48514839002da01f`. The clearance warning and all three home actions fit. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

Related proposals on resolved shared body: [homing.md](../../shared-screens/machine-v1/common/homing.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.


### V08 — Reference request indicator (2026-12-26)

Arthur requested a visible in-icon spinner while a home/reference request is pending, across all applicable families and sizes. See [V08 scoped candidate and coverage](../../../docs/research/v08-reference-spinner.md). Shared typed presentation preserves the existing request, guard, warning, caption and delivery meanings; no inference of physical progress. Candidate staged, not applied or visually verified.
