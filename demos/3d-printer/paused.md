# Print paused — screen design history

**Source:** [paused.yaml](paused.yaml) · ID `paused` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a16f4299214aadfaae821780a488742381463cff364e5e90f4918cbe80dfdc69` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer screen while the simulated print is paused.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (78), `container` (68), `button` (50), `text` (42), `menu_link` (28), `set_state` (20), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `player pause`, `Print paused`, `DEMO · No machine commands`, `Simulated tool parked.`, `Resume`, `Change filament`, `Stop print…`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`, `Printing`, `Print`, `Prepare`.
- Addressable binding references (sample): `concat(session.filename ?? "Calibration cube", " · ", unit(session.progress ?? 0, "%", 0))`, `concat("Paused · ", unit(session.progress ?? 0,"%",0))`.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Paused] Print paused
- Printer status > [Printing] Printing > [Pause] Print paused
- Printer status > [Print] Demo files > [Paused] Print paused

Outgoing authored navigation targets (sample): `printing.yaml`, `filament.yaml`, `stop-confirm.yaml`, `home.yaml`, `paused.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (30, not a reachability claim): [absolute-move.md](absolute-move.md), [complete.md](complete.md), [demo-move-axis.md](demo-move-axis.md), [display-settings.md](display-settings.md), [extrusion.md](extrusion.md), [fan.md](fan.md), [filament-guide.md](filament-guide.md), [filament.md](filament.md), [files.md](files.md), [home.md](home.md), [homing.md](homing.md), [level-point.md](level-point.md), [leveling.md](leveling.md), [live-iss.md](live-iss.md), [mesh.md](mesh.md), [motion.md](motion.md), [move.md](move.md), [paused.md](paused.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+506/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+269/−123).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+224/−20).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+104/−45).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; rg -n "query_kind: ?homing|\"query_kind\": ?\"|'query_kind'" examples/interface-sets/*.py examples/shared-screens/author.py | cut -c1-220 | head -20; rg -n -A14 "status_refresh_delivery" examples/interface-sets/printer/job.yaml | head -60 | cut -c1-200; rg -n "demo_job|demo_progress|demo_file" demos/3d-printer/paused.yaml | head -5 | cut -c1-250; rg -n "corner_" demos/3d-printer/mesh.yaml | head -4 | cut -c1-250
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; sed -n 20,140p native/core/src/runtime.cpp | cut -c1-240; sed -n 850,885p examples/interface-sets/generate.py | cut -c1-300; rg -n "homing_delivery" examples/interface-sets/*.py packages native web --glob '!*/generated/*' | cut -c1-200 | head; rg -n "job_name|set_state.*\"file\"|key: \"(file|job)" demos/3d-printer/{print-confirm,file-details,paused}.yaml | head | cut -c1-260; sed -n 60,100p demos/3d-printer/paused.yaml | cut -c1-200

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 19. Every capture says Print paused while showing a disabled Resume and a default Calibration cube at 0%. This is consistent with direct idle fixture entry, not proof of an actual paused job. The wide layout has room to improve separation, the circle and bar show all actions, and the 144p view hides Change filament below the scroll cue. The main risk is presenting stale job-specific actions as current. Proposal 1: empty_state · accept | standard-14 | When session.demo_print is not paused, replace the paused-job body with a short state-specific explanation. For running offer View printing via the existing printing route; for idle offer Printer status. Keep ordinary exits available. Suppress stale Resume and paused-specific Stop in this branch; do not auto-resume or fabricate Calibration cube. | Explains the disabled Resume seen in every supplied image and prevents review of a nonexistent paused job. Proposal 2: label · revise | compact-14 | In the genuine paused branch show a short foreground Paused state with a separate wrapping monospace active filename and one percentage from validated session.progress. Show Job name unknown or Progress unknown where missing. Keep the existing simulation qualifier and omit all parked-tool claims. | A single label cannot provide robust wrapping, independently styled progress and an unrestricted filename. The placeholder about a parked tool is unsupported even for a paused session. Proposal 3: panel · accept | standard-17 | Give Resume primary emphasis only in the valid paused branch, place Change filament as a clearly labeled navigation peer and separate warning-styled Stop print… with a gap and visible border. At 640 use a measured action row; at 256 use a compact layout with complete action surfaces. Recheck paused state at activation. Retain Resume's running/status writes and replace, filament push/history, and Stop replace with job_screen=paused. | Reduces misactivation while preserving the existing stop confirmation and local-only workflow. Proposal 4: scroll_area · accept | compact-17 | If micro actions overflow, give the action block a single continuous viewport with fixed job identity and exits. Reveal Change filament fully on focus with a visible scroll cue. | Keeps the intervention route accessible without shrinking Resume/Stop. Proposal 5: menu_link · accept | wide-15_paused | Mark the paused menu link current on the genuine paused destination and Status normal; preserve existing conditional links, replace targets and shell dimensions. Verify the inactive-entry branch separately. | Corrects misleading section feedback on wide hosts without a new navigation control. Checks/uncertainties: Test direct idle, missing and invalid state, running and actual paused sessions at 0%, intermediate progress and missing progress. Use state-specific empty content without automatically changing session or navigation. | Check Resume remains guarded at activation and sets demo_print running and the existing status before replacing printing.yaml once. Change filament pushes filament.yaml with history; Stop replaces stop-confirm.yaml with job_screen=paused and does not itself cancel. | Exercise return from filament and stop review, including a state change while away, rapid taps and physical activation. Both original Back and Home replace home.yaml. | On 256×144 reveal Change filament without moving exits or shrinking the two primary actions. Check broad round chords, long captions and wide menu current-state styling, including the inactive fallback. | Confirm zero machine requests and no inferred automatic resume. | A genuine paused capture, wide rail layout and runtime focus handling after the active branch disappears have not been supplied. The 0% fallback is not evidence of a current print.

### Historical comparison or proposal — component-adoption-gallery.html #printer-sidebar
Source: [component-adoption-gallery.html](../../docs/component-adoption-gallery.html#printer-sidebar). Historic evidence; reconcile actual current revision before acting.

Find the paused job in the sidebar: The sidebar now highlights Paused on the same screen as Resume and Change filament. Previously it pointed to Status. Printing and Paused kept the same enabled controls in 42 paired simulations across seven display sizes and three job states. This corrects an existing menu link.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Reopen a paused page without an active print: Resume is disabled when the restored page has no paused job. The old title remains visible.

### Existing Markdown review (recorded at earlier revision) — paused.md
Source: [paused.md](../../docs/research/screen-reviews/demo/paused.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Paused Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/paused.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `6e712ee238559e3dad8b96b2d1b14ac3427407691447e79958850d21b482d820`. The Resume emphasis, caution and all return/stop actions are visible. There is a large gap between the initial status and the caution. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The caution fits but only the top of Resume is visible initially. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `34753eb67dfb7603ead2f809976299a8184398f08ea9ee502bb0a132239e22c6`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
