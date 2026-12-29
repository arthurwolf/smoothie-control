# Filament — screen design history

**Source:** [filament.yaml](filament.yaml) · ID `universal-small-filament` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d16f9f362523ed3a6140c4c7c607d7456a7616e542eff9725962c642f1d107b0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Entry point for printer filament work, leading to preheating and extrusion override.

- Root kind: `container`.
- Component/node kinds in current source: `container` (60), `button` (54), `text` (36), `machine_request` (30), `jog` (24), `navigate` (18), `back` (6), `icon` (6), `query` (6).
- Current visible labels from authored roots (sample, not a render): `Filament`, `Measured`, `No reading`, `Reported target`, `Filament feed unavailable`, `Check controller firmware`, `Load 1 mm`, `Unload 1 mm`, `Load 5 mm`, `Unload 5 mm`, `Hotend controls`, `Print flow`, `Back`, `Stop`, `Target`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Print preparation > [Filament] Filament
- Machine dashboard > [Move] Manual movement > [Filament setup] Filament
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Filament] Filament

Outgoing authored navigation targets (sample): `heater-presets.yaml`, `override-overview.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [motion.md](motion.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1101/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3194/−317).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+431/−2406).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+46/−34).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1626/−138).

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

Catalogue case 396. Filament already contains the guarded Load and Unload actions that the historical description overlooks. The 800×480 fixture shows Measured 24 °C and Reported target 0 °C, an unsupported-feed reason and four very shallow disabled actions. The circle lists each move separately and shows Hotend controls; Print flow is below the fold. Micro exposes only the first pair and the bar reaches part of Hotend controls. The important source discrepancy is that the readiness explanation considers more conditions than the four actual enabled predicates. Proposal 1: alert · revise | n13 | Keep all existing guards and service checks. Reconcile them with a single validated eligibility predicate covering the verified extruder, mapped single tool, permitted job/Idle state and playback exception. Do not replace firmware readiness with a locally guessed temperature threshold. Show a compact nonclosable reason or short wrapped micro line, and retain the exact non-Pi, connected, query-capable firmware action gate. | The four buttons test jog, jog.extruder, verified and ready only; tool count, job and Idle logic appear in n13, not explicitly in their guards. The meaning of the controller's ready/idle capability must be verified before expanding or inferring the safety contract. Proposal 2: temperature_view · accept | Measured / Reported target | On roomy variants use two custom Celsius views with show_target false and distinct accessible labels. Bind separately to the mapped temperature and reported target only when known, nonnull, correctly mapped and exactly representable. Retain full-precision text and explicit stale age, wrong unit, not mapped and No reading fallbacks on every root. | Uses spare space for the comparison without confusing a target with an applied draft or sacrificing precision. Proposal 3: stack · revise | filament_load_1 / filament_unload_1 / filament_load_5 / filament_unload_5 | Use stable equal-growth Load/Unload rows for 1 and 5 mm where measured to fit. Grow the actual action children on 800; keep full-width compact rows when needed. Put heating and flow ahead of permanently unsupported controls only in a stable capability branch. Preserve named Load/Unload, signed accessible E deltas, distinct icons and literal feed_rate 60. | Paired rows improve comparison, but dynamically moving live controls as readiness changes risks a different command appearing under the pointer. Current load/unload icons describe physical direction; generic plus/minus replacement must preserve meaning. Proposal 4: scroll_area · accept | Hotend controls / Print flow | Use one vertical fill viewport for overflowing task content below the thermal context, with a trailing affordance and no nested vertical scroller. Preserve fixed exits and right rail. | Keeps the lower links reachable without reducing target sizes. Proposal 5: label · accept | n13 | Show the existing 1 mm/s speed in foreground body text only when ready. Present confirmed host-provided jog delivery feedback separately if available, never infer movement from activation. | Distinguishes speed from eligibility and delivery without persistent warning styling. Checks/uncertainties: Compare known/stale/missing measurement and reported target independently, including zero, high precision, wrong unit and unmapped devices. Check controller verification, cold/ready, multiple tools, unknown playback, active and paused jobs and authorization denial. | Capture only original jog axis E deltas +1/−1/+5/−5 at 60, never from a swipe, focus change or heater link. Check firmware_identity query separately and heater hotend/override flow arguments. | Exercise touch, physical reveal and return from both links with preserved scroll, short-bar rail and compact translated labels. | No ready extruder or correlated jog outcome contract is supplied. axis_jog_steps imposes unrelated axis-state guards and direct jog semantics; hold_button starts on press, so neither is a safe mechanical replacement.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/filament.yaml 4 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/filament.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/filament.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/filament.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #filament-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#filament-2-0). Historic evidence; reconcile actual current revision before acting.

Give the temperatures a shared spotlight: Hotend controls · 354 × 52 → 354 × 83 px Filament preparation starts with comparing measured and requested temperatures before choosing Hotend controls or Flow adjustment. Strengthen the small-screen readings, stack the temperature cards on the narrow portrait bar to recover the clipped target label, and give both actions equal room on tall and round screens. Tighten the landscape bar spacing so both actions fit without clipping. On wide panels, let the actions absorb more spare height while keeping the readings together. Center the large interface's state and retain its separate scrolling navigation. Back and Stop stay fixed. The 144p layout already fits and stays unchanged. Unpictured roots, unavailable readings, long device values, round-edge clearance and rail movement between destinations need companion renders. Check Universal Large eligibility separately against the requested threshold above 800 × 600, including compact presets and the current 600 × 400 generator minimum. The title symbol appears as an ellipsis and needs an asset check outside these edits.

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../docs/research/screen-reviews/universal-small/filament.md). Historic evidence; reconcile actual current revision before acting.

# Filament Historical round browser first frame at 360×360 with the synthetic profile (JPEG `413f95eddff54978c75807e7ed5ab71f26420ba0858a0ae12a6da009ff50b023`). Both destinations, the disabled Load / unload filament action and both caution paragraphs fit. The historical header still abbreviates the route. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/filament.md#browser-initial-256144-compact). SHA-256 `edbbbb6b9013326e4b54a1a8ae7d7b16ea8c40adbda0f05887b0851399e09e30`. This assessment covers the historical initial view. Interaction requires separate evidence. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `9fee1d9e97b57513bb55179f9ea479fc0937d57488b7627d8947714a6ee21e75` for universal-small. Heat hotend first, Flow adjustment and the mapped-extruder and cold-extrusion guidance fit. The Load / unload row is muted. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
