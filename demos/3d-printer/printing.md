# Printing — screen design history

**Source:** [printing.yaml](printing.yaml) · ID `printing` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `611a7370d4856d044230b08723f6b2126890dfd48bd217c1f9b1fd2b3b4a3f84` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer screen during a simulated print, with progress, pause, tune and stop.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (94), `container` (80), `button` (77), `set_state` (66), `text` (49), `menu_link` (28), `icon` (10), `progress` (6), `progress_circular` (5), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `printer`, `Printing`, `DEMO · No machine commands`, `Job`, `session.filename ?? "Calibration cube"`, `Print progress`, `Pause`, `Tune`, `Stop…`, `Advance to 50%`, `Finish demo print`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`.
- Addressable binding references (sample): `session.filename ?? "Calibration cube"`, `session.progress ?? 0`, `unit(session.progress ?? 0,"% complete",0)`, `concat(session.filename ?? "Calibration cube", " · ", unit(session.progress ?? 0,"% complete",0))`, `concat("Printing · ", unit(session.progress ?? 0,"%",0))`.
- Current variant roots: 10 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 31, "shape": "round", "min_width": 360, "min_height": 360}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Printing] Printing
- Printer status > [Paused] Print paused > [Resume] Printing
- Printer status > [Print] Demo files > [Printing] Printing

Outgoing authored navigation targets (sample): `paused.yaml`, `tune.yaml`, `stop-confirm.yaml`, `complete.yaml`, `home.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `settings.yaml`.

