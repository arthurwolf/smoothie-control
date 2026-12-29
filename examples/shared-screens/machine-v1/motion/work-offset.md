# Select work system — screen design history

**Source:** [work-offset.yaml](work-offset.yaml) · ID `machine-v1-motion-work-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See the active work coordinate system, switch between G54 to G59 and start setting an origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (210), `navigate` (140), `machine_request` (63), `set_work_offset` (63), `container` (48), `text` (21), `back` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Select work system`, `Active system: Unavailable`, `Set G54 origin…`, `Set G55 origin…`, `Set G56 origin…`, `Set G57 origin…`, `Set G58 origin…`, `Set G59 origin…`, `Set G59.1 origin…`, `Set G59.2 origin…`, `Set G59.3 origin…`, `G54`, `G54, current`, `G55`, `G55, current`, `G56`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"shape": "round", "max_width": 479, "min_height": 160, "max_height": 479, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Work system] Select work system
- CNC: CNC operating modes > [Setup] Milling preparation > [Select work system] Select work system
- Laser: Laser workflow > [Move] Manual movement > [Work system] Select work system

Outgoing authored navigation targets (sample): `zero-confirm.yaml`, `zero-work-origin.yaml`, `zero-g59-1.yaml`, `zero-g59-2.yaml`, `zero-g59-3.yaml`, `coordinate-system.yaml`, `coordinate-g59-1.yaml`, `coordinate-g59-2.yaml`, `coordinate-g59-3.yaml`, `shared/machine-v1/motion/coordinate-systems.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (40, not a reachability claim): [milling-preflight.md](../../../interface-sets/cnc/milling-preflight.md), [motion.md](../../../interface-sets/cnc/motion.md), [prepare.md](../../../interface-sets/cnc/prepare.md), [stock.md](../../../interface-sets/cnc/stock.md), [laser-setup.md](../../../interface-sets/laser/laser-setup.md), [prepare.md](../../../interface-sets/laser/prepare.md), [coordinate-center.md](../../../interface-sets/lathe/coordinate-center.md), [motion.md](../../../interface-sets/lathe/motion.md), [observe-axis.md](../../../interface-sets/lathe/observe-axis.md), [prepare.md](../../../interface-sets/lathe/prepare.md), [turning-preflight.md](../../../interface-sets/lathe/turning-preflight.md), [turning.md](../../../interface-sets/lathe/turning.md), [advanced.md](../../../interface-sets/marlin/advanced.md), [media-load.md](../../../interface-sets/plotter/media-load.md), [media.md](../../../interface-sets/plotter/media.md), [pen.md](../../../interface-sets/plotter/pen.md), [prepare.md](../../../interface-sets/plotter/prepare.md), [coordinate-center.md](../../../interface-sets/smoothie-glcd/coordinate-center.md). Additional callers use the same source route.

Shared body for 9 explicit aliases: [cnc/work-offset.yaml](../../../interface-sets/cnc/work-offset.md), [laser/work-offset.yaml](../../../interface-sets/laser/work-offset.md), [lathe/work-offset.yaml](../../../interface-sets/lathe/work-offset.md), [marlin/work-offset.yaml](../../../interface-sets/marlin/work-offset.md), [plotter/work-offset.yaml](../../../interface-sets/plotter/work-offset.md), [printer/work-offset.yaml](../../../interface-sets/printer/work-offset.md), [prusa/work-offset.yaml](../../../interface-sets/prusa/work-offset.md), [smoothie-glcd/work-offset.yaml](../../../interface-sets/smoothie-glcd/work-offset.md), [universal/work-offset.yaml](../../../interface-sets/universal/work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4858/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+38/−168).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1926/−374).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+15/−13).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+43/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4861/−6271).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/shared-screens/machine-v1/motion/work-offset.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: const shared_work_offset = "shared/machine-v1/motion/work-offset.yaml";

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 107. The 800×480 and 360 round views show all nine systems as disabled choices, an unavailable active frame and an inspection link. Micro shows the 3×3 grid with a continuation cue above the footer; Inspect is not initially visible. The bar's five-plus-four arrangement fits all choices and Inspect. The significant issue is that a cell changes meaning when its system becomes active: a selection request becomes a detail push. The active observation must not follow local focus or a request acknowledgment. Proposal 1: key_value · revise | n7; compact n6 | Use a measured-width inline Active system pair in a centered parent on roomy roots, tone:foreground. Keep centered primitive text when it provides better size or compact fit. Preserve the known integral 1–9 check and mapping; expose explicit stale versus unavailable without changing the controller observation. | key_value has a muted caption and space-between inline layout, not an inherently prominent centered pair. On a circle or wide surface the two parts may become unnecessarily distant. Proposal 2: stack · accept | n19–n38; n9–n17; inspect-work-systems | Keep stable equal-width grid cells with one visible action per frame and consistent gaps, using 3×3 where it fits. On the bar compare 3×3 with the existing five-plus-four arrangement only if target heights remain usable. Give the active cell an explicit Inspect accessible name and distinct navigation symbol; identify other entries as Select Gxx. Preserve all parameter-specific coordinate and origin targets, including G54 zero-confirm and dedicated G59.x routes, separate from set_work_offset. | Prevents an active-cell tap from being mistaken for reselecting the frame or setting its origin. Proposal 3: alert · accept | n5 | Use a small nonclosable warning for uncertain/not-sent delivery and alarm restrictions. Keep readiness reasons independently visible when old delivery exists. Preserve waiting, unsupported, active job and non-Idle distinctions; add the existing alarm inspection route only for a confirmed alarm. Retain session delivery text without treating accepted as active. | Prevents a past request message from masking a current restriction. Proposal 4: scroll_area · accept | Work system body | Keep the active report and exits outside one continuous viewport containing the grid and inspection/origin routes where they overflow. Use a visible scrollbar or fade and reveal full focused actions; never page the systems. | Restores practical access to Inspect on 256 without sacrificing readable G59.x targets. Checks/uncertainties: Check all nine indices and unknown, stale, fractional and out-of-range values across the nine shared consumers. Require one visible action per grid location, with active and focused states independently recognizable. | Verify inactive set_work_offset indices 1–9 without zero_axes, Idle/timestamp, all job exclusions, capability, authorization and pending rejection. Check active links to coordinate-system with G54–G59 and dedicated extended-system routes. | Preserve G54 zero-confirm, G55–G59 zero-work-origin arguments and G59.1–G59.3 dedicated zero routes. Inspect systems remains a separate push. | Compare bar 5+4 against 3×3 only if heights permit; check touch and physical traversal through offscreen Inspect, asynchronous cell replacement, Back and resize. | The actual active and pending grid states and session delivery attribution are not shown. A nine-option radio_group exceeds its eight-item limit; segmented_control caps at five and a selectable picker cannot express the active-cell navigation behavior.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/work-offset.yaml: 3.49-inch bar, landscape cnc/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/work-offset.yaml: 3.49-inch bar, landscape laser/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/work-offset.yaml: 3.49-inch bar, landscape lathe/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/work-offset.yaml: 3.49-inch bar, landscape marlin/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/work-offset.yaml: 3.49-inch bar, landscape plotter/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/work-offset.yaml: 3.49-inch bar, landscape printer/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/work-offset.yaml: 3.49-inch bar, landscape prusa/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/work-offset.yaml: 3.49-inch bar, landscape smoothie-glcd/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/work-offset.yaml: 3.49-inch bar, landscape universal/work-offset.yaml 11 13.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/work-offset.yaml: 2.41-inch cnc/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/work-offset.yaml: 2.41-inch laser/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/work-offset.yaml: 2.41-inch lathe/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/work-offset.yaml: 2.41-inch marlin/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/work-offset.yaml: 2.41-inch plotter/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/work-offset.yaml: 2.41-inch printer/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/work-offset.yaml: 2.41-inch prusa/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/work-offset.yaml: 2.41-inch smoothie-glcd/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/work-offset.yaml: 2.41-inch universal/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/work-offset.yaml: 1.85-inch round cnc/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/work-offset.yaml: 1.85-inch round laser/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/work-offset.yaml: 1.85-inch round lathe/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/work-offset.yaml: 1.85-inch round marlin/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/work-offset.yaml: 1.85-inch round plotter/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/work-offset.yaml: 1.85-inch round printer/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/work-offset.yaml: 1.85-inch round prusa/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/work-offset.yaml: 1.85-inch round smoothie-glcd/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/work-offset.yaml: 1.85-inch round universal/work-offset.yaml 13 12.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/work-offset.yaml: 3.49-inch bar, portrait cnc/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/work-offset.yaml: 3.49-inch bar, portrait laser/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/work-offset.yaml: 3.49-inch bar, portrait lathe/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/work-offset.yaml: 3.49-inch bar, portrait marlin/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/work-offset.yaml: 3.49-inch bar, portrait plotter/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/work-offset.yaml: 3.49-inch bar, portrait printer/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/work-offset.yaml: 3.49-inch bar, portrait prusa/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/work-offset.yaml: 3.49-inch bar, portrait smoothie-glcd/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/work-offset.yaml: 3.49-inch bar, portrait universal/work-offset.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/work-offset.yaml: 5-inch cnc/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/work-offset.yaml: 5-inch laser/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/work-offset.yaml: 5-inch lathe/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/work-offset.yaml: 5-inch marlin/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/work-offset.yaml: 5-inch plotter/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/work-offset.yaml: 5-inch printer/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/work-offset.yaml: 5-inch prusa/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/work-offset.yaml: 5-inch smoothie-glcd/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/work-offset.yaml: 5-inch universal/work-offset.yaml 2 52.9 x 5.4

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-14
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-14). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/work-offset.yaml: Work coordinate shortcuts: The short Work coordinate screen exposes all six systems and retains separate access to G54 zeroing. The reported active system stays above the choices. Session transcript line 58520. Short rectangular Work origin screens retain access to all six coordinate-system details and their zero confirmations. Before route examples/interface-sets/cnc/work-offset.yaml · source SHA-256 a388fcf22c747aa144dc9370bd8375ae042c3fa4d01bd4b72b944a4b888a19ab After route examples/interface-sets/cnc/work-offset.yaml · source SHA-256 599fe560cad9927d788eb914b9e0ad5f733b485a0bfc709819f57d89f3f70f39

### Historical comparison or proposal — panel-design-study.html #s21
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s21). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/work-offset.yaml: Work coordinate system: A target identifies the active work frame. The highlighted system stays separate from the action that opens zeroing.

### Historical comparison or proposal — astra-screen-design.html #work-offset-0-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#work-offset-0-1). Historic evidence; reconcile actual current revision before acting.

Give the active coordinate system a clear visual anchor: G59.3 · 51 × 60 → 51 × 134 px Center the live coordinate-system readout over the preset grid and tighten the square layout’s vertical rhythm to reveal more of the inspection action. On the narrow portrait strip, let all three preset rows absorb the large unused space above Back and Stop while retaining compact secondary actions. Reduce the Universal Small title size to address the visibly truncated round heading. On Universal Large, place state and progress beside their labels to recover navigation space while retaining the full-width job name. Preserve the compact landscape action rail, the shortest layout and the already balanced dedicated round layout. The unpictured short-height and small-round variants remain unchanged because their fit is unverified. Check the revised heading against round edges, unavailable values and physical key hints in companion renders. The narrow portrait title lacks a symbol, which requires a structural change. Verify navigation rail consistency across destinations and review Universal Large eligibility on compact displays against the requested threshold above 800 × 600, separately from the generator’s 600 × 400 minimum.

### Historical comparison or proposal — astra-screen-design.html #work-offset-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#work-offset-0-0). Historic evidence; reconcile actual current revision before acting.

Give the active coordinate system a clear visual anchor: Layout changes · gap, text align, text role Center the live coordinate-system readout over the preset grid and tighten the square layout’s vertical rhythm to reveal more of the inspection action. On the narrow portrait strip, let all three preset rows absorb the large unused space above Back and Stop while retaining compact secondary actions. Reduce the Universal Small title size to address the visibly truncated round heading. On Universal Large, place state and progress beside their labels to recover navigation space while retaining the full-width job name. Preserve the compact landscape action rail, the shortest layout and the already balanced dedicated round layout. The unpictured short-height and small-round variants remain unchanged because their fit is unverified. Check the revised heading against round edges, unavailable values and physical key hints in companion renders. The narrow portrait title lacks a symbol, which requires a structural change. Verify navigation rail consistency across destinations and review Universal Large eligibility on compact displays against the requested threshold above 800 × 600, separately from the generator’s 600 × 400 minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved25
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved25). Historic evidence; reconcile actual current revision before acting.

Work coordinate system: The reason selection is unavailable was tiny. Give job status more weight above the active frame.

### Historical comparison or proposal — screen-layout-trials.html #saved25
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved25). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/work-offset.yaml: Work coordinate system: The reason selection is unavailable was tiny. Give job status more weight above the active frame.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../../docs/research/screen-reviews/cnc/work-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/work-offset.yaml: # CNC Work coordinate system Historical default-theme browser replay of `work-offset.yaml` with the synthetic profile. The [capture matrix](browser-capture-matrix-2.md) records the 256×144, 360×360 round and 1280×720 evidence. The first compact option label touches the old marker, and round truncates the title while keeping the separation between selection and zeroing readable. Landscape displays the six coordinate selections and the separate zeroing route. No command was activated. Additional themes, native rendering and physical input remain open. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../../docs/research/screen-reviews/laser/work-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/work-offset.yaml: # Work offset Source is `examples/interface-sets/laser/work-offset.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `808203ce1bba5e18302914caefa68d484f06c509ba362d0710b379b67f83fb47`). The historical title truncates. Select coordinate system, the missing index and the separate zeroing warning fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `81b562fd3edf840b2128542d17266c85a902952ed6699e59f20173fc2fd36803` for laser. The initial viewport is byte-identical to the frame documented in the [universal-small work-offset review](../universal-small/work-offset.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `9ab81f2b9fb3ecddef0b9f48fd1560b75744c44ce07c6dca3d1f92c04618aea6` for laser. The initial viewport is byte-identical to the frame documented in the [marlin work-offset review](../marlin/work-offset.md). Interaction is tracked separately. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../../docs/research/screen-reviews/lathe/work-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/work-offset.yaml: # Work offset Source is `examples/interface-sets/lathe/work-offset.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `3c5991ce90171ad3699cc4b1f0beffc33b731bd7731b161c47b837be7616c339`). The historical title truncates. Select coordinate system, the missing index and the separate zeroing warning fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `9901040ebbeaf5e44a7b2c14a22338d162ffad5660d4cb6552946bf549c034c3`. The selector, missing index and separate-zeroing warning fit. Historical desktop Lathe browser replay JPEG SHA-256 `c77faa0bce3e1f1a5a2d9b35eb4bb401c8901acba57f73f235082136a386e23a`. The separate-zeroing warning, six selectors and review link fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../../docs/research/screen-reviews/marlin/work-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/work-offset.yaml: # Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `982fa0fd576da583d1e9d3904c185864b5bb71ad8cbf058c579647399d44c783`). The heading truncates. Select coordinate system, the unknown offset index and the complete text distinguishing selection from zeroing fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop tool and coordinate review 1280×720 engine viewport, scaled browser overview, synthetic fixture. The unset active offset, separate zeroing advisory, six coordinate selections and Zero work axes link fit. No control was activated. JPEG SHA-256 `9ab81f2b9fb3ecddef0b9f48fd1560b75744c44ce07c6dca3d1f92c04618aea6`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `0b4576eed4060ba335d27fdacbef63b2c9e3dd03cdd3edc0707e0898570b91d2` for marlin. The coordinate selector, unavailable index and separate-zeroing explanation fit above Back and Stop. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../../docs/research/screen-reviews/plotter/work-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/work-offset.yaml: # Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `f938147bf370d187e6106869b272e05968ff1443ca1e067947a014a72e9c4157`). The heading truncates. Select coordinate system, the unknown offset index and the complete text distinguishing selection from zeroing fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop tool and coordinate review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/work-offset.md#historical-desktop-tool-and-coordinate-review). No control was activated. JPEG SHA-256 `9ab81f2b9fb3ecddef0b9f48fd1560b75744c44ce07c6dca3d1f92c04618aea6`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `8587f4d80c40d1f3ebffec706bcc3c1022bff287c7b1709c4dc7040bc3d1b8de` for plotter. The coordinate selector, unavailable index and separate-zeroing explanation fit above Back and Stop. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../../docs/research/screen-reviews/printer/work-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/work-offset.yaml: # Work offset Source is `examples/interface-sets/printer/work-offset.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `aed2edde29b984ca54d0c31d11f214be628921b9171b0dc4870011151013f04b`). The historical title truncates. Select coordinate system, the missing index and the separate zeroing warning are visible. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `46866bf6349b1b5a6e10f9f79ea401266b571cb3665b8b9bf3ef3d683543b6e6`. The missing offset, selector and separate-zeroing warning fit. Historical desktop Printer browser replay JPEG SHA-256 `22ccbbff549ae4282ad971ab905546230eaaece68838880e7a5df7d068fdb31c`. The separate-zeroing guidance, selectors and review link fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../../docs/research/screen-reviews/prusa/work-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/work-offset.yaml: # Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7c9b6e3086bb35df5d38d8b611ef3ab49115babd31650422f398f44622ff4d71`). The heading truncates. Select coordinate system, the unknown offset index and the complete text distinguishing selection from zeroing fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop tool and coordinate review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/work-offset.md#historical-desktop-tool-and-coordinate-review). No control was activated. JPEG SHA-256 `9ab81f2b9fb3ecddef0b9f48fd1560b75744c44ce07c6dca3d1f92c04618aea6`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `9e9086603b5fb1397bf63c84c48c39a18cf44f248bb3ad96a01a7e77ccd4b236` for prusa. The coordinate selector, unavailable index and separate-zeroing explanation fit above Back and Stop. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../../docs/research/screen-reviews/smoothie-glcd/work-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/work-offset.yaml: # Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4bb6480a4fde8d8e078aabe3a3688728c7910672c4b77c8b98bd5b402c4ce53e`). The heading truncates. Select coordinate system, the unknown offset index and the complete text distinguishing selection from zeroing fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop tool and coordinate review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/work-offset.md#historical-desktop-tool-and-coordinate-review). No control was activated. JPEG SHA-256 `9ab81f2b9fb3ecddef0b9f48fd1560b75744c44ce07c6dca3d1f92c04618aea6`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c8eb9be127c10e256815bb55071aae36375c58b3d5b09b81f9afbc474b42e36a` for smoothie-glcd. The coordinate selector, unavailable index and separate-zeroing explanation fit above Back and Stop. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../../docs/research/screen-reviews/universal/work-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/work-offset.yaml: # Work offset Source is `examples/interface-sets/universal/work-offset.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `36f6b43a222a0c0668dee025fead0da61a73d7b2da0c63b282b66f942e2a021f`). The historical title truncates. Select coordinate system and the unknown index fit. The separate zeroing warning reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `5e13b252c10cdb7dc2440252de6ab03d3f9d6abd696698654cca16cad232777e`. Offset status and zeroing guidance fit; a partial next label sits behind scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `bade5e1a96ced756c1cb7dc6e206094bc5f6d34ec4ea1272ba414e4484b38cc3`. All six coordinate actions, status and zero-review link fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S1 actual operator navigation
Read-only synthetic cnc, panel-landscape; staged YAML SHA-256 df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231. R13-S1-F3: All nine G54–G59.3 targets fit but are visibly disabled; active system is unavailable.. See docs/research/shift-notes.html#ref-R13-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R13 R13-S6 actual operator navigation
Read-only synthetic plotter, panel-portrait; staged YAML SHA-256 df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231. R13-S6-F4: The work-system grid fits and is disabled; the active system is unavailable.. See docs/research/shift-notes.html#ref-R13-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231. R19-S1-F3: Active G54, all selection buttons unsupported.. See docs/research/shift-notes.html#ref-R19-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231. R19-S2-F3: G55 active, selection unsupported.. See docs/research/shift-notes.html#ref-R19-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S4 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231. R19-S4-F3: G59.2 active, selection unsupported.. See docs/research/shift-notes.html#ref-R19-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231. R19-S7-F3: G54 active and selection unsupported.; R19-S7-F11: Select work system, G54 still active.. See docs/research/shift-notes.html#ref-R19-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S8 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231. R19-S8-F3: G55 highlighted active.; R19-S8-F8: G55 remains active.. See docs/research/shift-notes.html#ref-R19-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S10 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231. R19-S10-F3: G59.2 active.; R19-S10-F8: G59.2 still active on selection screen.. See docs/research/shift-notes.html#ref-R19-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S2 actual operator navigation
Synthetic read-only browser preview plotter, panel-landscape; staged YAML SHA-256 df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231. R21-S2-F5: Work system: G55 active, selection unsupported.; R21-S2-F6: Verified observed G55.. See docs/research/shift-notes.html#ref-R21-S2, exact trace and actual capture. No production change or physical qualification.
