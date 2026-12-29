# Cancel job? — screen design history

**Source:** [cancel-confirm.yaml](cancel-confirm.yaml) · ID `cnc-cancel-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `231e66a2ffff418040698bfa0323539a921a466f46292d44ca8f973b89fadc05` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before ending the running job. It should make clear which job is affected and offer an obvious way to keep it.

- Route alias: `examples/shared-screens/machine-v1/common/cancel-confirm.yaml` · [cancel-confirm.md](../../shared-screens/machine-v1/common/cancel-confirm.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Cancel job…] Cancel job?
- CNC operating modes > [Job] Job > [Machining monitor] Machining monitor > [Cancel…] Cancel job?
- CNC operating modes > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow > [Review cancellation] Cancel job?

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+519/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+32/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+12/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1853/−188).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−2197).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes/b7/examples/interface-sets; python3 ../../../t2.py root cnc/coordinate-systems.yaml cnc/live-network.yaml cnc/axis-info.yaml cnc/cancel-confirm.yaml printer/override-adjust.yaml printer/override-presets.yaml printer/filament.yaml | cut -c1-420 # nofilter
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== cnc/cancel-confirm.yaml []
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; T=packages/core/src/test; sed -n 44,60p $T/208*.ts; echo ----; sed -n 60,80p $T/210*.ts; echo; sed -n 145,172p $T/210*.ts; echo; sed -n 245,268p $T/210*.ts; echo ---; git diff HEAD --stat -- $T/210*.ts; grep -rhoi "cancel[a-z]* [a-z ]*\(unknown\|confirmed\)[^\"']*\|[^\"']*delivery [a-z ]*" examples/shared-screens/machine-v1/jobs/*.yaml examples/interface-sets/cnc/cancel-confirm.yaml | sort | uniq -c | head -20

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

3.49-inch bar, landscape cnc/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/cancel-confirm.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../docs/research/screen-reviews/cnc/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

# CNC Cancel Confirm Browser default-theme start frame at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Reviewed the compact frame at target dimensions from the harness JPEG and the round and landscape frames in scaled contact sheets. Exact scene hashes and capture reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). The round title truncates to “Cancel…” although the advisory and both choices remain distinguishable. Compact and landscape show the full title and disabled cancel action. No command was sent. See [shared findings](../shared-causes.md) for round titles and the scroll marker. Scrolled, focused, alternate theme and native states remain open where applicable. ## Current simulated cancellation The matching WebAssembly runtime loaded the current reviewed-job guard at 360×360 round, 256×144 and 640×172. It displayed the captured path, emitted one cancellation intent to the fixture, and displayed the observed cancelling state. A repeated activation while pending emitted no second request. Changing the reported path disabled the control and showed the reopen instruction. Disconnect likewise disabled cancellation and prompted reconnection. These checks exercised button focus and synthetic snapshots. Real controller response and rendered fit remain open.

Related proposals on resolved shared body: [cancel-confirm.md](../../shared-screens/machine-v1/common/cancel-confirm.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
