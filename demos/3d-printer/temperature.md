# Temperature — screen design history

**Source:** [temperature.yaml](temperature.yaml) · ID `temperature` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `49b4f192ebb1b5427b2a50ab03e034ac57183e7a5adbd929e4b1de6c820e7103` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer nozzle and bed targets.

- Root kind: `container`.
- Component/node kinds in current source: `container` (73), `navigate` (58), `text` (57), `button` (40), `set_state` (40), `menu_link` (28), `back` (20), `number_input` (20), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `thermometer`, `Temperature`, `DEMO · No machine commands`, `Nozzle target (°C)`, `Nozzle target °C`, `Bed target (°C)`, `Bed target °C`, `Disable simulated heaters`, `Material presets`, `Thermal controls`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`.
- Addressable binding references (sample): `session.nozzle ?? 200`, `session.bed ?? 60`.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Temperature] Temperature
- Printer status > [Tune] Tune print > [Temperature] Temperature
- Printer status > [Prepare] Prepare > [Preheat material] Preheat > [Custom targets] Temperature

Outgoing authored navigation targets (sample): `preheat.yaml`, `prepare.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (3, not a reachability claim): [preheat.md](preheat.md), [prepare.md](prepare.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+602/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+516/−146).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+117/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+106/−19).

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

Catalogue case 27. The 800×480 screen shows large editable targets but pushes both actions below the fold and adds an irrelevant Thermal controls strip. On the circle the second action is cut at the viewport boundary. The short panels show only the nozzle field or the bed caption. The values are simulated targets; there is no measured temperature, target history or thermal readiness observation. Proposal 1: stack · accept | demo_adjust_nozzle / demo_adjust_bed / standard-20 / standard-21 | At 800×480 and 640×172 form equal-width nozzle and bed columns, each keeping label and contrasting centered exact field together; use a second spaced row for Off and Material presets. At 256×144 try equal compact columns with short labels and measured three-digit clearance. On 360 round retain stacked pairs, tighten passive gaps and arrange the two actions side by side on a safe chord when both labels fit. Remove the redundant Thermal controls strip. | Exposes both target values and more actions before scrolling without sacrificing exact entry for sliders. Proposal 2: label · revise | standard-16 / standard-18 / n3 | Keep persistent foreground Nozzle target and Bed target labels with °C, or an unambiguous shared Demo targets · °C heading and individual axis-free heater names. Add a noninteractive trailing edit cue in a measured wrapper only with an admitted asset. Preserve the existing number_input IDs and change handlers; reconcile missing session initialization with other demo pages before presenting fallback values as current targets. | The existing label component has only a leading icon, and the proposed field edit symbol is not a native number_input prop. The 200/60 default pair conflicts with preheat and Home's zero fallback when session keys are absent. Proposal 3: scroll_area · accept | compact-17 / compact-18 | Where the measured groups still overflow, place the target/action block in one vertical fill viewport with focus reveal; pin exits, not the redundant strip. Keep the existing presets conditions and history behavior. | Prevents a partially visible preset or bed field from becoming unreachable while retaining large targets. Checks/uncertainties: Exercise 0, 1, 279, 280 °C for nozzle and 0, 1, 109, 110 °C for bed, exact entry, invalid values and cancellation. Confirm each edit changes only its matching session key. | Check explicit reset zero versus absent 200/60 defaults in this editor and after visiting Preheat. Never label targets as sensor readings or use temperature_view's implicit telemetry defaults. | Check Off zeros both targets only. Material presets pushes preheat.yaml with return_path=custom except when return_path=presets, when it pops; preserve Back menu to prepare.yaml and all other history routes. | Check 640×172 paired fields, 256×144 full three-digit widths, round action fit, continuous scrolling and physical focus reveal through presets. | Verify no controller or settings request and no automatic change on editor entry, including paused detours. | The common demo initialization contract, fully scrolled actions and hot/zero populated variants are not established. Historical gauge, range slider and graph proposals lack actual readings, intervals or history here.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../docs/research/screen-reviews/demo/temperature.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Temperature Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/temperature.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `0ae56443fe819d589620bf4d355023fc9d490bae589b09d72fbf4c20adafc56e`. Both editable values touch the upper-left border. The final line of Disable simulated heaters is clipped inside its button. The same compact button treatment serves other long action labels. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The first numeric input fits with its value against the border. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `9b36cbdc3b58b51479840e78326b3a0bed0e4258bc340a30ba30edbbd4750143`. The [small-panel text repair](small-panel-text-fit.md) records the current native captures and outstanding checks. The [Tune return replay](tune.md#running-print-and-home-return-paths) verifies this screen’s part in the running-print adjustment workflow across 20 display profiles in the bundled engine. [Committed adjustment replay](tune.md#committed-adjustment-values) verified that the entered values survive returning to the simulated job and reopening this screen on all 20 profiles. ## Current browser frames With source SHA-256 `7d16ff0b97ca2e76a4ad0339049eea349a4cb08b0869948ef45801e596802c8c`, a synthetic idle-controller capture showed the nozzle editor, demo advisory and persistent Back/Home controls without clipped text at 256 × 144; the remainder is below the scroll boundary. At 360 × 360 the nozzle and bed editors and the simulated-heaters-off action were visible and legible. The PNG hashes were `f66068294234f8e5294fb778cbf6fdd1048742827803f7aed808140634ec6f11` and `72a46c34d25a73e6aec63efb2cb22326a0ba77217ccf53262ecb249dc845da14` respectively. The browser reported no console or network errors. This checks initial painted output only; scrolling, current persistence and physical inputs need separate evidence. The newer small-round variant was also inspected at 240 × 240: both temperature editors, the demo/no-command notice and Back/Home fit, with further content below the scroll boundary. Its PNG SHA-256 is `6cebfb55aa3f7da82341a8e61d253bfb1f427788fb84424bfefc504968f8c04b`. The source digest matched the captures above; input and scrolling remain separate checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
