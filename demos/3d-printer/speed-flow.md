# Speed and flow — screen design history

**Source:** [speed-flow.yaml](speed-flow.yaml) · ID `speed-flow` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bd39a378c198d535c9575b89d112ec17435251f0b9f22631b5bf93e234975e12` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer speed and extrusion flow multipliers.

- Root kind: `container`.
- Component/node kinds in current source: `container` (88), `navigate` (48), `set_state` (38), `text` (33), `menu_link` (28), `button` (20), `number_input` (20), `slider` (18), `back` (10), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `gauge`, `Speed and flow`, `DEMO · No machine commands`, `Speed %`, `Speed percent`, `Flow %`, `Flow percent`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`, `Printing`, `Print`, `Prepare`.
- Addressable binding references (sample): `range_demo_adjust_speed`, `session.speed ?? 100`, `range_demo_adjust_flow`, `session.flow ?? 100`.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Tune] Tune print > [Speed and flow] Speed and flow

Outgoing authored navigation targets (sample): `tune.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `settings.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+492/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+429/−120).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+85/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+531/−179).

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

Catalogue case 25. The existing controls already implement the recommended arrangement: a labeled horizontal slider and a contrasting exact number_input at the right. The different 100% thumb positions are correct because Speed spans 10–300 while Flow spans 50–150. At 800×480 and 360 round the group is stranded toward the top. Both 256×144 and 640×172 show all four controls, with little spare height at 144p. Proposal 1: slider · revise | range_demo_adjust_speed / range_demo_adjust_flow | Preserve the two original controlled value expressions, bind keys, change handlers and independent exact inputs. Use large 72 px sliders at 800 and medium 56 px on the circle only where the entire row and glyphs fit. Retain small 40 px on short roots. Do not bind the thumb to raw incomplete text. Synchronize through accepted numeric changes; require verified editor-state support before suppressing competing adjustment during an unfinished edit. | The slider's bind is a screen-local number, but its controlled value is session-backed. An unfinished number_input edit is not automatically the same value as that session key, and the documented slider events cannot detect an unrelated editor entering or leaving edit mode. Proposal 2: stack · accept | demo_adjust_speed / demo_adjust_flow | Center the two-row block in the usable body on tall panels, stretch each pair across the available chord with equal row growth and a visible gap. Keep the two small rows together above the exits at 256×144. Give each exact field a persistent edit cue with digit and focus clearance. | Uses the blank region for legibility and hit area rather than adding presets or arbitrary filler. Checks/uncertainties: Test Speed 10/15/100/295/300 by 5 and Flow 50/51/100/149/150 by 1. Check that each action exclusively updates its intended session key, including rapid alternation and redraw. | Measure the slider's 120 px minimum horizontal canvas plus quarter-width field, gap and focus ring at both extrema. Confirm short roots retain both rows without obscuring the simulation marker or exits. | Check exact entry, rejection, cancellation, keyboard navigation and touch/encoder adjustment. Maintain show_value=false to avoid duplicate readouts. | Use a noninteractive edit cue only where the package has a suitable asset and it clears digits, cursor and hints. Do not replace exact inputs with a knob, range_slider or stepper. | Verify menu Back replaces tune.yaml, history Back pops, Home replaces home.yaml; no implicit Apply, persistent settings or hardware writes. | Only the 100% state is shown. Active numeric draft semantics, actual gesture arbitration and restored edits across detours require runtime evidence.

### Historical comparison or proposal — panel-changes.html #ranked-13
Source: [panel-changes.html](../../docs/panel-changes.html#ranked-13). Historic evidence; reconcile actual current revision before acting.

Speed and flow: Speed and flow each have a slider and an exact input.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Printer demo · Speed and flow: Speed and flow each have a slider and an exact input.

### Existing Markdown review (recorded at earlier revision) — speed-flow.md
Source: [speed-flow.md](../../docs/research/screen-reviews/demo/speed-flow.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Speed flow Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/speed-flow.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `debf3d33f18cd998f857b1d2660c970b2fbcc70092d8c165b511d0266f0cfe01`. Both editable 100 values touch the upper-left borders. Unit and explanatory captions fit. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The first editor fits and the second caption is clipped by the boundary. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `0473f48f48dda8e041272c2239d3c5fae54503ecbcdb42bc76ee9cbbfba2ff7d`. The [Tune return replay](tune.md#running-print-and-home-return-paths) verifies this screen’s part in the running-print adjustment workflow across 20 display profiles in the bundled engine. [Committed adjustment replay](tune.md#committed-adjustment-values) verified that the entered values survive returning to the simulated job and reopening this screen on all 20 profiles.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
