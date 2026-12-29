# Filament — screen design history

**Source:** [filament.yaml](filament.yaml) · ID `filament` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `330ad24cdc987ad53183779366df63233717580158c710fc923525b3bca68ef3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer filament menu for loading, unloading and preheating.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (88), `container` (64), `button` (60), `text` (42), `menu_link` (28), `back` (10), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `stack 2`, `Filament`, `DEMO · No machine commands`, `Nozzle target`, `Load filament`, `Unload filament`, `Preheat first`, `Extrusion settings`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`, `Printing`, `Print`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Paused] Print paused > [Change filament] Filament
- Printer status > [Prepare] Prepare > [Filament] Filament
- Printer status > [Prepare] Prepare > [Move axes] Move axes > [Filament setup] Filament

Outgoing authored navigation targets (sample): `filament-guide.yaml`, `preheat.yaml`, `extrusion.yaml`, `prepare.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (5, not a reachability claim): [extrusion.md](extrusion.md), [filament-guide.md](filament-guide.md), [move.md](move.md), [paused.md](paused.md), [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+462/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+16/−16).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+330/−124).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+206/−27).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+86/−5).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 8. The 800×480 two-by-two arrangement is appropriate for four direct routes. The remaining blank space can improve row height. On the 360 circle Extrusion settings is cut at a scroll boundary; 256×144 shows only Load and 640×172 nearly two rows. Nozzle target 0 °C alone does not explain Unload availability. The menu allows unknown filament to open the guide, whereas confirmation there requires Loaded. Proposal 1: key_value · accept | binding-a9ded00e9cd5a644 | Split the concatenated line into independently bound Nozzle target and Filament facts. Use the demo session values, displaying an explicit unknown when either is absent rather than coercing absence to 0 °C. Preserve an actual numeric zero with its unit. On roomy rectangles pair the facts horizontally; on compact roots use short, readable terms with measured wrapping. | Lets the operator distinguish a setpoint from a measurement and choose an appropriate guide without entering it just to discover filament state. Costs some width otherwise left unused. Proposal 2: label · revise | standard-16, compact-15 | Keep the existing Unloaded-only disabled predicate and history push. When empty, show a short adjacent Already empty reason if the state line alone is insufficient. For unknown, indicate Filament unknown beside the available guide and show the Loaded prerequisite at the guide's disabled confirmation. Do not invent a stricter menu gate. | A separate explanation for every unknown state would duplicate the proposed Filament fact and displace actions on short panels. The menu and guide deliberately have different guards. Proposal 3: tag · accept | binding-a9ded00e9cd5a644, n3 | When demo_print is paused, separate a noninteractive Paused tag from the filename and reported demo progress. Keep the simulation qualifier and a readable job identity; show missing progress explicitly instead of substituting zero. Reserve a distinct line or wrapping region so long names do not push target units out of view. | Keeps the interruption context visible without a new machine-status strip or an oversized progress graphic. Proposal 4: stack · accept | standard-15, standard-16, standard-17, standard-18, compact-14, compact-15, compact-16, compact-17 | Retain the 800×480 two-by-two order, grow both rows equally into spare height and center each icon/caption group. At 640×172 try the same two columns with a compact header/context and two full target rows; if necessary use a fixed right exit rail after measuring labels. Stack on the circle and narrow rectangle unless equivalent full targets fit. Apply page-wide peer sizing including offscreen labels. | Exposes more of the four direct routes without the extra tap of a submenu. The two-column version is conditional on full caption and target fit. Proposal 5: scroll_area · accept | compact-14, compact-15, compact-16, compact-17, compact-19, compact-20 | Keep the four destinations in one continuously scrolling body wherever measured reflow still overflows. Show a visible scrollbar clear of captions, reveal complete focused rows and preserve the existing Back/Home exits outside the viewport. Reserve the circle's bottom chord for those exits. | Makes Extrusion settings and Preheat reliably reachable without squeezing buttons or introducing pages. Checks/uncertainties: Bind facts directly to session.nozzle and session.filament with null checks. Use compact text instead of forcing two inline key_value expansions onto a narrow chord. Verify explicit reset zero, missing target and mixed states. | Show the Paused tag only on session.demo_print=paused; it is a fixed-height noninteractive tag, not a live job widget. Keep the active filename in wrapping mono text and use valid progress only. | Check every push: filament-guide.yaml with the correct operation, preheat.yaml and extrusion.yaml, all with return_path=history. No implicit heating, filament mutation, start or resume. | Inspect touch gaps and focus reveal through Extrusion settings on all four geometries, with long filenames and translated labels; restore previous scroll on return. | Verify menu Back replaces prepare.yaml, history pops to the actual caller including paused, and Home replaces home.yaml. | No paused or disabled fixture is rendered. Missing initial target values versus an established zero default and the dimensions of populated status groups need confirmation.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Change filament without losing the paused job: The menu keeps the filename, progress and nozzle target above the actions.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

See when the extruder is empty: Unload filament is disabled after a simulated unload. The nozzle target is zero.

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../docs/research/screen-reviews/demo/filament.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Filament Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/filament.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `b446d416f545e95a6dadfec6dcc52769a3289d2b6eaca9e288c99df1cf0fd5a0`. The workflow description and four action labels fit. The primary grouping is clear in the initial frame. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The first action fits and the next is only partly visible. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `aac46010d3a9a60832b0b8b64695dc8e7b01ecc676b12548af26073808fc851e`. ## Paused-job and Prepare returns The retained engine reproduced wrong returns in all 76 completed baseline journeys before the replay process was interrupted. Back from Filament opened Prepare when the operator had entered from a paused print. Routes through Preheat and Custom targets could also lose the Filament caller. The canonical demo now uses history for the filament workflow and its detail screens, with direct-entry fallbacks. The generated screens passed 200 keyboard scene journeys across 20 profiles, two entry points and five paths (direct, load, unload, extrusion via Load, and preheat via Custom targets). Every path returned through Filament to the original caller. Paused journeys retained Benchy and 50% progress, confirmed after explicit Resume. No machine or plugin activity was emitted. Browser and native host verification remain open. ## Browser interaction At a 390 px host width, the retained production Chromium host imported the current package and played the paused workflow through Load, Unload, Extrusion and Preheat with Custom targets. Back restored the paused screen and explicit Resume showed 50% progress. A separate Prepare journey returned from the Load guide through Filament to Prepare. The 800×480 and 360×360 round Fit paths passed. The 256×144 exact-size path passed on rerun after an intermittent Back attempt did not reach Resume. The paths used the focus-echo diagnostic guard and had no page errors on the completed runs. The intermittent case, fresh host build and native input remain open. ## Current compact and round frames Current source SHA-256 `667e90233ea508e895d6b2882575dd2c38c241e39e6754acd9fdc9a7d1a33867`. Chromium captures show the demo warning, filament actions and Back/Home controls. The 256 × 144 layout initially shows Load filament; the 240 and 360 pixel round layouts show Load, Unload and Preheat first, with more actions in the continuous list. Menu and history entry variants have identical initial compact and 360-pixel frames. Selection, scrolling, return focus and physical input remain open. | Geometry | PNG SHA-256 | | --- | --- | | 256 × 144 | `cedf44a5ea6d8db6b348744716b003103fdb368c37b32875be35fbde57854c33` | | 240 × 240 round | `4a864f9dcb4fe9d16dc4a432c361e588f10fa68b6622cbb97c3ad149997772f8` | | 360 × 360 round | `57e67a8c5242b573dfe49ba8d0cac56dbe854b9b97c7b8273d8c89f8b7f74440` |

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
