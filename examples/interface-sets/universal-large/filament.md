# Filament — screen design history

**Source:** [filament.yaml](filament.yaml) · ID `universal-large-filament` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `70ce6176a1ba546f37cb16084cfae40fbd32684c85da9333539dc36d3827e18a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Entry point for printer filament work, leading to preheating and extrusion override.

- Root kind: `container`.
- Component/node kinds in current source: `container` (42), `text` (30), `button` (27), `navigate` (17), `machine_request` (15), `jog` (12), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `query` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Filament`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Measured`, `No reading`, `Reported target`, `Filament feed unavailable`, `Check controller firmware`, `Load 1 mm`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Filament setup] Filament
- Universal workspace > [Tasks] Print preparation > [Filament] Filament
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Filament] Filament

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `heater-presets.yaml`, `override-overview.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [motion.md](motion.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1553/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+24/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3878/−719).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+802/−4166).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+122/−60).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+5/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+866/−84).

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

Catalogue case 307. The 800×480 Measured 24 °C and Reported target 0 °C comparison is clear. Feed not supported by this controller explains four disabled Load/Unload actions, but Hotend controls is at the fold and Print flow is below it. On 360 the disabled first movement fills much of the remaining space after the warning. The bar shows the readings only; the micro view shows rail metadata. The source already contains actual guarded filament jogs, contrary to the older description. Crucially, n29 checks tool count, job activity, Idle and playback availability that the individual button predicates do not explicitly repeat. Proposal 1: temperature_view · accept | n25 / n28 | Use two custom Celsius views with show_target false and explicit Measured/Reported target captions; bind separately to temperatures and targets at hotend_output. Use small on compact views and medium when measured bounds fit. Keep exact text fallback for precision beyond the view, stale age, unmapped, unit mismatch and missing data. | Preserves the useful comparison while making units and precision consistent with heater presets. Proposal 2: alert · revise | n29 | Use a nonclosable warning with short text derived from the verified blocker priority, preserve n30's non-Pi, connected, query-capability and verification predicates, and expose Hotend controls for a real thermal blocker. Show feed speed 1 mm/s only when fully eligible. Keep Print flow a separate route, never an extrusion command. | The reason string includes a thermal threshold, but the actual readiness authority is jog.extruder.ready. Firmware verification may be unavailable on the host, and a disabled query is not evidence of controller failure. Proposal 3: fieldset · revise | filament_load_1 / filament_unload_1 / filament_load_5 / filament_unload_5 | Place only the four E jog buttons inside the plain fieldset, with literal legend Filament feed, gap small and bindings.disabled derived from affirmative jog, extruder, verified, ready, single mapped hotend, Idle and the supported playback/freshness checks. Retain per-button guards and service authorization; cross-check conflicting flags at dispatch. Hide only definitively unsupported moves, not temporary blockers. | fieldset.disabled applies to all children. It must not disable corrective navigation or substitute for host interlocks, and n29's prose is not itself an executable readiness specification. Proposal 4: stack · accept | filament_load_1 / n37 | Pair directions in equal-grow rows at each distance where labels fit; use the signed step icons and accessible E direction/amount names. Pair Hotend controls and Print flow on wide layouts, retaining heater=hotend and override=flow. | Brings correction routes into the wide viewport while preserving distinct command targets. Proposal 5: scroll_area · accept | n24 | Use one task-first vertical viewport with measured readings, reason, correction and moves; compact roots must not put the workspace rail first. Reserve exits and reveal complete focused controls. | Makes corrective navigation reachable without shrinking hit areas. Checks/uncertainties: Inspect E deltas +1, −1, +5 and −5 at feed_rate 60 only in eligible simulations. Test cold, multi-tool, missing mapping, unknown playback, every excluded job state, pending/denied and reconnect without replay. | Check firmware_identity query separately, heater-presets.yaml with heater=hotend and override-overview.yaml with override=flow. Never add flow to an ordinary lathe. | Measure thermal fallback precision, stale ages, local blockers, signed accessible names, button spacing and offscreen physical focus on all three entry paths. | The service's enforcement of the additional readiness conditions and exact thermal threshold cannot be proven from this excerpt. No history series supports a graph.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/filament.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/filament.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/filament.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/filament.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/filament.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-random-check.html #s28
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s28). Historic evidence; reconcile actual current revision before acting.

Filament preparation: Detail · 245 pixels changed (0.06%) The sidebar clarifies the unit of 42. The temperatures and preparation controls are unchanged. Baseline uses recovered icons. Missing paths were resolved from the shared folder.

### Historical comparison or proposal — astra-screen-design.html #filament-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#filament-3-1). Historic evidence; reconcile actual current revision before acting.

Give the temperatures a shared spotlight: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Filament preparation starts with comparing measured and requested temperatures before choosing Hotend controls or Flow adjustment. Strengthen the small-screen readings, stack the temperature cards on the narrow portrait bar to recover the clipped target label, and give both actions equal room on tall and round screens. Tighten the landscape bar spacing so both actions fit without clipping. On wide panels, let the actions absorb more spare height while keeping the readings together. Center the large interface's state and retain its separate scrolling navigation. Back and Stop stay fixed. The 144p layout already fits and stays unchanged. Unpictured roots, unavailable readings, long device values, round-edge clearance and rail movement between destinations need companion renders. Check Universal Large eligibility separately against the requested threshold above 800 × 600, including compact presets and the current 600 × 400 generator minimum. The title symbol appears as an ellipsis and needs an asset check outside these edits.

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../docs/research/screen-reviews/universal-large/filament.md). Historic evidence; reconcile actual current revision before acting.

# Filament Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ade0870dc9339369aedd2d3a00a2e0b1388e5cbc51d332d4b48de65fa9852ffd`). Both navigation links fit. The historical title truncates and the long cold-extrusion policy note continues below the initial scroller edge. See the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/filament.md#browser-initial-256144-compact). SHA-256 `edbbbb6b9013326e4b54a1a8ae7d7b16ea8c40adbda0f05887b0851399e09e30`. This assessment covers the historical initial view. Interaction requires separate evidence. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `94f5ecc592aeba7c81314e2e05546a2dea1de0514fee4a7d42d983834f46d97d` for universal-large. Heat hotend first, Flow adjustment and the mapped-extruder and cold-extrusion guidance fit. The Load / unload row is muted. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
