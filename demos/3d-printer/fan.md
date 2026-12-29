# Part cooling fan — screen design history

**Source:** [fan.yaml](fan.yaml) · ID `fan` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `32b1ebe02b20128c740c2fa58b94c39051181d5353b44a6250e5ccb262c9c009` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer screen for setting the part cooling fan.

- Root kind: `container`.
- Component/node kinds in current source: `container` (77), `navigate` (48), `text` (46), `button` (40), `set_state` (30), `menu_link` (28), `back` (10), `icon` (9), `slider` (9), `divider` (4), `number_input` (1).
- Current visible labels from authored roots (sample, not a render): `windmill`, `Part cooling fan`, `DEMO · No machine commands`, `Fan`, `unit((session.fan ?? 100),"%",0)`, `Fan off`, `Fan full`, `Printer controls`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`, `Printing`, `Print`.
- Addressable binding references (sample): `range_demo_adjust_fan`, `session.fan ?? 100`, `unit((session.fan ?? 100),"%",0)`.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Tune] Tune print > [Part cooling fan] Part cooling fan

Outgoing authored navigation targets (sample): `tune.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `settings.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+500/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+317/−123).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+193/−16).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+146/−117).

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

Catalogue case 6. At 800×480 the slider and full-size endpoint buttons already read well; spare vertical room and Printer controls are the main issues. The round view has a workable stacked layout with excessive lower whitespace. At 256×144 both endpoints are initially hidden and at 640×172 only Fan off is complete. The 100% is simulated session state, not a measured fan speed. A switch would lose intermediate settings; a knob would not improve exact access. Proposal 1: button_group · accept | compact-15 | At 256×144 and 640×172 replace stacked endpoints with an outlined horizontal Fan presets group, selectable=false, keys off/full and visible Off 0% / Full 100% labels. On select dispatch the existing session.fan writes only. Use small or medium after measuring touch bounds; retain existing generous large-panel buttons. | Both extrema become peers without falsely selecting Full after an intermediate drag. Proposal 2: stack · accept | demo_adjust_fan | Center the measured slider/readout and endpoint block together on 800 and round, with adequate gaps and equal endpoint growth; remove the empty Printer controls strip. On 640 use a row stack for the slider/readout and preset group, keeping approximately a quarter of the slider region for the value. Preserve the exact number_input root and immediate session updates. | Uses excess width and height for reachable balanced controls rather than another gauge. Proposal 3: scroll_area · accept | compact-16 | If the measured 256 layout cannot fit the slider and complete endpoint group after compacting the header and moving exits, give them one labeled vertical scroll area above fixed Back/Home; prevent a horizontal adjustment from being mistaken for a scroll. | Retains touch targets and access instead of clipping endpoints. Checks/uncertainties: Use button_group with a literal accessible Fan presets label, explicit bind key and two fixed items. In events.select branch on the stored off/full key, writing only session.fan=0 or 100. Do not use a persistent selectable highlight. | At 256×144 measure the 32 px small or 44 px medium cells against the visible slider and exits; if scrolling is necessary, keep the last row clear of the 20 px scroll_area fade. | On 640×172 retain at least 120 px of slider canvas after assigning readout and endpoint widths. At 800 and round retain centered readable percentage and the full endpoint labels. | Check 0, 5, 50, 95 and 100, repeated endpoint activation, dragging and physical detents. Preserve slider change rather than changing it to commit, and retain the separate number_input variant and its draft key. | Verify the explicit reset-to-zero from Settings overrides the authored 100 fallback. Check menu Back to tune.yaml, history Back, Home replacement, session retention and zero hardware or settings writes. | The number_input root is not among the four rendered views. Actual focus and drag-versus-scroll behavior, particularly on native small panels, cannot be inferred from these captures.

### Historical comparison or proposal — panel-changes.html #ranked-14
Source: [panel-changes.html](../../docs/panel-changes.html#ranked-14). Historic evidence; reconcile actual current revision before acting.

Part cooling fan: The fan slider keeps the Off and Full shortcuts.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Printer demo · Part cooling fan: The fan slider keeps the Off and Full shortcuts.

### Existing Markdown review (recorded at earlier revision) — fan.md
Source: [fan.md](../../docs/research/screen-reviews/demo/fan.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Fan Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/fan.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `0da6d67d416ce099c579a4a32dcc8d4868cbec647cab1cacac4c78a55565750d`. The editable 100 sits against the field border, while the separate read-only 100 below has a similar scale. The lower physical-fan disclaimer fits. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The first editable value fits, while the first action is partly visible under the indicator. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `2031f229f9680b479fd300ebaa441e8d3ebcc9c54a30a0b0c60567c4680e20ec`. The [Tune return replay](tune.md#running-print-and-home-return-paths) verifies this screen’s part in the running-print adjustment workflow across 20 display profiles in the bundled engine. [Committed adjustment replay](tune.md#committed-adjustment-values) verified that the entered values survive returning to the simulated job and reopening this screen on all 20 profiles. Current-source Chromium initial frames show the simulated percentage at 256 × 144, with presets below the initial viewport, and show both presets and the no-physical-fan notice at 360 × 360 round. Source SHA-256: `793d14973ed0c3e37f8a694b84c41fc5d44bae9044a95ff23283641855d07155`; history-return PNG SHA-256 values are `66617042069050a7aeafac0571127167dc5da5e3013caed6d89b1c78c5298c25` and `95724900082947876695a5673b522bebadb6e535d4febb32b8cd63830025b787`. These frames do not establish current scrolling, editing, return behavior or physical input.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
