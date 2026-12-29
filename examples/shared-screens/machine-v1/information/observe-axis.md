# Axis observations — screen design history

**Source:** [observe-axis.yaml](observe-axis.yaml) · ID `machine-v1-information-observe-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2d41a275046da9f901e4189f7fc780fb2efe007cc8507ec20a19fe07edd881c5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only details of one axis (given as a parameter).

- Root kind: `container`.
- Component/node kinds in current source: `container` (110), `text` (86), `button` (57), `navigate` (38), `back` (13), `icon` (9), `banner` (6), `machine_request` (6), `refresh_status` (6).
- Current visible labels from authored roots (sample, not a render): `Axis observations`, `Axis unavailable.`, `Machine status`, `Back`, `Stop`, `Axis readings`, `Position is stale`, `Refresh`, `Displayed position`, `Machine position`, `Work position`, `Reference`, `Endstops`, `Fine movement`, `Coarse movement`, `Work system`.
- Addressable binding references (sample): `concat(parameters.axis == "a" ? "A" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : "X", " observations")`, `(machine.timestamp ?? 0) <= 0 ? "Waiting for status" : "Axis not available"`, `concat(parameters.axis == "a" ? "A" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : "X", " readings")`.
- Current variant roots: 12 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 0}`; `{"max_width": 319, "priority": 10, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machi`; `{"max_height": 159, "priority": 20, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((mach`; `{"when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machine.configured_axes ?? null) == nul`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"max_width": 319, "priority": 40, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machi`; `{"max_width": 319, "priority": 32, "shape": "round", "min_height": 160, "max_height": 319}`; `{"min_width": 320, "priority": 40, "shape": "round", "min_height": 320}`; `{"min_width": 320, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machine.configured_ax`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? n`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis > [Axis observations] Axis observations
- CNC: CNC operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions > [X] Axis observations
- Universal: Machine dashboard > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions > [X] Axis observations

Outgoing authored navigation targets (sample): `shared/machine-v1/common/status.yaml`, `shared/machine-v1/common/stop.yaml`, `shared/machine-v1/motion/move-axis.yaml`, `shared/machine-v1/motion/work-offset.yaml`.

Direct incoming source references (2, not a reachability claim): [axis-info.md](../../../interface-sets/universal/axis-info.md), [axis-info.md](../motion/axis-info.md).

Shared body for 8 explicit aliases: [cnc/observe-axis.yaml](../../../interface-sets/cnc/observe-axis.md), [laser/observe-axis.yaml](../../../interface-sets/laser/observe-axis.md), [marlin/observe-axis.yaml](../../../interface-sets/marlin/observe-axis.md), [plotter/observe-axis.yaml](../../../interface-sets/plotter/observe-axis.md), [printer/observe-axis.yaml](../../../interface-sets/printer/observe-axis.md), [prusa/observe-axis.yaml](../../../interface-sets/prusa/observe-axis.md), [smoothie-glcd/observe-axis.yaml](../../../interface-sets/smoothie-glcd/observe-axis.md), [universal/observe-axis.yaml](../../../interface-sets/universal/observe-axis.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+5434/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+32/−6).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+64/−47).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+30/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+853/−160).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/information/observe-axis.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; wc -l examples/interface-sets/cnc/observe-axis.yaml; head -60 examples/interface-sets/cnc/observe-axis.yaml | cut -c1-200; grep -n "Checking…" examples/shared-screens/machine-v1/information/observe-axis.yaml examples/shared-screens/machine-v1/common/homing.yaml | cut -c1-420 | head -5; grep -rn "Checking…" examples/interface-sets/*.py examples/shared-screens/author.py | cut -c1-260; rg -l "Refresh" examples/interface-sets/*/*.yaml examples/shared-screens/**/*.yaml | while read f; do rg -q "Checking" $f || echo $f; done | sed 's|.*/\(.*/\)|\1|' | sort | uniq -c | sort -rn | head -60
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/information/observe-axis.yaml:4484: "Checking…" : (screen.status_refresh_delivery ?? "") ==

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 85. The X render shows a warning banner saying Position is stale alongside three apparently valid 10 mm readings. The banner and per-frame results need a common, current snapshot. More critically, the displayed title and configured-axis ternaries map B and C to X. This affects readings, homed/endstop evidence and warnings. At 800×480 Coarse movement is partly below the fold; 360 shows all three position groups but no secondary facts initially; 256×144 shows Shown and Machine only; 640×172 shows three positions and part of Reference/Endstops. This is observation plus navigation, not a jog pad. Proposal 1: key_value · revise | n4/n3 title; n12/n15/n18 positions; n22/n25 reference and endstops; position_stale | Explicitly validate x/y/z/a/b/c and resolve the corresponding uppercase slot and configured ID consistently in every root, falling back to the logical lowercase key only when the whole configuration map is absent. Use known nonnull, unit-bearing mono pairs for Displayed, Machine and Work, with conditional wrapped text for long or stale-age values. Use the same observations for position_stale. Preserve direct endstop source precedence and show both known min/max states when different. Do not present an unsupported axis as X. | Correct logical-axis selection is essential, but key_value alone cannot handle dynamic literal labels, arbitrary wrapping, or the displayed evidence conflict. The endstop source can contain a direct summary or independent min/max observations. Proposal 2: scroll_area · accept | Reference through Work system | Provide one vertical scrolling body with a visible trailing affordance, keeping the title, critical stale warning and Back/Home/Stop stable. Avoid nested scrolling; if necessary scroll secondary readings and links together with the positions while retaining frame identification. | Restores access to the clipped action and facts using touch or physical controls. Proposal 3: stack · accept | n26/n27 Fine movement and Coarse movement | Use a measured equal-growth row on 800×480 with common button sizing; retain a vertical stack on constrained roots. Keep each move-axis push's axis expression and fine/coarse mode; leave Work system separate. | Recovers height and makes alternate movement routes peers without turning them into jog commands. Proposal 4: empty_state · accept | unavailable-reason and Machine status | Use a centered small empty state bound to waiting versus unavailable, with the existing Machine status push on its action. Retain the validated axis name and exits. | Makes missing configuration actionable without pretending a zero reading exists. Proposal 5: banner · additional | position_stale | Retain a small nonclosable warning banner with a11y.label identifying stale position evidence. Bind concise text naming affected frames where it fits; add a verified information asset and a Details action only if the relevant explanatory route is established. Retain the full stale predicate, not an action that clears it. | Makes the warning attributable while leaving unaffected frame readings independently usable. Checks/uncertainties: Use distinct X/B/C values and aliases, missing mappings, mixed stale/known/null, stale ages with future observations, direct versus separate endstops and all reference states. Reconcile the pictured warning with actual bound values. | Check all eight hosts and six arguments. Fine/coarse must push move-axis with the same axis and mode, never jog. Preserve Work system and unavailable Machine status pushes. | Verify the existing repeating 1000 ms query.status gate, timer cancellation and re-entry without overlap; manual Refresh remains refresh_status with its distinct delivery feedback. | Check physical reading and last-link reveal, touch scrolling and Back at every supplied size. | The cause of the banner/readout contradiction and the source and lifecycle of timer samples are not shown. A matching help route has not been supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observe-axis.yaml: 3.49-inch bar, landscape cnc/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observe-axis.yaml: 3.49-inch bar, landscape laser/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observe-axis.yaml: 3.49-inch bar, landscape marlin/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observe-axis.yaml: 3.49-inch bar, landscape plotter/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observe-axis.yaml: 3.49-inch bar, landscape printer/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observe-axis.yaml: 3.49-inch bar, landscape prusa/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observe-axis.yaml: 3.49-inch bar, landscape smoothie-glcd/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observe-axis.yaml: 3.49-inch bar, landscape universal/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observe-axis.yaml: 2.41-inch cnc/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observe-axis.yaml: 2.41-inch laser/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observe-axis.yaml: 2.41-inch marlin/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observe-axis.yaml: 2.41-inch plotter/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observe-axis.yaml: 2.41-inch printer/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observe-axis.yaml: 2.41-inch prusa/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observe-axis.yaml: 2.41-inch smoothie-glcd/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observe-axis.yaml: 2.41-inch universal/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observe-axis.yaml: 1.85-inch round cnc/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observe-axis.yaml: 1.85-inch round laser/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observe-axis.yaml: 1.85-inch round marlin/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observe-axis.yaml: 1.85-inch round plotter/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observe-axis.yaml: 1.85-inch round printer/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observe-axis.yaml: 1.85-inch round prusa/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observe-axis.yaml: 1.85-inch round smoothie-glcd/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observe-axis.yaml: 1.85-inch round universal/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observe-axis.yaml: 3.49-inch bar, portrait cnc/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observe-axis.yaml: 3.49-inch bar, portrait laser/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observe-axis.yaml: 3.49-inch bar, portrait marlin/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observe-axis.yaml: 3.49-inch bar, portrait plotter/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observe-axis.yaml: 3.49-inch bar, portrait printer/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observe-axis.yaml: 3.49-inch bar, portrait prusa/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observe-axis.yaml: 3.49-inch bar, portrait smoothie-glcd/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observe-axis.yaml: 3.49-inch bar, portrait universal/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observe-axis.yaml: 5-inch cnc/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observe-axis.yaml: 5-inch laser/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observe-axis.yaml: 5-inch marlin/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observe-axis.yaml: 5-inch plotter/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observe-axis.yaml: 5-inch printer/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observe-axis.yaml: 5-inch prusa/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observe-axis.yaml: 5-inch smoothie-glcd/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observe-axis.yaml: 5-inch universal/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #observe-axis-0-4
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#observe-axis-0-4). Historic evidence; reconcile actual current revision before acting.