Direct incoming source references (30, not a reachability claim): [absolute-move.md](absolute-move.md), [complete.md](complete.md), [demo-move-axis.md](demo-move-axis.md), [display-settings.md](display-settings.md), [extrusion.md](extrusion.md), [fan.md](fan.md), [filament-guide.md](filament-guide.md), [filament.md](filament.md), [files.md](files.md), [home.md](home.md), [homing.md](homing.md), [level-point.md](level-point.md), [leveling.md](leveling.md), [live-iss.md](live-iss.md), [mesh.md](mesh.md), [motion.md](motion.md), [move.md](move.md), [paused.md](paused.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+590/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+321/−154).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+302/−28).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+148/−77).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: mkdir -p /media/arthur/tmp/smoothie-control-shift-fixes/demo-before; cp *.yaml /media/arthur/tmp/smoothie-control-shift-fixes/demo-before/; cd /home/arthur/dev/smoothieware/smoothie-control; timeout 170 python3 demos/3d-printer/source/author.py 2>&1 | tail -2 | cut -c1-200; for f in demos/3d-printer/*.yaml; do cmp -s $f /media/arthur/tmp/smoothie-control-shift-fixes/demo-before/$(basename $f) || echo changed $(basename $f); done | wc -l; grep -c "smoothie:font-size" demos/3d-printer/printing.yaml
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: timeout 170 python3 demos/3d-printer/source/author.py 2>&1 | tail -1 | cut -c1-200; for f in demos/3d-printer/*.yaml; do cmp -s $f /media/arthur/tmp/smoothie-control-shift-fixes/demo-before/$(basename $f) || echo $(basename $f); done | tr '\n' ' '; echo; grep -c "smoothie:font-size" demos/3d-printer/printing.yaml; git status --short demos | head
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; diff /media/arthur/tmp/smoothie-control-shift-fixes/demo-before/printing.yaml demos/3d-printer/printing.yaml | grep '^[<>]' | head -4 | cut -c1-260; for f in demos/3d-printer/*.yaml; do diff /media/arthur/tmp/smoothie-control-shift-fixes/demo-before/$(basename $f) $f | grep '^[<>]'; done | grep -v "font-size\|icon-size" | wc -l

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 23. The idle fixture creates a misleading Printing view: Calibration cube and 0% appear with Pause, Advance and Finish disabled but Stop still exposed. At 800×480 the large progress ring is far from the filename. The circle shows a linear bar and partial Finish row, 256×144 wraps complete onto a second line and hides the action captions, and 640×172 has only Pause and Stop immediately visible. Preserve operational controls ahead of simulation shortcuts. Proposal 1: label · revise | n2 / binding-f151d4c1d0ac76ee | Use an explicit state branch: active running job shows its actual session.filename and validated progress, paused offers its existing paused destination, idle or unknown shows no active demo print or unavailable state. Retain original Pause/Advance/Finish predicates; prevent stale printing-specific Stop review from being presented as an active decision. Keep the existing progress_circular with a11y.label and a known-only value binding on roomy roots; use text for unknown. Author wide-15_running current only for the running destination, with Status normal there. | An explicit phase alone does not correct the enabled Stop route in the non-running fixture. The large ring has no shown required accessibility label, and value fallback zero conflates missing progress with a real start. Proposal 2: stack · accept | standard-17 / compact-16 / binding-81093af475f8fb50 | Group job and percentage closely. On 800×480 share spare height between the operational and simulation rows with equal growth within each row. On 360 round put the percentage with the job above Pause/Stop. On 256×144 use a short demo title and separate compact percentage from a wrapping filename; prioritize a complete Pause/Stop row. On 640×172 put summary and actions side by side, retaining the compact progress primitive and distinct Tune button. | Makes the next operational action visible before demo shortcuts without converting completion to an editor. Proposal 3: scroll_area · accept | compact-14 / compact-15 / compact-17 | Use one labeled vertical fill viewport for secondary actions when they overflow, with a visible trailing affordance and no nested vertical scroller. Keep primary controls and exits outside where measured height permits. | Reaches Finish and Tune continuously rather than shrinking all actions. Checks/uncertainties: Test missing/idle, running 0/49/50/99/100, paused and invalid progress. Preserve the compact linear progress primitive and one adjacent percentage, not a second percentage in the header. | Pause writes paused and corresponding status then replaces paused.yaml. Tune pushes tune.yaml with history. Stop opens stop-confirm.yaml with job_screen=printing without cancelling. | Advance sets only progress=50 when eligible; Finish sets progress=100, idle and simulated completion before replacing complete.yaml. Exercise rapid duplicate activation in simulation. | On 256×144 reveal a complete Pause/Stop pair and physically reach Tune and Finish without scroll-triggered activation. Check short bar, circle and 800 layouts with long active names. | Verify Back/Home replace home.yaml, current job preservation on Tune return and no machine request. | Running and paused renders are missing. No duration history, measured progress source or elapsed-time channel is shown, so time_remaining, timelines and phase charts are unwarranted.

### Historical comparison or proposal — component-adoption-gallery.html #demo-print-ring
Source: [component-adoption-gallery.html](../../docs/component-adoption-gallery.html#demo-print-ring). Historic evidence; reconcile actual current revision before acting.

Keep every simulated print action in view: Earlier version. The screen source has changed since this capture. The ring puts progress beside the filename. Pause, Tune and Stop share the first row, with both demo actions visible below. All 20 presets rendered. Test 241 verifies the painted percentage, checks stale action guards and taps Finish at both 480 and 800 pixels wide.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Reopen Printing after Pause: The saved page still says Printing. Pause and Advance are now disabled. The square view also shows the disabled Finish action. The duplicate Stop entry remains visible.

### Existing Markdown review (recorded at earlier revision) — printing.md
Source: [printing.md](../../docs/research/screen-reviews/demo/printing.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Printing Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/printing.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `46dbd346d33bd598790cc92754d8b0de99558b68b2e6a945932253fd59f85582`. The initial zero-progress display is legible. The Finish demo print text sits close to the right edge; Pause, Tune and Stop have comfortable room. In a later 360 × 360 Chromium frame, the progress simulation buttons precede Pause and push it partly below the initial viewport. A focused runtime regression reproduced the clipped Pause control; an action-order correction is being generated and must be requalified. The regenerated screen now puts Pause, Tune and Stop before the simulated progress shortcuts while retaining the original control identifiers. A 360 × 360 Chromium frame shows Pause and Tune fully; Stop still starts below the initial viewport. PNG SHA-256: `45bdd4226ee4b260a097c21c085e8a4f03a2d78380011577dd7ab86da960ea6c`; screen source SHA-256: `84480e57827b06aaf4316f62f2161c7625463dbfb0acfd93a5bd4c8cec6fe060`. The focused Pause visibility and navigation check passed within a run that had two unrelated motion-test selector failures, and the complete demo package validation passed two tests and 19,230 assertions (receipt `8e1f07f0ee0249ce82428f19644763f5`). The combined runtime retry, Stop access and physical input remain open. After correcting the motion-test selector to target the editor, the combined synthetic runtime retry passed 50 tests and 865 assertions (receipt `e506424d42a9460b9f1274feac177bca`). It verifies that Pause is fully visible on the 360-pixel round view and opens the simulated paused screen without a machine request. Stop access and physical input remain open. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The job name and progress bar fit. The initial action requires scrolling. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `a95cba8135a312fa6477204f290295b96b4a143a973a4c74dd1a36c6eacb8a06`. The [Tune return replay](tune.md#running-print-and-home-return-paths) verifies this screen’s part in the running-print adjustment workflow across 20 display profiles in the bundled engine.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
