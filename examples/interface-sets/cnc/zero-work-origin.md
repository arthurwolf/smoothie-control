# Zero work origin — screen design history

**Source:** [zero-work-origin.yaml](zero-work-origin.yaml) · ID `cnc-zero-work-origin` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `dcea3f3cb1f47a04a0501ec6ba6fa13748e803641c722e1843eb4f3a8fb83500` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes of a chosen work coordinate system (parameter) at the current position.

- Route alias: `examples/shared-screens/machine-v1/motion/zero-work-origin.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Set G55 origin…] Zero work origin
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [G54] Work coordinates > [Set G54 origin…] Zero work origin

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2424/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4062/−2388).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−4087).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−1).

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

3.49-inch bar, landscape cnc/zero-work-origin.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/zero-work-origin.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/zero-work-origin.yaml 6 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/zero-work-origin.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch cnc/zero-work-origin.yaml 2 52.9 x 5.4

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-16
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-16). Historic evidence; reconcile actual current revision before acting.

Zero work origin: Origin confirmation uses the configured axis identifiers so the pictured axis choices and the axis sent in the request stay aligned. Session transcript line 28423. Work coordinate screens show mapped readings for the active coordinate system and explain how to view readings for an inactive system. Zero-origin confirmation follows the configured axis identifiers. Before route examples/interface-sets/cnc/zero-work-origin.yaml · source SHA-256 becbd033833e919c8e8dbf3a509bd26c8c3cf7f91d0e68a6c8995fbf18a5b6d7 After route examples/interface-sets/cnc/zero-work-origin.yaml · source SHA-256 b6cd3b3630e58cedb69374bd8020d8725d548ff25026a49594815599a4f139b7

### Existing Markdown review (recorded at earlier revision) — zero-work-origin.md
Source: [zero-work-origin.md](../../../docs/research/screen-reviews/cnc/zero-work-origin.md). Historic evidence; reconcile actual current revision before acting.

# CNC Zero work origin Historical initial browser replay of `zero-work-origin.yaml` with the synthetic CNC profile and default theme. The [capture matrix](browser-capture-matrix-2.md) records the original scenes at 256×144, 360×360 round and 1280×720. The historical visit retained G59 arguments from the previous alias, so the screen matches the G59 task visually. Test direct fresh entry and explicit parameterized callers. No coordinate or machine action was activated. Other themes, native rendering and physical input remain open. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · A05/A06 origin review context expiry
8/8 native G55 inspection/review paths preserve target and active register, passive G56 update disables all zero controls. CNC tiny active G56 reading clipped. Isolated title-only proposal shows Reopen G55 · Active G56 in 7/7 affected layouts, explicit unknown/stale/session-replacement warnings in six additional compact cases; no guard/event changes or origin action. [Evidence and exact proposal](../../../docs/research/shift-notes-iris-20261224/A05-A06-ORIGIN-REVIEW-EXPIRY-20261229.json). Owner/pixel review pending.