Give each narrow-axis reading a full line: Now fully in view — 10 mm, 10 mm, 10 mm The immediate decision is whether the displayed, machine and work positions agree before choosing a movement or returning with Back. On the narrow portrait display, use the empty vertical space to give each position, reference and endstop reading its own full-width tile. This removes the pictured label truncation and reserves more room for signed values and units. On square displays, reclaim horizontal space inside position tiles and strengthen Universal Small's numeric hierarchy. Tighten the standard landscape bar's spacing to reveal more of the endstop row. Center short machine states and unavailable messages without centering scrolling containers. Preserve the existing round layouts, movement order, exit controls and safety behavior. Unpictured sizes, unavailable and stale states, other axes, long signed readings and populated endstops remain unverified. Check observation refresh capability, missing title symbols on narrow variants, the dash legend, fallback navigation and rail movement using companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #observe-axis-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#observe-axis-0-2). Historic evidence; reconcile actual current revision before acting.

Give each narrow-axis reading a full line: Layout changes · basis, direction, max height, min height, text align, text role The immediate decision is whether the displayed, machine and work positions agree before choosing a movement or returning with Back. On the narrow portrait display, use the empty vertical space to give each position, reference and endstop reading its own full-width tile. This removes the pictured label truncation and reserves more room for signed values and units. On square displays, reclaim horizontal space inside position tiles and strengthen Universal Small's numeric hierarchy. Tighten the standard landscape bar's spacing to reveal more of the endstop row. Center short machine states and unavailable messages without centering scrolling containers. Preserve the existing round layouts, movement order, exit controls and safety behavior. Unpictured sizes, unavailable and stale states, other axes, long signed readings and populated endstops remain unverified. Check observation refresh capability, missing title symbols on narrow variants, the dash legend, fallback navigation and rail movement using companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #observe-axis-0-11
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#observe-axis-0-11). Historic evidence; reconcile actual current revision before acting.

