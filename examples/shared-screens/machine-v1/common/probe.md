# Probe and reference — screen design history

**Source:** [probe.yaml](probe.yaml) · ID `machine-v1-common-probe` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `76f2e904107e6ce4b26fb2f912dad3c22b16aa8fe12ad71c1bed4ba61883a1b9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Probe signal and Z reference readings.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (28), `navigate` (28), `text` (28), `back` (7), `machine_request` (7), `refresh_status` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Probe and reference`, `Probe routines`, `Probe signal unavailable`, `Reported Z unavailable`, `Active system: Unavailable`, `Inspect work systems`, `Refresh`, `Refresh controller status`, `Select work system`, `Back`, `Stop`, `Probe`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Probe] Probe and reference
- Laser: Laser workflow > [Move] Manual movement > [Probe] Probe and reference
- Printer: Printer dashboard > [Move] Manual movement > [Probe] Probe and reference

Outgoing authored navigation targets (sample): `shared/machine-v1/probing/groups.yaml`, `shared/machine-v1/motion/coordinate-systems.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (17, not a reachability claim): [motion.md](../../../interface-sets/cnc/motion.md), [peripherals.md](../../../interface-sets/cnc/peripherals.md), [stock.md](../../../interface-sets/cnc/stock.md), [peripherals.md](../../../interface-sets/laser/peripherals.md), [motion.md](../../../interface-sets/lathe/motion.md), [peripherals.md](../../../interface-sets/lathe/peripherals.md), [peripherals.md](../../../interface-sets/plotter/peripherals.md), [main.md](../../../interface-sets/smoothie-glcd/main.md), [leveling.md](../../../interface-sets/universal/leveling.md), [motion.md](../../../interface-sets/universal/motion.md), [peripherals.md](../../../interface-sets/universal/peripherals.md), [stock.md](../../../interface-sets/universal/stock.md), [leveling.md](leveling.md), [motion-alt.md](motion-alt.md), [motion.md](motion.md), [peripherals.md](peripherals.md), [overview.md](../information/overview.md).

Shared body for 9 explicit aliases: [cnc/probe.yaml](../../../interface-sets/cnc/probe.md), [laser/probe.yaml](../../../interface-sets/laser/probe.md), [lathe/probe.yaml](../../../interface-sets/lathe/probe.md), [marlin/probe.yaml](../../../interface-sets/marlin/probe.md), [plotter/probe.yaml](../../../interface-sets/plotter/probe.md), [printer/probe.yaml](../../../interface-sets/printer/probe.md), [prusa/probe.yaml](../../../interface-sets/prusa/probe.md), [smoothie-glcd/probe.yaml](../../../interface-sets/smoothie-glcd/probe.md), [universal/probe.yaml](../../../interface-sets/universal/probe.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1391/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+35/−77).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+38/−15).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+636/−83).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ## examples/interface-sets/cnc/probe.yaml [('smoothie-control:route-alias', {'kind': 'navigate', 'target': 'shared/machine-v1/common/probe.yaml', 'arguments': {}})]
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/probe.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 94. The simulated screen reports Probe signal unavailable, Reported Z: 30 mm and Active system: Unavailable. At 800×480 the first two are centered while the active frame is left-aligned; the three actions are separate full-width rows. The 360 circle fits the current state with a two-line signal. At 256×144 Select work system is below the scroll boundary; 640×172 fits all three. Probe routines is not visible. This is a signal/position summary, not a mesh or probing operation: the historical heatmap, histogram, tooltip, popover and transient result proposals lack the required data or task here. Proposal 1: status_led · revise | n6 | Keep explicit Probe triggered/open text as the primary evidence. Only add an accent, blink_ms:0 indicator with bindings.on comparing to 'triggered' under the existing configured-probe predicate, recognized open/triggered states and a verified freshness condition. Supply an accessible label. Without such freshness evidence retain text alone. Show missing signal separately; distinguish an established unconfigured profile from an unknown profile. | status_led supports accent, success, warning and error, not neutral. machine.probe is shown as a string without an independent freshness field. A dark lamp must never stand for unreported contact. Proposal 2: key_value · accept | n7; n8 | Use foreground mono value pairs for Reported Z and Active system. Keep actual signed value plus reported unit, and the integer 1–9 G54–G59.3 mapping. Preserve explicit unavailable and stale cases. Inline on rectangles, measured centered group on round; avoid claiming reported Z is work Z. | Aligns the two facts and improves the small active-system line without rounding or relabeling Z. Proposal 3: stack · revise | n9; n10; n11; probe_catalogue | Place the Refresh button adjacent to the reported readings, retaining its exact refresh_status action and delivery labels. Add a null-safe pending guard if the request lifecycle reliably releases it. Use an equal-growth Inspect/Select row on wide roots, a column within the round safe band, and retain probe_catalogue's profile and probing.available gates. Keep the physical traversal consistent with visual order. | Refresh currently sits between two navigation actions and has no supplied pending guard. Moving it changes navigation order, and introducing a suppression policy must preserve the supported manual request. Proposal 4: scroll_area · accept | Probe and reference action area | Use a single vertical viewport for overflowing actions beneath the readings with a visible continuation marker. Keep exits outside and avoid nested scrolling. | Preserves the hidden Select route and conditional routines without making buttons thinner. Checks/uncertainties: Exercise configured open, triggered, unknown and absent probe, plus missing, loading and ready-without-probe profiles. Verify no signal change triggers a machine request. | Check mapped Z zero, negative, long precision, wrong or missing unit and explicit stale values. Keep Reported Z distinct from work coordinates. Validate work offsets 1–9, fractional and out-of-range reports. | Check routines present/absent, manual refresh pending/no reply/not sent, Inspect versus Select targets, and no probing, homing or offset request from the summary. | Test compact scrolling and complete physical reveal of the last link, round chord and bar rail, Back restoration and all nine shared callers. | The probe freshness source, observation cadence, availability of routines and matching help/schematic assets are not demonstrated. No operation-specific diagram should be inferred from the generic Z reading.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/probe.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Reported Z is displayed separately from unavailable probe signal and active system. All three actions and footer fit. recommendation: Preserve explicit unknown values; keep signal readiness distinct from coordinate readback.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/probe.yaml: 3.49-inch bar, landscape cnc/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/probe.yaml: 3.49-inch bar, landscape laser/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/probe.yaml: 3.49-inch bar, landscape lathe/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/probe.yaml: 3.49-inch bar, landscape marlin/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/probe.yaml: 3.49-inch bar, landscape printer/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/probe.yaml: 3.49-inch bar, landscape prusa/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/probe.yaml: 3.49-inch bar, landscape smoothie-glcd/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/probe.yaml: 3.49-inch bar, landscape universal/probe.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/probe.yaml: 2.41-inch cnc/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/probe.yaml: 2.41-inch laser/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/probe.yaml: 2.41-inch lathe/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/probe.yaml: 2.41-inch marlin/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/probe.yaml: 2.41-inch printer/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/probe.yaml: 2.41-inch prusa/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/probe.yaml: 2.41-inch smoothie-glcd/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/probe.yaml: 2.41-inch universal/probe.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/probe.yaml: 1.85-inch round cnc/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/probe.yaml: 1.85-inch round laser/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/probe.yaml: 1.85-inch round lathe/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/probe.yaml: 1.85-inch round marlin/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/probe.yaml: 1.85-inch round printer/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/probe.yaml: 1.85-inch round prusa/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/probe.yaml: 1.85-inch round smoothie-glcd/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/probe.yaml: 1.85-inch round universal/probe.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/probe.yaml: 3.49-inch bar, portrait cnc/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/probe.yaml: 3.49-inch bar, portrait laser/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/probe.yaml: 3.49-inch bar, portrait lathe/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/probe.yaml: 3.49-inch bar, portrait marlin/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/probe.yaml: 3.49-inch bar, portrait printer/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/probe.yaml: 3.49-inch bar, portrait prusa/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/probe.yaml: 3.49-inch bar, portrait smoothie-glcd/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/probe.yaml: 3.49-inch bar, portrait universal/probe.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-12
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-12). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/probe.yaml: Probe and reference: The probing screen follows the profile’s configured axis map for its position observations. Reported units travel with the readings. Session transcript line 27972. Reference axes, machine status, dashboards, job monitors, probing and calibration use configured axis identifiers. Homing sends the selected configured axis, and position readings show their reported units. Before route examples/interface-sets/cnc/probe.yaml · source SHA-256 81c21f950a7fce8dfe44381826e731784167e2e8433444608afb15745007526b After route examples/interface-sets/cnc/probe.yaml · source SHA-256 8626f9350f7efb74813696ff00c90c3b566490a7acae1f38438042593e3aa28e

### Historical comparison or proposal — astra-screen-design.html #probe-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#probe-0-2). Historic evidence; reconcile actual current revision before acting.

A centered probe readout with refresh directly beneath: Refresh controller status · 243 × 46 → 243 × 64 px Center the probe signal and reported Z together above Refresh so the operator can assess both at a glance. Move the round and tall narrow readouts into the usable middle of the display, and give their signal state stronger emphasis. On the shortest panels retain start-aligned scrolling and inline refresh controls, using more of the available height for the action. Preserve Back, Stop and the large interface’s independent navigation rail. The narrow portrait title lacks a symbol, which cannot be added through presentation fields. Unpictured roots, unavailable readings, long values, focus reveal and rail movement need companion renders. Verify that Refresh actually updates probe observations. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #probe-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#probe-0-3). Historic evidence; reconcile actual current revision before acting.

A centered probe readout with refresh directly beneath: Refresh controller status · 166 × 60 → 166 × 76 px Center the probe signal and reported Z together above Refresh so the operator can assess both at a glance. Move the round and tall narrow readouts into the usable middle of the display, and give their signal state stronger emphasis. On the shortest panels retain start-aligned scrolling and inline refresh controls, using more of the available height for the action. Preserve Back, Stop and the large interface’s independent navigation rail. The narrow portrait title lacks a symbol, which cannot be added through presentation fields. Unpictured roots, unavailable readings, long values, focus reveal and rail movement need companion renders. Verify that Refresh actually updates probe observations. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #probe-0-4
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#probe-0-4). Historic evidence; reconcile actual current revision before acting.

A centered probe readout with refresh directly beneath: Refresh controller status · 254 × 30 → 254 × 48 px Center the probe signal and reported Z together above Refresh so the operator can assess both at a glance. Move the round and tall narrow readouts into the usable middle of the display, and give their signal state stronger emphasis. On the shortest panels retain start-aligned scrolling and inline refresh controls, using more of the available height for the action. Preserve Back, Stop and the large interface’s independent navigation rail. The narrow portrait title lacks a symbol, which cannot be added through presentation fields. Unpictured roots, unavailable readings, long values, focus reveal and rail movement need companion renders. Verify that Refresh actually updates probe observations. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #probe-0-6
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#probe-0-6). Historic evidence; reconcile actual current revision before acting.

A centered probe readout with refresh directly beneath: Refresh controller status · 523 × 44 → 523 × 84 px Center the probe signal and reported Z together above Refresh so the operator can assess both at a glance. Move the round and tall narrow readouts into the usable middle of the display, and give their signal state stronger emphasis. On the shortest panels retain start-aligned scrolling and inline refresh controls, using more of the available height for the action. Preserve Back, Stop and the large interface’s independent navigation rail. The narrow portrait title lacks a symbol, which cannot be added through presentation fields. Unpictured roots, unavailable readings, long values, focus reveal and rail movement need companion renders. Verify that Refresh actually updates probe observations. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved30
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved30). Historic evidence; reconcile actual current revision before acting.

Probe and reference: Group refresh with the probe state and Z reading. The simulated controller still reports Unknown.

### Historical comparison or proposal — screen-layout-trials.html #saved30
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved30). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/probe.yaml: Probe and reference: Group refresh with the probe state and Z reading. The simulated controller still reports Unknown.

### Historical comparison or proposal — shift-notes.html #iris-r7-screen-d129674da8ddc638ab49f8e1
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r7-screen-d129674da8ddc638ab49f8e1). Historic evidence; reconcile actual current revision before acting.

cnc · probe.yaml: shared/machine-v1/common/probe.yaml · synthetic-connected-idle-v1 Observed: Reported Z is displayed separately from unavailable probe signal and active system. All three actions and footer fit. Recommendation: Preserve explicit unknown values; keep signal readiness distinct from coordinate readback.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../../docs/research/screen-reviews/cnc/probe.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/probe.yaml: # CNC — Probe Browser qualification of `examples/interface-sets/cnc/probe.yaml` with the synthetic loopback controller and 360×360 round preset. The retained scene is a 540×541 JPEG from build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `b85bdbad4db06aa1df9fdddfc208e8236e8e1b5df6401058af175999aaf909d5`. The header truncates to “Probe an…”. Probe input uses the missing-data dash, Z position and Refresh probe state are readable, and the footer actions remain distinct. The next card is barely visible behind the indicator. Initial frame only. Alternate geometry, empty and focused states, native fonts, scrolling and physical input remain pending. ## Additional browser sizes The full Probe and reference title fits at both rectangular presets. At the compact preset, the scroll pill overlays the Refresh probe state label; the wider preset exposes the disabled Run probing cycle action and its explanation. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`. - 144p original scene JPEG SHA-256 `c60ac71312086544bd85d9a6727642b8dd5c7a1403700b9fa8fd5b1dcdaf64b4` - 720p original scene JPEG SHA-256 `cd03c426c9dc6aad413960052a99fea6bcf363c61b82ff4f470d4ca4999b1c08` The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-2.md) was also inspected at logical panel size. The heading ellipsizes. The missing probe input, Z value and refresh action fit above the scroll marker. JPEG SHA-256 `f6a30747a240fa53203e6489c56ccb5c4a11cd7397fcca5895cf038f6653794f`.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../../docs/research/screen-reviews/laser/probe.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/probe.yaml: # Probe The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `42dbe48daf6bc172ebd2f7cd859aad0cd4f19353ca6871efa2be7b07bdf48488` | [Reviewed frame](../smoothie-glcd/probe.md) | Historical 720p browser replay JPEG SHA-256 `d076660b96ba4668f9d05bb551fb35c21677fb76a7d29bedb3fbffca043451b3` for laser. The initial viewport is byte-identical to the frame documented in the [marlin probe review](../marlin/probe.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `90259a5c994043c8f5133458e3144ece91f5c0e39bb1968e7ce1b09a52513524`. The missing probe input and Z value fit. The refresh row begins beyond the visible content edge.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../../docs/research/screen-reviews/lathe/probe.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/probe.yaml: # Probe The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `ee6509692f32f01510278c4447f4b3bbe098e701893e154a028c4dda822a7691` | [Reviewed frame](../universal-large/probe.md) | Historical compact Lathe browser replay JPEG SHA-256 `af8f2af0cce90c42191d237e2f74d0a64fcb4808a1ef9b0a80951cb87dbf38da`. The missing probe value and Z reading fit. Refresh starts at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `555032e1d00577caf27e614035c60c7ec4e7ffca7932b875ebf0f2a55229fdcc`. Both readouts, Refresh and the subdued probing action fit.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../../docs/research/screen-reviews/marlin/probe.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/probe.yaml: # Probe and tool length Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7af4d29d8b4afc7200b4331c6a6a13091d639211a15718dbea76a05124b7f0b3`). The heading ellipsizes. Unknown probe input, synthetic Z position and Refresh probe state fit. Lower content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. The unset probe input, simulated Z value of 30, Refresh probe state and subdued Run probing cycle action are visible. The advisory explaining the missing calibrated cycle fits. No action was invoked. JPEG SHA-256 `d076660b96ba4668f9d05bb551fb35c21677fb76a7d29bedb3fbffca043451b3`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `f29db718d5c490fb49795a239a01ae28305e3ff5b7d3ec3c5f13b790d862c8f9` for marlin. The missing probe reading and Z position of 30 fit. The following control begins at the lower scroll edge, with both footer buttons visible. No control was activated.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../../docs/research/screen-reviews/plotter/probe.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/probe.yaml: # Probe and tool length Historical round browser first frame at 360×360 with the synthetic profile (JPEG `765c01a5c02971551208c3dbd3542eca53f71a12d07082737bc5873ec9b225f2`). The heading ellipsizes. Unknown probe input, synthetic Z position and Refresh probe state fit. Lower content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/probe.md#historical-desktop-preferences-probe-and-output-batch). No action was invoked. JPEG SHA-256 `d076660b96ba4668f9d05bb551fb35c21677fb76a7d29bedb3fbffca043451b3`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e91cdf66c2ddc3793aa60278706261f56f84384d3bef6924784e642677845caf` for plotter. The missing probe reading and Z position of 30 fit. The following control begins at the lower scroll edge, with both footer buttons visible. No control was activated.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../../docs/research/screen-reviews/printer/probe.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/probe.yaml: # Probe Source is `examples/interface-sets/printer/probe.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `23ef476ab08f10ee43cc602594bc595af149b343d7281dd0aa35fdaf4f59a5b6`). The missing probe input, reported Z position and Refresh probe state button fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `891e1f9e71ba62061771a85b0428f9f6eb82ee3d399981c11950c27328beb4af`. The missing probe and Z values fit. Refresh starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `d68b98c442c77d4f6ee2d0474e8caae2ffb10141eb46c87171afc4dea36fd05a`. Both readings, Refresh and the subdued probing action fit.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../../docs/research/screen-reviews/prusa/probe.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/probe.yaml: # Probe and tool length Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7a64f765341a2647790ec081ae810f304ea97a108b9a22b6203008e1a221e895`). The heading ellipsizes. Unknown probe input, synthetic Z position and Refresh probe state fit. Lower content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/probe.md#historical-desktop-preferences-probe-and-output-batch). No action was invoked. JPEG SHA-256 `d076660b96ba4668f9d05bb551fb35c21677fb76a7d29bedb3fbffca043451b3`. ## Historical compact observation and editor review 256×144 engine viewport, retained browser preview, synthetic fixture. Byte-identical to the [inspected initial frame](../universal-small/probe.md#historical-compact-observation-and-editor-review). No control was activated. JPEG SHA-256 `9d7e0cb3e0b555c5423b12a32d159e25043b0d07624269140a504af5f76500f8`.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../../docs/research/screen-reviews/smoothie-glcd/probe.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/probe.yaml: # Probe and tool length Historical round browser first frame at 360×360 with the synthetic profile (JPEG `42dbe48daf6bc172ebd2f7cd859aad0cd4f19353ca6871efa2be7b07bdf48488`). The heading ellipsizes. Unknown probe input, synthetic Z position and Refresh probe state fit. Lower content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/probe.md#historical-desktop-preferences-probe-and-output-batch). No action was invoked. JPEG SHA-256 `d076660b96ba4668f9d05bb551fb35c21677fb76a7d29bedb3fbffca043451b3`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `48f3d0317de9851b7ceee4503891cca0343acf03685a8fa20cca2b355daccdb3` for smoothie-glcd. The missing probe reading and Z position of 30 fit. The following control begins at the lower scroll edge, with both footer buttons visible. No control was activated.

