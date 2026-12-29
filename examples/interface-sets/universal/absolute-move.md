# Absolute move — screen design history

**Source:** [absolute-move.yaml](absolute-move.yaml) · ID `universal-absolute-move` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2a6287fed133e4d089d09ae89b800e1fed922b304f69482250732a886b8159bb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move the tool head to a chosen XY position by tapping a map of the machine bed. The tap must be armed first, so check the arm state, the position readout and what happens when the position is unknown.

- Route alias: `examples/shared-screens/machine-v1/common/absolute-move.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [XY map] Absolute move
- Machine dashboard > [Move] Manual movement > [Jog X] Jog axis > [XY map] Absolute move

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3859/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3847).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-10 · Session input (authorship unverified), Claude a8dfe415-5784-471e-a9c0-247fcd9c9013 item be77f840-d67a-4362-9630-ce517504f21d: - docs/research/kilo-screen-review/case-source.test.ts (NEW): test that universal/absolute-move.yaml resolves to shared/machine-v1/common/absolute-move.yaml. Failed before fix, passes after (1 pass, 4 expects).
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: for f in ['examples/shared-screens/machine-v1/common/absolute-move.yaml','examples/interface-sets/universal/absolute-move.yaml','examples/interface-sets/universal-small/absolute-move.yaml']:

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

2.41-inch universal/absolute-move.yaml 5 12.0 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/absolute-move.yaml 5 6.6 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/absolute-move.yaml 5 5.4 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/absolute-move.yaml 5 26.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/absolute-move.yaml verre · 172 px 47.39 49.41 +2.019

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/absolute-move.yaml · verre · 172 × 640 50.42 45.18 +10.4%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/absolute-move.yaml · verre · 172 43.51 41.05 +5.7% 38

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
