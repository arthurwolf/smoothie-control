# Start print? — screen design history

**Source:** [print-confirm.yaml](print-confirm.yaml) · ID `print-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `92b88a445d43933b36648af62b10bf2a16bab7897cbabd8803c8f11bfeaa557c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo confirmation before starting a simulated print.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (122), `button` (70), `container` (65), `set_state` (50), `text` (47), `menu_link` (28), `back` (20), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `player play`, `Start print?`, `DEMO · No machine commands`, `Start a local demonstration job?`, `Paused`, `Return to paused print`, `Printing`, `Return to running print`, `Start simulated print`, `Cancel`, `Preheat presets`, `Review before starting`, `Back`, `Home`, `Demo printer`, `Single extruder`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Printing] Printing > [Finish demo print] Print complete > [Print again] Start print?
- Printer status > [Print] Demo files > [Calibration cube · 20 min] File details > [Start print…] Start print?

Outgoing authored navigation targets (sample): `paused.yaml`, `printing.yaml`, `complete.yaml`, `files.yaml`, `preheat.yaml`, `file-details.yaml`, `home.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (2, not a reachability claim): [complete.md](complete.md), [file-details.md](file-details.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+518/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+310/−119).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+87/−9).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+465/−22).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-11-26 · Session input (authorship unverified), Claude agent-a9de3616d8f24af20 item 8ceea881-642d-4004-adcc-84110b90af2a: - source_read_out_of_bounds_traps_cleanly (ptr 65530 len 100 in a 1-page memory, then a real compile of demos/3d-printer/print-confirm.yaml equals native)
- 2026-11-26 · Session input (authorship unverified), Claude agent-a9de3616d8f24af20 item a388ba5d-69b8-4cab-93ba-eb8de346d89e: - Source path is now `"3d-printer/print-confirm.yaml"`; the reader reads `root/"demos"/path`, in both the OOB-trap case and the timeout case.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d=yaml.safe_load(open('demos/3d-printer/print-confirm.yaml'));o=[];texts(d['root'],o);[print(x) for x in o]

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 22. The 800×480 review shows a long combined summary and an unnecessary Review before starting strip. The circle fits all actions in this fixture. At 256×144 the summary wraps and the actual Start/Cancel controls are almost entirely cut at the viewport edge. At 640×172 the three actions fit. This confirmation starts a simulated session only, but it must still identify the correct sample and distinguish review origin. Proposal 1: key_value · accept | standard-14 | Show the selected sample name and chosen_duration as review facts with strong values. Label nozzle and bed as targets in °C, not readings. Use inline pairs on wide and compact groups on round, retaining a compact combined summary where necessary. Remove the hard-coded PLA assertion unless the selected sample explicitly supplies that material; never derive material from targets alone. | Shows exactly which local job and duration will be used and avoids contradictory material claims after preheat. Proposal 2: panel · accept | compact-16 | Reserve a complete fixed Start demo/Cancel row before assigning review viewport height. At 256×144 compact the title and simulation marker, place Back/Home on a measured rail if needed and keep Preheat accessible separately. At 640 retain the three complete actions. At 800 remove Review before starting filler and group review above the decision. Keep primary Start emphasis only in valid idle state. | Restores the actual decision where the current micro render shows only button fragments. Proposal 3: alert · revise | standard-17 | Resolve the reviewed name and duration against the three documented sample pairs and any explicit default initialization. For completion compare against the completed job, rejecting contradictory or deleted identities. Capture the resolved review context and revalidate it together with the idle predicate at activation. Show a nonclosable warning on unresolved data and retain a safe origin-appropriate return. Keep the original running/paused navigation alternatives and exactly the existing five local writes and printing.yaml replacement on valid Start. | A missing sample_id alone cannot invalidate every entry: settings reset explicitly supplies chosen_filename and chosen_duration without setting an ID, and completion currently uses a different filename key. The alert is presentation, not a guard or identity snapshot. Proposal 4: scroll_area · accept | compact-14 | Use a single labeled vertical review viewport for long facts and the Preheat link when required, leaving the final decision and exits accessible. Restore the review focus, selection and scroll after preheat.yaml push/history. Preserve Cancel library→files, Back library→file-details, both completion→complete and both details→back. | Keeps lengthy review content readable without changing origin-specific exits or hiding the commitment controls. Checks/uncertainties: Check cube/20 min, Benchy/1 h 25 min and Bracket/45 min, unknown or changed selection, archived/deleted samples, explicit 0 °C targets and custom asymmetric pairs. Do not claim PLA solely from temperature values. | Exercise idle, running, paused and state changes while returning from preheat.yaml push/history. Test repeated activation and no command on entering review. | Preserve the distinct branches: library Cancel replaces files.yaml, library Back replaces file-details.yaml; completion Cancel/Back replace complete.yaml; details Cancel/Back pop. Home replaces home.yaml. | At 256×144 reserve usable Start demo and Cancel surfaces before the reading viewport. Check wheel and physical reading to the final filename characters, Preheat access and focus restoration. | Inspect the wide idle Print menu_link for details origin: the shown action list has no details branch; do not presume it is a valid exit. | Only the default idle review is rendered. The source does not establish a review snapshot, unified identity initialization, or wide details-origin navigation behavior.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Check material and temperatures together: The review puts PLA beside the selected file and both heater targets. Preheat presets opens the settings before you start.

### Existing Markdown review (recorded at earlier revision) — print-confirm.md
Source: [print-confirm.md](../../docs/research/screen-reviews/demo/print-confirm.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Print confirm Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/print-confirm.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `8479d73ba1808b53301eef9703429f61480604119e4a22f053f69fe7de20351c`. The primary action stacks its icon above Start simulated print, leaving the label close to the bottom border. The introduction and Cancel fit. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The initial Start simulated print action is visible above the footer. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `55330e7e71d614ee4d6a504940e7a207501137096d31bea95bb6c0d31a219c7a`. The [repeat-print review](complete.md#repeat-print-review-and-return) covers the completion entry path. Back and Cancel restore the completed job on that path. The file-library entry retains its original destinations.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