### Existing Markdown review (recorded at earlier revision) — probe.md
Source: [probe.md](../../../../docs/research/screen-reviews/universal/probe.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/probe.yaml: # Probe Source is `examples/interface-sets/universal/probe.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `5de9e5fdcb22b33b6392e9742d9c4750be3e129c1c1221d7bda1253d5309e2ca`). The missing probe input, Z position and Refresh probe state button fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `e38f4ef88610a08eb6311e9c48fa092c92e7ae012c0b7dee101d77802262a517`. Probe and Z readings fit. Refresh starts below. Historical desktop Universal browser replay JPEG SHA-256 `d68b98c442c77d4f6ee2d0474e8caae2ffb10141eb46c87171afc4dea36fd05a`. Probe and Z readings, Refresh, disabled cycle and explanation fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 76f2e904107e6ce4b26fb2f912dad3c22b16aa8fe12ad71c1bed4ba61883a1b9. R19-S13-F3: Probe unavailable, Z30 and active G55.; R19-S13-F4: No routines, verified read-only state.. See docs/research/shift-notes.html#ref-R19-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S3 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 76f2e904107e6ce4b26fb2f912dad3c22b16aa8fe12ad71c1bed4ba61883a1b9. R22-S3-F3: Probe open, Z30, G54.; R22-S3-F4: Verified probe open and absence of routine action.. See docs/research/shift-notes.html#ref-R22-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S4 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 76f2e904107e6ce4b26fb2f912dad3c22b16aa8fe12ad71c1bed4ba61883a1b9. R22-S4-F6: Probe signal unavailable; G54 and Z30.; R22-S4-F7: Confirmed unknown signal and no probe routine.. See docs/research/shift-notes.html#ref-R22-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S10 actual operator navigation
Synthetic read-only browser preview cnc, panel-portrait; staged YAML SHA-256 76f2e904107e6ce4b26fb2f912dad3c22b16aa8fe12ad71c1bed4ba61883a1b9. R22-S10-F3: Probe triggered, observed Z30, active G54.; R22-S10-F4: Confirmed triggered telemetry and absent routine.. See docs/research/shift-notes.html#ref-R22-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S11 actual operator navigation
Synthetic read-only browser preview cnc, long-bar-landscape; staged YAML SHA-256 76f2e904107e6ce4b26fb2f912dad3c22b16aa8fe12ad71c1bed4ba61883a1b9. R22-S11-F12: Probe signal unavailable with G54 and Z30.; R22-S11-F13: Verified missing marker and absent probe routine.. See docs/research/shift-notes.html#ref-R22-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · M149 / M150 native cloud replay
Exact authored Probe screens: 10 synthetic viewport/family cases, three independently named observation subjects correct, pending/no-reply/not-sent and retry verified. Acknowledgement initially returns to Refresh without visible success. Simple Refreshed candidate rejected (old connection success persisted); epoch-guarded candidate using existing native receipt shows Refreshed on all 10 and resets on controller replacement. Late old-session acknowledgement becomes No reply. Shared YAML remains unchanged; source proposal and runtime bounds/text only, visual/hardware acceptance pending. [Evidence and exact patch](../../../../docs/research/shift-notes-iris-20261224/M149-M150-PROBE-REFRESH-CLOUD-20261229.json).

### 2026-12-29 · M150 timestamp and M151 navigation
The extended isolated candidate adds last successful status-check age, keeping it visible through a later failed attempt while the Refresh control shows No reply. Ten native runtime cases show Checked now, Checked 5s ago, and Not checked on controller replacement, with the age line fully inside its clip. The same ten verify separate inspect/selection routes, G55 detail and Back before and after the candidate without machine effects. Shared YAML not modified. [Timestamp and exact superseding patch](../../../../docs/research/shift-notes-iris-20261224/M150-TIMESTAMP-CLOUD-20261229.json); [navigation replay](../../../../docs/research/shift-notes-iris-20261224/M151-PROBE-ORIGIN-CLOUD-20261229.json). Visual/hardware acceptance remains pending.
