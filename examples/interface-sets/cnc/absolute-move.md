# Absolute move — screen design history

**Source:** [absolute-move.yaml](absolute-move.yaml) · ID `cnc-absolute-move` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c89917148a3c8bb78f147efb61323c4a910b14f193a8be6c33a6737cbd16baa5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move the tool head to a chosen XY position by tapping a map of the machine bed. The tap must be armed first, so check the arm state, the position readout and what happens when the position is unknown.

- Route alias: `examples/shared-screens/machine-v1/common/absolute-move.yaml` (target not in current authored inventory).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [XY map] Absolute move
- CNC operating modes > [Jog] Manual movement > [Jog X] Jog axis > [XY map] Absolute move

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3859/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3847).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-08 · Session input (authorship unverified), Claude 9f6f03c0-6360-41c1-a695-2b8379f86b99 item 0ce948cb-6908-4de1-b154-3f0e06c360a7: tted version. 5. Problem Solving: Groups 001 and 002 complete and viewed at all eight layouts for all eleven sets after the last change; all 1506 screens decode. Group 003 started: cnc sheet viewed. Defects seen on `cnc/absolute-move.yaml`: oversized "Arm tap move" button on workspace/panel; map canvas with blank margins (workspace) and a narrow tall map with blank sides on round 360; footer buttons "XY" and "Go" have no icons; "Ba…" truncated in the small-round footer; short 480x220 has blank area under the Arm button and repeats "Idle"; long-bar puts XY/Go on top with a blank rig
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: M cnc/absolute-move.yaml
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type":"result","source":"cnc/absolute-move.yaml","target":"adaptive","pack":"compiled/adaptive/cnc/absolute-move.scpk","bytes":727}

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

2.41-inch cnc/absolute-move.yaml 5 12.0 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/absolute-move.yaml 5 6.6 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/absolute-move.yaml 5 5.4 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch cnc/absolute-move.yaml 5 26.9 x 5.4

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
