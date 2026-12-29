# Preheat — screen design history

**Source:** [preheat.yaml](preheat.yaml) · ID `preheat` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f1e195167316b90847184ced63b37a328bb68cf0d88d8fcd0150b6ee0e5e88ec` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer material temperature presets.

- Root kind: `container`.
- Component/node kinds in current source: `container` (64), `button` (60), `set_state` (60), `navigate` (58), `text` (43), `menu_link` (28), `back` (20), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `flame`, `Preheat`, `DEMO · No machine commands`, `Targets · Nozzle 0 °C · Bed 0 °C`, `PLA · 200 / 60 °C`, `PETG · 235 / 80 °C`, `Cool down`, `Custom targets`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`, `Printing`, `Print`.
- Addressable binding references (sample): `concat("Targets · Nozzle ", unit(session.nozzle ?? 0,"°C",0), " · Bed ", unit(session.bed ?? 0,"°C",0))`, `concat("Nozzle ", unit(session.nozzle ?? 0,"°C",0))`, `concat("Bed ", unit(session.bed ?? 0,"°C",0))`.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Preheat material] Preheat
- Printer status > [Paused] Print paused > [Change filament] Filament > [Preheat first] Preheat
- Printer status > [Prepare] Prepare > [Temperature] Temperature > [Material presets] Preheat

Outgoing authored navigation targets (sample): `temperature.yaml`, `prepare.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (4, not a reachability claim): [filament.md](filament.md), [prepare.md](prepare.md), [print-confirm.md](print-confirm.md), [temperature.md](temperature.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+590/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+407/−143).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+161/−22).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+116/−5).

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

Catalogue case 20. At 800×480 the four buttons form a sensible two-by-two group with unused lower space. At 360 the long target sentence fits only the zero fixture; Custom targets is partly below the edge. At 256×144 only PLA is complete, and the 640×172 bar shows the two material presets without the lower actions. The two fixed pairs are local setpoints, not measured heater temperatures or material detection. Proposal 1: stat · accept | binding-3836d74a7adfbfd8 | At 800 and round replace the long sentence with equal centered Nozzle target and Bed target stats bound to initialized session.nozzle and session.bed, decimals 0, unit °C. On short roots retain an inline compact pair with unambiguous order and units. Do not show absent values as measured zero. | Keeps both target identities readable after PLA/PETG selection without inventing heater telemetry. Proposal 2: panel · accept | standard-16 | Use equal-growth preset peers and a second row for Cool down and Custom targets, with visibly distinct action/navigation icons. At 800 distribute spare height into balanced rows. At 640 use two columns rather than four giant strips. On 360 try a paired bottom row with short labels; at 256 use measured compact two-column captions with nozzle/bed order retained. | Makes the two alternative actions easier to find and avoids mistaking navigation for a reset. Proposal 3: scroll_area · accept | compact-18 | For overflow use a single continuous action area below fixed target context, with Back/Home outside and focus reveal for Custom targets and Cool down. | Retains usable target sizes instead of cutting the final action. Proposal 4: tag · revise | standard-19 | Only trial the small noninteractive tag in spare wide space, using explicit known-pair comparisons and wording such as PLA targets, PETG targets, Targets off and Custom pair. Omit it on compact layouts or missing values. Do not use the tag as a selected mode or persist a material key. | A tag can show a derived target match but is redundant when the two values and their preset captions are already visible. Calling a matching pair PLA without qualification could imply actual material identification. Checks/uncertainties: Use stats only for present numeric targets with fixed literal captions and unit °C. Retain a compact inline alternative if the two stats or hot values push a complete preset off the circle. | Verify 0/0, 200/60, 235/80, mixed and unknown pairs. Ensure PLA and PETG write exactly their two existing session values and Cool down sets exactly both to zero. | Check Custom targets pushes temperature.yaml with return_path=presets unless return_path=custom, when it pops. Back replaces prepare.yaml for menu and otherwise pops. Preserve a paused session through the detour. | Exercise every choice on touch, wheel, encoder, buttons and joystick, including focus reveal on the final compact row, stable readouts and long translations. | Retain simulation identification even on roots whose n3 currently becomes a nozzle value. No machine requests or temperature history. | The temperature editor uses different missing-value defaults from this screen; the common initialization policy and the actual hot/unknown renders need reconciliation.

### Existing Markdown review (recorded at earlier revision) — preheat.md
Source: [preheat.md](../../docs/research/screen-reviews/demo/preheat.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Preheat Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/preheat.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `b44af1bb140c8b4a1f83dcc3fbce550bcadda7a96e7c8ba8cb86292543b8999e`. Two unlabelled zeroes appear before the preset actions. The current frame gives no way to associate each value with a heater. Check the bindings and their labels at larger layouts. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame Both unlabelled zeroes fit, but no preset action is visible initially. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `4c8797609d229261f0c68a0f4355cf95361790e13300c23f8f41168c55ad58e7`. ## Labelled targets and contextual return The compact browser initially showed unlabeled zeroes, with presets below the first scroll boundary. The authoring source now combines both targets in a labelled °C readout, uses the compact caption size on short displays, and places the simulation explanation below the preset actions. Existing action IDs stay stable. Prepare now opens Preheat as a detour, matching the existing Filament entry. Direct entry retains the fallback to Prepare. Current browser capture produced 12 frames across 256×144, 360×360 round, 640×172 and 172×640. The 256×144 pilot shows the full readout and first preset with Back and Home visible. The current shared engine replay passed 60 simulated journeys across 20 profiles and three entries. PLA, PETG and Cool down showed the expected paired targets. Custom targets returned to the same Preheat instance and focus, and Back from nested Preheat restored the original menu and selection. Direct entry returned to Prepare. The replay observed no machine or plugin requests. The ni-build receipt `ee501da7b1c74156b8e4ad919a50095d` returned ten packs for the two changed routes across five targets. Both input digests and all ten returned pack digests matched. Physical panel interaction remains unverified. ## Current compact and round frames Current source SHA-256 `6615ea117150bd6274acc51d6762bac9a5b9c07a38821b0ce6437cabbe3c974a`. Chromium initial frames show the simulated nozzle and bed targets, preset actions, and Back/Home. At 256 × 144 the first preset is visible and the rest continue in the list; 240 and 360 pixel round frames show both presets and Cool down. These initial captures do not verify setting a target, return focus, or physical input. | Geometry | PNG SHA-256 | | --- | --- | | 256 × 144 | `29e46d3ca241261aa68de6656adebc605e36b2f4e1de42e707f09c533059ab29` | | 240 × 240 round | `068482695ce1d6233710f237cc6ff5696beab0f0670cfccc5f8b04f8e165ab00` | | 360 × 360 round | `6177cce1170674c0cd40e7547d027bf1525d316aff7a31ab4b9cfecb0183c529` |

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
