# Stop print? — screen design history

**Source:** [stop-confirm.yaml](stop-confirm.yaml) · ID `stop-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `93b2440734d07a2a82cc23898c154d242306fb6fc5e3d86b09d6b5fe444a579b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo confirmation before cancelling a simulated print.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (108), `container` (68), `text` (57), `button` (40), `set_state` (30), `menu_link` (28), `back` (20), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `alert triangle`, `Stop print?`, `DEMO · No machine commands`, `Typical panels confirm cancellation.`, `Stops only the simulated print.`, `Stop simulated job`, `Return to job`, `Cancel the current demonstration?`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`, `Printing`, `Print`.
- Addressable binding references (sample): `concat(session.filename ?? "Calibration cube", " · ", unit(session.progress ?? 0, "%", 0))`.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Paused] Print paused > [Stop print…] Stop print?
- Printer status > [Printing] Printing > [Stop…] Stop print?
- Printer status > [Print] Demo files > [Programs on this Pi] Programs on this Pi > [Stop] Stop print?

Outgoing authored navigation targets (sample): `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (2, not a reachability claim): [paused.md](paused.md), [printing.md](printing.md).

Shared body for 1 explicit aliases: [demos/3d-printer/stop.yaml](stop.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+524/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+426/−135).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+105/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+128/−47).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; (timeout 100 python3 firmware/tools/audit_sd_links.py --help | head -20); sed -n 1,60p packages/browser-platform/src/test/support/folder_inventory.ts; cat demos/3d-printer/stop-confirm.yaml | head -60 | cut -c1-220; grep -n "stop-confirm" demos/3d-printer/*.yaml | cut -c1-120 | head -5
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: $d/stop.yaml || echo NO; }; done; cat examples/interface-sets/cnc/stop.yaml | head -30; ls demos/c6-compact demos/plugin-hello; grep -n "^parameters" -A8 demos/3d-printer/stop-confirm.yaml; grep -c "variants\|min_width" demos/3d-printer/stop-confirm.yaml; head -20 demos/3d-printer/load.yaml; ls demos/3d-printer/source; grep -rln "stop-confirm" demos packages web firmware tools examples docs/*.md 2>/dev/null | grep -v node_modules | head; git log --oneline -3 -- examples/interface-sets/universal-small/package.yaml; git grep -c "connection/discovery" HEAD -- examples/interface-sets/universal-small e
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: demos/3d-printer/stop-confirm.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: /3d-printer/source/author.py|cut -c1-260; sed -n 355,368p examples/interface-sets/final_pages.py | cut -c1-240; sed -n 70,95p firmware/tests/tooling/test_shared_screen_authoring.py; grep -n "Return to job\|Keep job" -A5 demos/3d-printer/stop-confirm.yaml | grep -o 'events.*' | cut -c1-260 | sort | uniq -c; grep -n '"stop-confirm"' -A70 demos/3d-printer/source/content.json | grep -n "target\|if" [/external_agent_tool_call]
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d='demos/3d-printer/stop-confirm.yaml'
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: thon3 demos/3d-printer/source/author.py 2>&1 | tail -3 | cut -c1-300; cat demos/3d-printer/stop.yaml; for f in demos/3d-printer/*.yaml; do cmp -s $f $P/$f || { echo "$f $(diff $f $P/$f | grep -c '^[<>]')"; }; done; diff demos/3d-printer/stop-confirm.yaml $P/demos/3d-printer/stop-confirm.yaml | cut -c1-250 | head -20; cd $P; git status --short examples/shared-screens/icons assets | head -5 [/external_agent_tool_call]
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: s/discovery.yaml | head -14 | cut -c1-170; done; python3 sync.py b46/examples | tail -1; cd $P; python3 tools/screen-notes/annotate.py 2>&1 | tail -2 | cut -c1-200; head -8 demos/3d-printer/stop.yaml; git diff --stat -- demos/3d-printer/stop-confirm.yaml | tail -1; background-run python3 firmware/tools/audit_sd_links.py | grep -v '"type": "result"' | cut -c1-500; cat /media/arthur/tmp/smoothie-control-shift-fixes/walk46.log | tail -3 | cut -c1-300 [/external_agent_tool_call]
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - Demo: `demos/3d-printer/source/author.py` adds `CONTENT['stop']`, `PARAMETRIC_ROUTES['stop']=('stop-confirm',{'job_screen':'history'})`, a `{'kind':'back','if':'parameters.job_screen == "history"'}` on Return, `job_screen` values `printing,paused,history`, and the stop forwarding page without `return_path`; new file `demos/3d-printer/stop.yaml` (forwarding page; has no "screen notes" header yet → run `python3 tools/screen-notes/annotate.py`), `demos/3d-printer/stop-confirm.yaml` edited to match generator output.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 26. All four rendered views show the fallback Calibration cube at 0%, a disabled Stop and generic Return. That is not a valid active-job review. The wide screen repeats the cancellation question below its card; the round and bar place the consequence after the choices, while 144p does not show it initially. The actual action cancels a simulated session, not a real printer or a local Pi program. Proposal 1: label · accept | standard-14 / standard-15 / compact-14 / compact-15 | Bind a concise foreground summary to demo_print and the active session filename/progress. Show No active demo print for idle instead of presenting Calibration cube as active. For running or paused show state, job identity and valid percent, then Stops only the simulated print before the buttons. Remove the redundant standard-20 question. Keep the demo indicator. | Clarifies scope and why Stop is unavailable without adding a modal or alarm. Proposal 2: stack · revise | standard-17 / standard-18 / compact-16 / compact-17 | Use a centered measured stack with a durable simulated-job consequence before the choices. Keep a visible safety-minded Return action first in the verified traversal order, with separate destructive styling and a persistent disabled border on Stop. Use compact Stop demo? and complete two-button bounds at 256×144. Preserve existing button IDs and branch actions; require runtime evidence for initial focus rather than assuming a stack prop. | The grouped layout is sound, but stack itself cannot assign initial focus. A job_screen=history entry can originate from Programs on this Pi, making the simulated-only distinction especially important. Checks/uncertainties: Check genuine running and paused sessions, explicit 0%, intermediate progress, absent filename/progress, idle and changed state during review. Stop must remain unavailable outside running/paused. | Confirm only explicit Stop writes demo_print=idle, status=Simulated print cancelled and progress=0, followed by one home.yaml replacement. No machine stop, output action or Pi-file operation. | Test Return and Back for job_screen=printing, paused and history, including stop.yaml alias. Non-history navigation follows actual session phase; history pops. Home must not cancel. | Check Keep printing and Stay paused fit as complete labels at 256×144 and within the round chord, with physical hints and in both themes. | Test accidental repeated input and return from a paused job without automatic resume. A second sheet, slide or hold would not improve this existing simulation confirmation. | Actual active-job layouts, initial focus policy and the Pi caller's surrounding context are unseen. Missing state defaults to idle in navigation but does not prove a job existed.

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-34
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-34). Historic evidence; reconcile actual current revision before acting.

Stop print?: The demo confirmation keeps the selected file and simulated progress visible while the operator decides whether to stop. Session transcript line 55089. Printer-demo pause, stop confirmation and completion show the selected file and simulated progress beside the available actions. Before route demos/3d-printer/stop-confirm.yaml · source SHA-256 a108eb9b5b06226a4abf8b37f5ebd33925c0b384546e579f83cad5a0ce9bbfe8 After route demos/3d-printer/stop-confirm.yaml · source SHA-256 ec66d20e9cedd25a4c2a81d6d380d4709f27cbb37dfdc1b7e5e0fd342e49ce46

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Decline Stop while paused: Stay paused tells you what happens when you leave this confirmation. The simulated print is halfway through Calibration cube.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Decline Stop while printing: The same button reads Keep printing when the print is running. Compare it with Stay paused above.

### Existing Markdown review (recorded at earlier revision) — stop-confirm.md
Source: [stop-confirm.md](../../docs/research/screen-reviews/demo/stop-confirm.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Stop confirm Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/stop-confirm.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `816b966fa8196a66a73228cf708406e74a33d9fd5c519f4cd6fd91e82bd53b20`. The warning copy and both actions remain distinct. Stop simulated job has tight horizontal padding and its icon is close to the edge. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The warning text fits but the Stop action is below the initial scroll window. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `3c9551da704d96705cdf4ae802a67a4bc3c28c9a966787eff96fed2f9bf168a5`. ## Return from a paused job A keyboard replay of the current demo selected Benchy from media, started the simulated job, advanced to 50% and checked both running and paused entries into Stop print. Before the repair, selecting Return to job or Back while paused opened Printing in all 20 profiles, although the session was still paused. The demo author now passes a validated running or paused caller into the confirmation. Back and Return to job go to that caller, and explicit Stop still goes Home. All 120 bundled-engine journeys passed after regeneration (20 profiles × two callers × three actions). The non-stop paths retained Benchy and 50% progress, confirmed directly after return or after explicit Resume. No machine or plugin activity was emitted. Browser and native host verification remain open. ## Cancellation outcome on short displays After a confirmed stop, the 256×144 and 640×172 Home screens omitted the cancellation outcome because their short variant omits the body status. The short Home footer now shows “Simulated print cancelled” after a confirmed stop. It otherwise keeps the local demo label and uses the existing footer geometry. Across the same 120 scene journeys, all 40 confirmed stops now produced the complete status node on entry to Home, including the four previously missing cases. All 80 non-stop returns still preserved the job. Host text paint and physical input remain open. Chromium opened the current imported demo at 390 px host width in Fit mode and replayed the paused Return to job and Back paths, explicit Resume at 50%, and confirmed Stop. All three profiles (256×144, 800×480 and 360×360 round) reached Home with the complete accessible label and no page errors. The retained host used the focus-echo diagnostic guard. Text range bounds fit at 800×480. At 256×144 and round, the range’s font box extended slightly above the element, so the rendered footer crops were inspected and showed the complete readable cancellation text. Native paint and the firmware-only long-bar host remain open. ## Current compact and round frames Current source SHA-256 `ec66d20e9cedd25a4c2a81d6d380d4709f27cbb37dfdc1b7e5e0fd342e49ce46`. At 256 × 144 the simulated-stop action, demo warning and Back/Home are visible; Return to job is in the scrolling content. At 240 and 360 pixel round sizes both Stop demo and Return to job are visible. A compact shared-engine replay activated simulated Stop, returned Home with the cancellation result in bounds, and emitted no machine request (receipt `a24679526dc943589b5576f112c39c0c`). Return-to-job input, other states and physical panel acceptance remain open. | Geometry | PNG SHA-256 | | --- | --- | | 256 × 144, paused return | `fb93a12eb61c6f018de26a00920bf64aa95799551b6ef4d0a2d398e5aea074aa` | | 240 × 240 round | `2840fb66f0d88f17a9dd8a7defb7fdc0f9ce23fdb0a30a4edf240a0b4a0e7788` | | 360 × 360 round, paused return | `da5a90e1d94e9a7db393a0bb4232262c55316f2cbcdedafd97ad0e1acfa6d3e0` |

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
