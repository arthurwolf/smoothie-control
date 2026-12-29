# Stop print? — screen design history

**Source:** [stop.yaml](stop.yaml) · ID `stop` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6f9a633a0d3ee3bfd7ad0f18c5cb495fd94ee54400119a04c464ac1f369f9632` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Old name that forwards straight to stop-confirm.yaml (job_screen = history); the routes shown lead to that screen. Demo confirmation before cancelling a simulated print.

- Route alias: `demos/3d-printer/stop-confirm.yaml` · [stop-confirm.md](stop-confirm.md).
- Argument overrides: `{"job_screen": "history"}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer status > [Paused] Print paused > [Stop print…] Stop print?
- Printer status > [Printing] Printing > [Stop…] Stop print?
- Printer status > [Print] Demo files > [Programs on this Pi] Programs on this Pi > [Stop] Stop print?

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+14/−0).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: .py; cd $S/dg; ln -sfn $P/examples examples; ln -sfn $P/assets assets; ln -sfn $P/contracts contracts; PYTHONDONTWRITEBYTECODE=1 background-run python3 demos/3d-printer/source/author.py 2>&1 | tail -3 | cut -c1-300; cat demos/3d-printer/stop.yaml; for f in demos/3d-printer/*.yaml; do cmp -s $f $P/$f || { echo "$f $(diff $f $P/$f | grep -c '^[<>]')"; }; done; diff demos/3d-printer/stop-confirm.yaml $P/demos/3d-printer/stop-confirm.yaml | cut -c1-250 | head -20; cd $P; git status --short examples/shared-screens/icons assets | head -5 [/external_agent_tool_call]
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: P=/home/arthur/dev/smoothieware/smoothie-control; S=/media/arthur/tmp/smoothie-control-shift-fixes; cd $P; cp $S/dg/demos/3d-printer/stop.yaml demos/3d-printer/stop.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: $s/discovery.yaml b46/examples/interface-sets/$s/discovery.yaml | head -14 | cut -c1-170; done; python3 sync.py b46/examples | tail -1; cd $P; python3 tools/screen-notes/annotate.py 2>&1 | tail -2 | cut -c1-200; head -8 demos/3d-printer/stop.yaml; git diff --stat -- demos/3d-printer/stop-confirm.yaml | tail -1; background-run python3 firmware/tools/audit_sd_links.py | grep -v '"type": "result"' | cut -c1-500; cat /media/arthur/tmp/smoothie-control-shift-fixes/walk46.log | tail -3 | cut -c1-300 [/external_agent_tool_call]
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - Demo: `demos/3d-printer/source/author.py` adds `CONTENT['stop']`, `PARAMETRIC_ROUTES['stop']=('stop-confirm',{'job_screen':'history'})`, a `{'kind':'back','if':'parameters.job_screen == "history"'}` on Return, `job_screen` values `printing,paused,history`, and the stop forwarding page without `return_path`; new file `demos/3d-printer/stop.yaml` (forwarding page; has no "screen notes" header yet → run `python3 tools/screen-notes/annotate.py`), `demos/3d-printer/stop-confirm.yaml` edited to match generator output.
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - The demo got `CONTENT['stop']`, `PARAMETRIC_ROUTES['stop']=('stop-confirm',{'job_screen':'history'})`, a new `demos/3d-printer/stop.yaml` (with its notes header now added) and an updated `stop-confirm.yaml`.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence

No exact source-mapped review found in this pass. This is not a claim the screen was never reviewed. Check the project review index and the shared target, if one exists.

Related proposals on resolved shared body: [stop-confirm.md](stop-confirm.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
