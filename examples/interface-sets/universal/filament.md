# Filament — screen design history

**Source:** [filament.yaml](filament.yaml) · ID `universal-filament` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f4baf2ec1d015fe66fd0c3933642fd4c739344df94285cd101af3829e39bd5f7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Entry point for printer filament work, leading to preheating and extrusion override.

- Root kind: `container`.
- Component/node kinds in current source: `container` (70), `button` (63), `text` (42), `machine_request` (35), `jog` (28), `navigate` (21), `back` (7), `icon` (7), `query` (7).
- Current visible labels from authored roots (sample, not a render): `Filament`, `Measured`, `No reading`, `Reported target`, `Filament feed unavailable`, `Check controller firmware`, `Load 1 mm`, `Unload 1 mm`, `Load 5 mm`, `Unload 5 mm`, `Hotend controls`, `Print flow`, `Back`, `Stop`, `Target`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Filament setup] Filament
- Machine dashboard > [Tasks] Print preparation > [Filament] Filament
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Filament] Filament

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `override-overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [motion.md](motion.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1101/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3214/−337).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+615/−2269).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+52/−36).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1890/−171).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 474. The screen already has real guarded Load and Unload commands, unlike the outdated description. At 800×480 the 24 °C measured and 0 °C reported target cards are clear, but four disabled feed buttons push useful links below the first view. At 360 Hotend controls is visible after the four rows; at 256×144 and 640×172 even the 5 mm pair is incomplete at the scroll boundary. The historical thermal readout proposal is plausible, but history charts have no supplied series. axis_jog_steps would enforce generic axis conditions and emit different controls rather than retain the extrusion workflow. Proposal 1: temperature_view · revise | n8 / n9 / n11 / n12 | Keep the current compact Measured/Target pair unless a side-by-side comparison shows a gain. On the bar trial source:custom with explicit heater a11y label and independently verified mapped Celsius values only when both are representable; retain independently labeled alternatives, including stale age and wrong-unit handling. Replace compact dash fallbacks with No reading. | The current micro thermal pair already occupies one short row. A small temperature_view adds padding, a title-size reading and optional target, and cannot express independent age or precision beyond two decimals. It may cost height rather than reclaim it. Proposal 2: label · revise | n13 / filament_load_1 / filament_unload_1 / filament_load_5 / filament_unload_5 | Audit the ready/verified capability contract, then make the visible reason and effective eligibility agree, preserving all four existing conditions and stronger validated prerequisites for single tool, Idle, job state and unknown playback. Keep the authorized host check and literal E ±1/±5 at feed_rate 60. Use wrapping foreground text when label expansion does not fit. | The displayed reason and the four enabled expressions do differ, but jog.extruder.ready may already encapsulate other service checks. A local readiness recreation must not manufacture a threshold or weaken authority. Proposal 3: alert · revise | n14 | Use a separate nonclosable small alert with Check firmware only when the full n14 predicate holds and the expanded action fits. Otherwise retain a passive reason or the existing bounded query button as appropriate. Bind no action on entry; only events.action may request query/firmware_identity. | The alert's action is below its message, with no explicit touch minimum. It must remain independently guarded, not appear merely because verification failed. Proposal 4: panel · accept | Hotend controls / Print flow | Use two plain growing regions on 800×480 and a measured split on 640×172: thermal status and corrective links together, fixed feed pairs beside them. When feed is unsupported, prioritize the usable links above the disabled pairs on compact roots. Preserve heater:hotend and override:flow arguments. | Makes the next available action visible without losing the unavailable feed explanation. Proposal 5: stack · accept | filament_load_1 / filament_unload_1 | Use two rows of equal growing Load/Unload peers by amount where measurements allow, including 256×144; retain clear signed direction symbols and full amount labels. Keep a single-column alternative on the circle if needed for touch minima. | Allows comparison of both distances with fewer vertical scroll steps. Proposal 6: scroll_area · accept | filament_load_5 / n21 / n22 | Make the overflowing body one continuous vertical area with a visible affordance, not nested scrolling. Keep readiness and the operational exits visible where feasible. | Makes initially clipped actions discoverable and reachable without shrinking every target. Checks/uncertainties: Compare zero/one/multiple hotends, mapping changes, stale age with missing/future timestamps, valid zero target, fractional temperatures, cold, unverified and ready states. | Exercise all job exclusions, unknown playback with/without idle support, Pi exclusion and capability loss. Verify exact signed E intents once, no extrusion on query, scrolling, navigation or recovery. | Measure the four command hits and both links across sizes, especially micro and bar; test touch and physical focus through Print flow, Back and retained position. | The ready capability's derivation, query delivery state and current supported temperature precision are not shown. Only the unsupported feed fixture is visible.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/filament.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/filament.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/filament.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #filament-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#filament-0-4). Historic evidence; reconcile actual current revision before acting.

Give the temperatures a shared spotlight: Hotend controls · 166 × 52 → 166 × 150 px Filament preparation starts with comparing measured and requested temperatures before choosing Hotend controls or Flow adjustment. Strengthen the small-screen readings, stack the temperature cards on the narrow portrait bar to recover the clipped target label, and give both actions equal room on tall and round screens. Tighten the landscape bar spacing so both actions fit without clipping. On wide panels, let the actions absorb more spare height while keeping the readings together. Center the large interface's state and retain its separate scrolling navigation. Back and Stop stay fixed. The 144p layout already fits and stays unchanged. Unpictured roots, unavailable readings, long device values, round-edge clearance and rail movement between destinations need companion renders. Check Universal Large eligibility separately against the requested threshold above 800 × 600, including compact presets and the current 600 × 400 generator minimum. The title symbol appears as an ellipsis and needs an asset check outside these edits.

### Historical comparison or proposal — astra-screen-design.html #filament-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#filament-0-6). Historic evidence; reconcile actual current revision before acting.

Give the temperatures a shared spotlight: Now fully in view — 24 °C, 0 °C, Flow adjustment Filament preparation starts with comparing measured and requested temperatures before choosing Hotend controls or Flow adjustment. Strengthen the small-screen readings, stack the temperature cards on the narrow portrait bar to recover the clipped target label, and give both actions equal room on tall and round screens. Tighten the landscape bar spacing so both actions fit without clipping. On wide panels, let the actions absorb more spare height while keeping the readings together. Center the large interface's state and retain its separate scrolling navigation. Back and Stop stay fixed. The 144p layout already fits and stays unchanged. Unpictured roots, unavailable readings, long device values, round-edge clearance and rail movement between destinations need companion renders. Check Universal Large eligibility separately against the requested threshold above 800 × 600, including compact presets and the current 600 × 400 generator minimum. The title symbol appears as an ellipsis and needs an asset check outside these edits.

### Historical comparison or proposal — astra-screen-design.html #filament-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#filament-0-3). Historic evidence; reconcile actual current revision before acting.

Give the temperatures a shared spotlight: Hotend controls · 226 × 52 → 226 × 88 px Filament preparation starts with comparing measured and requested temperatures before choosing Hotend controls or Flow adjustment. Strengthen the small-screen readings, stack the temperature cards on the narrow portrait bar to recover the clipped target label, and give both actions equal room on tall and round screens. Tighten the landscape bar spacing so both actions fit without clipping. On wide panels, let the actions absorb more spare height while keeping the readings together. Center the large interface's state and retain its separate scrolling navigation. Back and Stop stay fixed. The 144p layout already fits and stays unchanged. Unpictured roots, unavailable readings, long device values, round-edge clearance and rail movement between destinations need companion renders. Check Universal Large eligibility separately against the requested threshold above 800 × 600, including compact presets and the current 600 × 400 generator minimum. The title symbol appears as an ellipsis and needs an asset check outside these edits.

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../docs/research/screen-reviews/universal/filament.md). Historic evidence; reconcile actual current revision before acting.

# Filament Source is `examples/interface-sets/universal/filament.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `a66f7b2e275c94dcc3ea6af9cad24869bc669ef35e3624b7227cad1aa581c440`). Both navigation links fit under the two-line heading. The extruder requirement continues below the visible scroll region. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `4013ca679864565221d2c4a038a6d0e2356cecaf5f0d309c379539d66d4413ba`. Both preparatory links, policy and subdued action fit. Historical desktop Universal browser replay JPEG SHA-256 `6f68457aca4f2e03eee9fc09c42373236310d396b2f5e84e1c011c4a8545979a`. Filament guidance and disabled load/unload action fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
