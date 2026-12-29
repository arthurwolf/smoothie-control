# Bed and calibration — screen design history

**Source:** [leveling.yaml](leveling.yaml) · ID `universal-large-leveling` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `97e281c1576f24d64ac8d6bbfb79ec189e5a5b81371e99ab51d77b7246c9df70` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Bed and Z calibration hub with homing state, probe reading, live Z and home offset.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `text` (24), `navigate` (23), `button` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Bed and calibration`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Z reference not reported`, `Reference`, `Probe signal unavailable`, `Probe observation`, `Reported Z unavailable`, `Live Z adjustment`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `homing.yaml`, `probe.yaml`, `babystep.yaml`, `z-offset.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1589/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3710/−697).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+661/−4015).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+16/−35).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+129/−79).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+97/−32).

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

Catalogue case 323. At 800×480 the reference, probe and reported Z facts are readable and already adjacent to their principal navigation links; the two down-arrow-like icons for Probe observation and Home Z offset are easy to confuse. On 360 the last Z actions cross the scroll edge, while 640×172 shows the reference pair only and 256×144 shows generic status. Reported Z 30 mm is neither a home offset nor evidence of referencing. The source exposes no mesh or sampled probe-height series. Proposal 1: key_value · accept | n26 | Use a compact inline Reported Z pair, foreground monospaced value bound to the original known, non-null, unit-bearing axis slot. Preserve full signed precision and unit; render Stale or No reading distinctly. Add the coordinate frame only when established by the controller; never label this value Home offset. | Makes the actual position easier to distinguish from both adjustment destinations. Proposal 2: status_led · accept | n24 | Add a small nonblinking warning lamp with on bound to machine.probe == triggered and accessible Probe triggered label. Show only for configured probes reporting triggered or open; retain explicit text and the existing unavailable result for all other reports. | Improves recognition of a changed probe signal without treating unknown as open or any state as clearance. Proposal 3: stack · accept | n22–n28 / n7 / n9 / n11 / n12 | Group reference report with Reference, probe report with Probe observation, and reported Z with the separate Live Z adjustment and Home Z offset links. On roomy wide layouts try two paired observation/action columns before accepting overflow. Use distinct probe and offset symbols; retain original profile predicates, measured button minima and page-wide text fitting. | Prevents the similar Z destinations being mistaken for each other and recovers vertical space without fabricating an offset reading. Proposal 4: scroll_area · revise | Bed and calibration | Keep the full title and fitting wide layout. On overflowing roots use one labeled vertical scroll_area with nonshrinking observation/action groups, a clear final-row inset and external exits. Use a compact task-specific title such as Bed calibration if necessary, and put the first actual reference pair before generic workspace facts. | The existing wide pane fits all four destinations. A permanent scroll_area may lose equal growth or obscure the last action, and Bed alone is not a sufficiently specific calibration title in every entry context. Checks/uncertainties: Check known_homed, known_unhomed and unknown through configured Z and legacy fallback. Test configured probe with open/triggered/missing reports separately from no probe. Verify quoted on binding and passive lamp accessibility. | Test zero, large signed reported Z, missing units, stale and custom mappings. Preserve distinct behavior for printer-only Live Z adjustment and always-authored Home Z offset. | Inspect homing.yaml, probe.yaml, babystep.yaml and z-offset.yaml pushes with no motion or calibration command on this page. | Check 360 chords, bar and compact task-first layouts, pinned 18/23 sizes, longest labels, both themes, touch scrolling, physical focus reveal, Back and resize. Audit the large-family boundary separately. | A mesh, histogram or recorded set of probing events is not supplied, so the historical leveling_heatmap and histogram proposals are unsupported. No observed saving event warrants a toast or snackbar; no relevant schematic state is established here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/leveling.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/leveling.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/leveling.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/leveling.yaml 10 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/leveling.yaml 4 49.5 x 6.5

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-20
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-20). Historic evidence; reconcile actual current revision before acting.

Bed and calibration: Unavailable calibration shows the profile or connection reason and keeps a recovery link within reach on short wide displays. Session transcript line 53174. Bed and calibration keeps the recovery action visible on short rectangular displays, explains when the machine profile is missing or still loading, and opens Machine configuration after a profile read failure. Before route examples/interface-sets/universal-large/leveling.yaml · source SHA-256 67c00f830a0bf77e33b739c4653df5349a53ebeb47958a244f698de3455f6be0 After route examples/interface-sets/universal-large/leveling.yaml · source SHA-256 267c1246f87d7a0abb396f16f2e7e9c4e81150423148e64b19265d62f87de6e5

### Historical comparison or proposal — panel-changes.html #sample-37
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-37). Historic evidence; reconcile actual current revision before acting.

Bed and calibration: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #leveling-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#leveling-3-1). Historic evidence; reconcile actual current revision before acting.

Keep each calibration reading within reach: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The immediate decision is whether Z is referenced and what the probe reports before adjusting the bed. Tighten the reading-to-action spacing and reduce minimum action heights on crowded panels, retaining equal growth and larger touch areas when space permits. The wide layout should bring Home Z offset closer to the first viewport. The short landscape bar prioritizes the probe reading while retaining its fixed Back and Stop rail. On tall narrow panels, allow the four actions to use more of the conspicuous empty space. In Universal Large, place the progress value beside its percentage label and center the machine state. Keep the clean round and Universal Small layouts, the already dense 144p layout and the unpictured short-panel variants unchanged. The unpictured Universal Large fallback receives only the matching sidebar changes. Verify wrapping, focus reveal, unavailable and populated probe states, observation refresh, combined axis behavior and rail consistency with companion frames. The narrow portrait title lacks a symbol, which needs a structural change. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No render or interaction verification was possible from this packet.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Bed and calibration: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — leveling.md
Source: [leveling.md](../../../docs/research/screen-reviews/universal-large/leveling.md). Historic evidence; reconcile actual current revision before acting.

# Bed and leveling Historical round browser first frame at 360×360 with the synthetic profile (JPEG `73053d0aea55bda864dbc99167e404707c6c7950b54e9d60dd585ed2a1b245d7`). The first three navigation rows fit. The historical title truncates and the restricted mesh action starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop All three links and the disabled leveling control fit. The machine-specific routine advisory is complete. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `ad8263230e0499c63bb81e6a8920a67d1d7d3f999fc31f605de255ff46c5c9c9`. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/leveling.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `10830ada929e4417e93b474c5d0d56eea868cd66e09d0997b371382981a47a8b`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M155 point-of-choice timing
Thirteen native cloud cases open Live Z and Home Z as distinct routes with Back. The baseline choice labels omit timing; isolated literal candidate says Live Z now / Home Z at homing and preserves exact focused rectangles, routes and Back. The two round 240 choices require scroll into focus in both versions. No source adoption or machine effects; pixel text fitting and hardware pending. [Replay and exact patch](../../../docs/research/shift-notes-iris-20261224/M155-TIMING-CHOICE-CLOUD-20261229.json).
