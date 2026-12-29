# Bed and calibration — screen design history

**Source:** [leveling.yaml](leveling.yaml) · ID `universal-leveling` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `32575ad6ca856bbf8480a2dc47c5ab3cf8335b95d3f87530314781fc52a4f13b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Bed and Z calibration hub with homing state, probe reading, live Z and home offset.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `navigate` (35), `container` (28), `text` (28), `back` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Bed and calibration`, `Z reference not reported`, `Reference`, `Probe signal unavailable`, `Probe observation`, `Reported Z unavailable`, `Live Z adjustment`, `Home Z offset`, `Back`, `Stop`, `Bed`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration

Outgoing authored navigation targets (sample): `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/common/probe.yaml`, `babystep.yaml`, `z-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1128/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3114/−340).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+657/−2519).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+35/−77).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+48/−48).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+45/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+63/−50).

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

Catalogue case 484. The supplied 800×480 and 360 views already present Z reference, Probe and Reported Z next to their routes, but the latter is tight at the lower chord. At 256×144 Reported Z reaches the list edge; at 640×172 the reading is bisected and Live Z/Home Z offset are below it. A two-column bar is preferable to shrinking actions. The historical leveling_heatmap and histogram ideas have no mesh or binned samples; tooltip/popover explanations and toast/snackbar results are also unsupported by this navigation-only task. Proposal 1: panel · accept | n6–n12 | On 800×480 and 640×172 use a plain two-column panel: reference and optional probe groups on one side, Reported Z and the two separate Z links on the other. Allocate growth from visible children only, with measured minima and small gaps on the bar. Keep the existing fixed title and exit rails. Retain a vertical fallback if long labels cannot fit. | Uses otherwise unused width to reveal Z actions that currently lie below a clipped reading, without dropping the reference or probe route. Proposal 2: stack · accept | n6 / n7 / n8 / n9 / n10 / n11 / n12 | Use small-gap column stacks for Z reference plus Reference and probe state plus Probe observation. Make Reported Z and its two labeled navigation choices one distinct group; keep the latter separate controls. Use the existing Bed short title when required on the circle and preserve clearance above the exit row. | Maintains observation/action association while reclaiming height, rather than compressing each target independently. Proposal 3: key_value · accept | n10 | Use a foreground mono Reported Z pair, inline on wide roots and stacked where narrow. Bind the exact signed observation plus its nonempty reported unit only when known and nonnull; distinguish stale from No reading. Do not identify this as a measured babystep total or home offset. | Makes the actual coordinate easier to compare without assuming a unit, range or applied adjustment. Proposal 4: status_led · revise | n8 | Use a small, steady warning or accent lamp only within the probe-profile group, with a required a11y label and the literal bindings.on expression for machine.probe == triggered. Limit lamp visibility to explicit open/triggered, retain the separate text including unavailable, and omit the lamp on a constrained root if it costs a complete control. Do not change the restored Live inputs screen. | A lamp can reinforce the existing probe text, but the status_led defaults to success and its label is literal. Triggered/open must not be rendered as a safety verdict, and a small area cannot absorb redundant status if it displaces the Z links. Proposal 5: scroll_area · accept | n7 / n9 / n11 / n12 | For remaining overflow use one vertical fill viewport with a clear trailing affordance, especially at 256×144. Preserve complete focused action reveal and readable observation text, without a second nested scroll area or navigation pages. Keep Back/Home/Stop… outside. | Retains usable target sizes and access to both Z routes even with translated or unavailable-state text. Checks/uncertainties: Test configured Z reassignment, no mapping, known_homed, known_unhomed and no reference report. Compare probe absent, unavailable, open and triggered with printer off/on and changing profiles. | Verify Reported Z retains zero, signed fractions and verified units, with explicit stale/missing alternatives. It is neither a home offset nor a measured babystep total. | Compare complete first-view readings and routes on 640, 256, 360 and 800 with long labels and both themes. Check row growth, compact title, rail stability and nonoverlapping hits. | Use touch, keyboard, joystick, encoder and two-button focus through Home Z offset, including scroll reveal and return. Reference, Probe observation, Live Z and Home Z offset must only push their original destinations; recovery must not replay actions. | The actual probe signal, maximum signed position, expanded lighting treatment and hidden Z navigation have not been seen. No mesh history, observation refresh contract or completed calibration signal is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/leveling.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/leveling.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/leveling.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #leveling-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#leveling-0-2). Historic evidence; reconcile actual current revision before acting.

Keep each calibration reading within reach: Now fully in view — Live Z adjustment, Home Z offset The immediate decision is whether Z is referenced and what the probe reports before adjusting the bed. Tighten the reading-to-action spacing and reduce minimum action heights on crowded panels, retaining equal growth and larger touch areas when space permits. The wide layout should bring Home Z offset closer to the first viewport. The short landscape bar prioritizes the probe reading while retaining its fixed Back and Stop rail. On tall narrow panels, allow the four actions to use more of the conspicuous empty space. In Universal Large, place the progress value beside its percentage label and center the machine state. Keep the clean round and Universal Small layouts, the already dense 144p layout and the unpictured short-panel variants unchanged. The unpictured Universal Large fallback receives only the matching sidebar changes. Verify wrapping, focus reveal, unavailable and populated probe states, observation refresh, combined axis behavior and rail consistency with companion frames. The narrow portrait title lacks a symbol, which needs a structural change. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No render or interaction verification was possible from this packet.

### Historical comparison or proposal — astra-screen-design.html #leveling-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#leveling-0-6). Historic evidence; reconcile actual current revision before acting.

Keep each calibration reading within reach: Now fully in view — Probe observation The immediate decision is whether Z is referenced and what the probe reports before adjusting the bed. Tighten the reading-to-action spacing and reduce minimum action heights on crowded panels, retaining equal growth and larger touch areas when space permits. The wide layout should bring Home Z offset closer to the first viewport. The short landscape bar prioritizes the probe reading while retaining its fixed Back and Stop rail. On tall narrow panels, allow the four actions to use more of the conspicuous empty space. In Universal Large, place the progress value beside its percentage label and center the machine state. Keep the clean round and Universal Small layouts, the already dense 144p layout and the unpictured short-panel variants unchanged. The unpictured Universal Large fallback receives only the matching sidebar changes. Verify wrapping, focus reveal, unavailable and populated probe states, observation refresh, combined axis behavior and rail consistency with companion frames. The narrow portrait title lacks a symbol, which needs a structural change. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No render or interaction verification was possible from this packet.

### Historical comparison or proposal — astra-screen-design.html #leveling-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#leveling-0-0). Historic evidence; reconcile actual current revision before acting.

Keep each calibration reading within reach: Now fully in view — Live Z adjustment The immediate decision is whether Z is referenced and what the probe reports before adjusting the bed. Tighten the reading-to-action spacing and reduce minimum action heights on crowded panels, retaining equal growth and larger touch areas when space permits. The wide layout should bring Home Z offset closer to the first viewport. The short landscape bar prioritizes the probe reading while retaining its fixed Back and Stop rail. On tall narrow panels, allow the four actions to use more of the conspicuous empty space. In Universal Large, place the progress value beside its percentage label and center the machine state. Keep the clean round and Universal Small layouts, the already dense 144p layout and the unpictured short-panel variants unchanged. The unpictured Universal Large fallback receives only the matching sidebar changes. Verify wrapping, focus reveal, unavailable and populated probe states, observation refresh, combined axis behavior and rail consistency with companion frames. The narrow portrait title lacks a symbol, which needs a structural change. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No render or interaction verification was possible from this packet.

### Existing Markdown review (recorded at earlier revision) — leveling.md
Source: [leveling.md](../../../docs/research/screen-reviews/universal/leveling.md). Historic evidence; reconcile actual current revision before acting.

# Leveling Source is `examples/interface-sets/universal/leveling.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `76daa22f7f08a5901eeec52881136980dca2b8c48723e47d289ea41f8443327c`). Three navigation links fit under the two-line heading. Further content needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `62b530f4306156e705fc1290e77d4dffcf0e01af98741d4f41a8355e6c805667`. Three destinations and the subdued mesh action fit. The explanation continues below. Historical desktop Universal browser replay JPEG SHA-256 `e270462f1b3a5fc4372724ea5c693f1bb8504cc2226f64b0bc489ff28e97ff8d`. Three calibration links, disabled mesh action and explanation fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