Give each narrow-axis reading a full line: Layout changes · gap, text align The immediate decision is whether the displayed, machine and work positions agree before choosing a movement or returning with Back. On the narrow portrait display, use the empty vertical space to give each position, reference and endstop reading its own full-width tile. This removes the pictured label truncation and reserves more room for signed values and units. On square displays, reclaim horizontal space inside position tiles and strengthen Universal Small's numeric hierarchy. Tighten the standard landscape bar's spacing to reveal more of the endstop row. Center short machine states and unavailable messages without centering scrolling containers. Preserve the existing round layouts, movement order, exit controls and safety behavior. Unpictured sizes, unavailable and stale states, other axes, long signed readings and populated endstops remain unverified. Check observation refresh capability, missing title symbols on narrow variants, the dash legend, fallback navigation and rail movement using companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved8
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved8). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observe-axis.yaml: Axis observations: Idle was visually weaker than all other readings. Give it a full line of body text before the position group.

### Historical comparison or proposal — screen-layout-trials.html #saved8
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved8). Historic evidence; reconcile actual current revision before acting.

Axis observations: Idle was visually weaker than all other readings. Give it a full line of body text before the position group.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../../docs/research/screen-reviews/cnc/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/observe-axis.yaml: # CNC Observe Axis Reviewed the historical initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md). The fixture selects the A observations screen with the same initial layout as the A alias. The old compact marker meets the first metrics, and the round header truncates to “A…”. The body heading gives the axis and the landscape frame shows the full set of readings. See the [shared findings](../shared-causes.md). Alternate themes, focus, scrolled, disabled and native states remain open where applicable. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../../docs/research/screen-reviews/laser/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/observe-axis.yaml: # Observe axis Source is `examples/interface-sets/laser/observe-axis.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `12e357ba662655edb97f6fc2e984449cc623cf54a3de64b7af3fe84d3e68fe15`). The historical A observations title truncates. The body heading, stale-data warning, displayed 40 and missing machine position fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `2cda2261902dbc42a15bfe73e1cd87127e19b78624787bbc45774bf71a73281b` for laser. The initial viewport is byte-identical to the frame documented in the [marlin observe-axis review](../marlin/observe-axis.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `f9f362e4a1ff77ef63dfaa56f6cced062c9e3e6fb4829f3dba449d1515c473d9`. The observation warning fits. The two reading cards begin at the scroll edge. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../../docs/research/screen-reviews/marlin/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/observe-axis.yaml: # A observations Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d8032f9b5aff4e36fd4478d59c4d41fab86e84b4f70e5e54bc57f7be44dc9423`). The title is abbreviated to A… in the historical frame. The synthetic displayed and missing machine readings are distinct. The Work block starts below the initial viewport. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/observe-axis.md#browser-initial-1280720-desktop). SHA-256 `2cda2261902dbc42a15bfe73e1cd87127e19b78624787bbc45774bf71a73281b`. Alternate states and interaction require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `8c08cf6e02001c60622266fde300f746d7d33d14a937cd615871deb8036c02bc` for marlin. The position and reference heading and refresh advisory fit. The measurement cards begin at the scroll edge above Back and Stop. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../../docs/research/screen-reviews/plotter/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/observe-axis.yaml: # A observations Historical round browser first frame at 360×360 with the synthetic profile (JPEG `5a9aa8b1110d2001d09f0a40af20d09e938fe42de11595b43e428de7bbe9f5e9`). The title is abbreviated to A… in the historical frame. The synthetic displayed and missing machine readings are distinct. The Work block starts below the initial viewport. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/observe-axis.md#browser-initial-1280720-desktop). SHA-256 `2cda2261902dbc42a15bfe73e1cd87127e19b78624787bbc45774bf71a73281b`. Alternate states and interaction require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `0b0060494b57fbb5f504dee9e62e5b0b26663f47a3b77c5bcc51da296d61cbe4` for plotter. The position and reference heading and refresh advisory fit. The measurement cards begin at the scroll edge above Back and Stop. No control was activated. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../../docs/research/screen-reviews/printer/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/observe-axis.yaml: # Observe axis Source is `examples/interface-sets/printer/observe-axis.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `7220d075317bf8a5b6249dd26dfb701f35530826362820cc3ee4affe22b6b99a`). The A title, stale-observation guidance, displayed 40 and missing machine position fit. The other values need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `6eae66fcb6d9c905ac4f0e873dfe7b7c3e72b6d39c30e9782cafbed508ae23dd`. The axis and stale-data guidance fit. Reading cards begin at the scroll edge above Back and Stop. Historical desktop Printer browser replay JPEG SHA-256 `51308526e8b757a1e8ed9e594fb04071936e2bb4fd077da1e783d697942efa24`. The A readings, refresh and movement links fit. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../../docs/research/screen-reviews/prusa/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/observe-axis.yaml: # A observations Historical round browser first frame at 360×360 with the synthetic profile (JPEG `50885d094c0b536c084b465e36ea6f2889ece09aa8cb4f0c09361b62f4c444fd`). The title is abbreviated to A… in the historical frame. The synthetic displayed and missing machine readings are distinct. The Work block starts below the initial viewport. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/observe-axis.md#browser-initial-1280720-desktop). SHA-256 `2cda2261902dbc42a15bfe73e1cd87127e19b78624787bbc45774bf71a73281b`. Alternate states and interaction require separate evidence. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/observe-axis.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `3b0ca52ecb13534f56ae46d51132649efc41936d2a125c77441800b3173aeccf`. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../../docs/research/screen-reviews/smoothie-glcd/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/observe-axis.yaml: # A observations Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e0eed6a38d70c7d2a7a34b5243f2acc5bffd574a9714f7f0096fefd2f1725a49`). The title is abbreviated to A… in the historical frame. The synthetic displayed and missing machine readings are distinct. The Work block starts below the initial viewport. Recheck the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The known displayed and work values and the unknown or missing observations are distinguishable. Refresh and both movement links fit above the footer. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `2cda2261902dbc42a15bfe73e1cd87127e19b78624787bbc45774bf71a73281b`. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The A axis guidance fits. The measurement cards begin at the lower scroll boundary. No control was activated. JPEG SHA-256 `3b0ca52ecb13534f56ae46d51132649efc41936d2a125c77441800b3173aeccf`. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../../docs/research/screen-reviews/universal/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/observe-axis.yaml: # Observe axis Source is `examples/interface-sets/universal/observe-axis.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `910dcdb362c772a2aff92cac05866c5b22262fcaf1f6614a707bc55357ebafbf`). The A title, stale-observation guidance, displayed 40 and missing machine position fit. Lower values need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `c8df21f06404c96ecea840d8325f0c9c930b79ea9fec4a4423ab928bdf10ba55`. The axis heading and stale-data guidance fit. Reading cards start at the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `603ed8f7cb92daeefb2aa98d5b52a7d8f496bdbdff87b44b1140ebd085f4e81d`. Observation cards and refresh and movement links fit. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R28 astra-84-1: isolated comparison
Passive axis facts only: wrapped known/stale/missing readings, foreground measured text and reference tag to primitive text. Exact binding expressions, IDs, guards, typed actions and source wording retained. No coordinate resolver change, no machine actions. 3/3 matching static pairs. Both signed displayed and machine values now fully visible with units, previously ellipsized; missing work stays Unknown. Both readings already fit; candidate reduces size without recovering secondary facts, so original preferable. Large original readings already fit; candidate makes them smaller without meaningful gain. Keep original wide. No production change or workflow approval. Baseline `2d41a275046da9f901e4189f7fc780fb2efe007cc8507ec20a19fe07edd881c5`; draft `f6f7b962f5c339f8d4a5dd00978a1a523d11060a633c5f997ebc032c043a7d2a`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r28-astra-84-1).
