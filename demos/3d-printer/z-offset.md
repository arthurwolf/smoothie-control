# Live Z offset — screen design history

**Source:** [z-offset.yaml](z-offset.yaml) · ID `z-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `dfe047b9ee7a58a7744aa7469d7784f8fcfb6c7c287032406bfb74173ea431cb` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer live Z offset entry.

- Root kind: `container`.
- Component/node kinds in current source: `container` (68), `navigate` (58), `text` (47), `button` (30), `menu_link` (28), `back` (10), `number_input` (10), `set_state` (10), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `ruler measure`, `Live Z offset`, `DEMO · No machine commands`, `Local offset (mm)`, `Z offset mm`, `Bed leveling`, `First-layer adjustment`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`, `Printing`, `Print`, `Prepare`.
- Addressable binding references (sample): `screen.local_z_offset`.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Tune] Tune print > [Live Z offset] Live Z offset

Outgoing authored navigation targets (sample): `leveling.yaml`, `tune.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `settings.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+493/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+319/−124).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+136/−11).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+79/−20).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 31. The centered zero is readable but does not communicate the hundredth-millimeter adjustment scale. The 800×480 field dominates width while Bed leveling is left-aligned on a half row and First-layer adjustment consumes a separate strip. The circle has substantial unused space. At 256×144 Bed leveling is below the fold, while the bar fits both controls. The offset is screen-local, not Z position or an applied compensation. Proposal 1: stepper_input · revise | local_z_offset_input | Trial it on 800 and the broad round chord only after verifying editor arbitration. Use label Fine offset, min −2, max 2, step 0.01, decimals 2, unit ' mm', wrap false, a distinct bind key and controlled value screen.local_z_offset. On change copy the stepper's stored numeric value to local_z_offset only. Retain local_z_offset_input as the exact editor. If concurrent edits cannot be prevented or readouts disagree, omit the stepper. | Stepper_input contains two focusable buttons and its own noneditable readout. Its generic Increase/Decrease labels and lack of an edit-in-progress event make a duplicate control potentially misleading or destructive to an unfinished numeric edit. Proposal 2: stack · accept | standard-15 / local_z_offset_input / standard-19 | Center a measured exact-entry and fine-adjustment cluster on 800×480 and the 360 middle chord. Place the Bed leveling helper beneath with moderate height; on 640×172 use side-by-side editing and helper regions. Remove the separate First-layer adjustment strip; keep functional exits fixed. | Uses blank space for the offset instead of giving the helper equal visual priority. Proposal 3: label · revise | standard-15 / compact-14 | Use a persistent foreground Local offset (mm) label and a measured contrasting exact field with sign, decimal and input-hint clearance. Where necessary show a separate formatted local echo using fmt(screen.local_z_offset,2), avoiding duplication with an added stepper. Retain the demo indicator; omit directional copy unless actual demo semantics establish it. | The primitive's supported fixed-decimal formatting is not shown; label cannot format an adjacent number_input through an invented decimals prop. Negative: closer is an unverified convention, not necessary procedural copy. Checks/uncertainties: Exercise −2.00, −0.01, 0.00, 0.01 and 2.00, rounding, repeated changes, disabled ends, unfinished text, cancellation and restoration. | Inspect the true tap areas, signed accessible step amounts, keyboard and physical input on all four sizes. | Bed leveling pushes leveling.yaml with history; retain offset and valid draft on return. Menu Back replaces tune.yaml, history Back pops and Home replaces home.yaml. | Assert no machine request, jog, session write, saved-setting write or invented Apply. | Initial screen.local_z_offset seeding, editor focus signals, native numeric formatting and the direction convention are not demonstrated.

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../docs/research/screen-reviews/demo/z-offset.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Z offset Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/z-offset.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `35edf05d84ca7ffcac987abef115c0d3fb3ef0cfb0dc552d197406752430d1bc`. The editable value touches the upper-left border. The instructions and Bed leveling action fit. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The editor fits. The help beneath it is clipped at the scroll edge. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `78ea3fc784a69fa91c6c3bb877e45ac6840235de118cc020c1c1741a8884eaa3`. ## Local edit and return The bundled demo's Live Z offset editor now preserves the last committed value when an operator cancels a subsequent draft. The canonical demo author binds the editor to screen-local state and generates the shared adaptive roots. Simulated keyboard replay through the authored Tune route covered all 20 profiles with the bundled engine. Before the fix, committing −0.7 mm and canceling a second edit reset the field to 0 mm in every profile. After regeneration, all 20 retained −0.7 mm, stayed on Live Z offset when canceling the draft and returned to Tune on the next Back. No machine or plugin activity was emitted. Current native application and physical input verification remain open. ## Touch scrolling and Bed leveling route Bundled-engine replay confirmed the editor and Bed leveling action were both fully visible on entry in 18 of 20 display presets. At 256×144 and 640×172, continuous touch scrolling exposed both controls in full while Back and Home held their positions. A simulated touch at the visible Bed leveling action opened Leveling in all 20 profiles without issuing machine or plugin activity. The authored Leveling Back action went to Prepare in all 20 profiles, losing the Live Z offset caller. A keyboard Back at the direct Tune-entry fixture also reported no previous screen after the replacement transition. Keep continuous scrolling for the tested geometry. The return route needs caller-aware verification and repair from both Tune and Prepare. These are scene and interaction results using synthetic measurement, with host paint and physical input still open. The demo author now opens Bed leveling from Live Z offset, Prepare and Settings with history and uses that history for the destination’s Back button. The regenerated layouts passed 60 simulated touch-entry and Back journeys across all three callers and all 20 profiles. Each restored its caller and the Bed leveling control’s previous viewport position. Live Z offset also retained the committed −0.7 mm value in all 20 cases. No machine or plugin activity was emitted. This checks the direct Bed leveling return; routes through individual leveling corners and the mesh retain their separate qualification. The [Tune return replay](tune.md#running-print-and-home-return-paths) verifies this screen’s part in the running-print adjustment workflow across 20 display profiles in the bundled engine.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
