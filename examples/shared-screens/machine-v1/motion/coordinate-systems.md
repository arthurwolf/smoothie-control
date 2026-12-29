# Inspect work systems — screen design history

**Source:** [coordinate-systems.yaml](coordinate-systems.yaml) · ID `machine-v1-motion-coordinate-systems` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pick which of the work coordinate systems G54 to G59 to look at or use.

- Root kind: `container`.
- Component/node kinds in current source: `button` (88), `navigate` (80), `container` (40), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Inspect work systems`, `G54`, `G55`, `G56`, `G57`, `G58`, `G59`, `G59.1`, `G59.2`, `G59.3`, `Back`, `Stop`, `Inspect`, `Inspect systems`, `Work systems`.
- Addressable binding references (sample): `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 1 ? "G54 · active" : "G54"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 2 ? "G55 · active" : "G55"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 3 ? "G56 · active" : "G56"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 4 ? "G57 · active" : "G57"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 5 ? "G58 · active" : "G58"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 6 ? "G59 · active" : "G59"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 7 ? "G59.1 · active" : "G59.1"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 8 ? "G59.2 · active" : "G59.2"`, `((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0) == 9 ? "G59.3 · active" : "G59.3"`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Plotter: Plot workflow > [Prepare] Drawing preparation > [Drawing origin] Inspect work systems
- CNC: CNC operating modes > [Files] Files > [Review] Review job > [Work system] Inspect work systems
- CNC: CNC operating modes > [Jog] Manual movement > [Probe] Probe and reference > [Inspect work systems] Inspect work systems

Outgoing authored navigation targets (sample): `coordinate-system.yaml`, `coordinate-g59-1.yaml`, `coordinate-g59-2.yaml`, `coordinate-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (10, not a reachability claim): [job-review.md](../../../interface-sets/cnc/job-review.md), [job-review.md](../../../interface-sets/lathe/job-review.md), [drawing-preflight.md](../../../interface-sets/plotter/drawing-preflight.md), [media.md](../../../interface-sets/plotter/media.md), [drawing-preflight.md](../../../interface-sets/universal/drawing-preflight.md), [job-review.md](../../../interface-sets/universal/job-review.md), [media.md](../../../interface-sets/universal/media.md), [probe.md](../common/probe.md), [tool-detail.md](tool-detail.md), [work-offset.md](work-offset.md).

Shared body for 9 explicit aliases: [cnc/coordinate-systems.yaml](../../../interface-sets/cnc/coordinate-systems.md), [laser/coordinate-systems.yaml](../../../interface-sets/laser/coordinate-systems.md), [lathe/coordinate-systems.yaml](../../../interface-sets/lathe/coordinate-systems.md), [marlin/coordinate-systems.yaml](../../../interface-sets/marlin/coordinate-systems.md), [plotter/coordinate-systems.yaml](../../../interface-sets/plotter/coordinate-systems.md), [printer/coordinate-systems.yaml](../../../interface-sets/printer/coordinate-systems.md), [prusa/coordinate-systems.yaml](../../../interface-sets/prusa/coordinate-systems.md), [smoothie-glcd/coordinate-systems.yaml](../../../interface-sets/smoothie-glcd/coordinate-systems.md), [universal/coordinate-systems.yaml](../../../interface-sets/universal/coordinate-systems.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2707/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+77/−239).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+868/−226).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+1835/−1776).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+109/−27).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1177/−1038).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b7/examples/interface-sets/cnc/coordinate-systems.yaml -> shared/machine-v1/motion/coordinate-systems.yaml [{'shape': 'rect', 'min_width': 400, 'min_height': 180, 'max_height': 240}, {'shape': 'rect', 'min_width': 700, 'min_height': 400}, {'max_width': 319}, {'max_height': 159}, {'max_width': 319, 'shape': 'round', 'min_height': 160, 'max_height': 319}, {'shape': 'round', 'min_height': 320, 'max_width': 479, 'm

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 57. The 800×480 three-by-three grid is effective: all nine destinations and exits fit. The 360 view shows seven full rows and part of the next; 256×144 shows five; 640×172 shows three full rows and a partial fourth despite ample horizontal space. These are scroll boundaries, not proof of inaccessible content. All entries inspect a frame by navigation. The historical coordinate-systems table proposal is unsuitable: there is no matrix of offsets here, and a table would require maintained cell state and lose the individual routes. Proposal 1: stack · accept | n6 | Retain the three-by-three 800 layout. For 640×172 try three small-gap rows of three equal growing cells with usable minima and center each icon/label group. On the 360 circle test a safe three-column grid against a two-column fallback, measuring G59.3 · active and the required hit sizes. At 144p use the greatest column count that preserves complete labels and targets; retain authored order and IDs. | Exposes more choices immediately, especially on the bar, without converting inspection into a selection command. Proposal 2: scroll_area · revise | n14 | Keep the existing continuous viewport if functional, or replace it with one vertical sizing:fill scroll_area with a descriptive a11y.label and nonshrinking rows. Prefer fade:false where the runtime cue is present; otherwise reserve sufficient trailing clearance. Keep shell controls outside and restore the originating system and its list position through the existing navigation/runtime context. | scroll_area's fade is an unconditional 20 px bottom canvas, not a state-aware scrollbar. It can obscure the last 144p row or the already visible continuation cue. Its content wrapper does not itself restore selection by system. Proposal 3: label · accept | n4 | Add a compact foreground Active: G… or Active: No reading summary using known integer indices 1–9 only, distinguishing explicit stale reports. Keep per-button active text where it fits; prevent suffix growth from moving cells. Preserve the short task title on round and bar roots. | Shows the active frame even if its entry is offscreen and distinguishes missing telemetry from selection focus. Checks/uncertainties: Compare 3×3 at 640×172 against the current list, and 2-column versus 3-column trials on 360 and 256. Measure the longest active suffix, actual touch bounds, key gutters and translated labels before choosing. Retain a list when necessary. | Check known integer indices 1–9, null, stale, invalid and fractional readings. Changing active state must not move focus or mark the last inspected frame active. | Navigate G54–G59 with matching system arguments and G59.1–G59.3 through dedicated aliases. Verify all nine hosts, particularly lathe and extended-frame availability. No set_work_offset on this menu. | Traverse to the last item with touch, wheel, encoder, arrows and two-button input, activate, Back and resize. | No active-frame fixture or route definitions for every extended-frame alias are shown. The images cannot establish whether the existing scroll cue and focus reveal work.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: 3.49-inch bar, landscape cnc/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-systems.yaml: 3.49-inch bar, landscape laser/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/coordinate-systems.yaml: 3.49-inch bar, landscape lathe/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-systems.yaml: 3.49-inch bar, landscape marlin/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-systems.yaml: 3.49-inch bar, landscape plotter/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-systems.yaml: 3.49-inch bar, landscape printer/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-systems.yaml: 3.49-inch bar, landscape prusa/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-systems.yaml: 3.49-inch bar, landscape smoothie-glcd/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-systems.yaml: 3.49-inch bar, landscape universal/coordinate-systems.yaml 9 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: 2.41-inch cnc/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-systems.yaml: 2.41-inch laser/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/coordinate-systems.yaml: 2.41-inch lathe/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-systems.yaml: 2.41-inch marlin/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-systems.yaml: 2.41-inch plotter/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-systems.yaml: 2.41-inch printer/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-systems.yaml: 2.41-inch prusa/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-systems.yaml: 2.41-inch smoothie-glcd/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-systems.yaml: 2.41-inch universal/coordinate-systems.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: 1.85-inch round cnc/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-systems.yaml: 1.85-inch round laser/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/coordinate-systems.yaml: 1.85-inch round lathe/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-systems.yaml: 1.85-inch round marlin/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-systems.yaml: 1.85-inch round plotter/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-systems.yaml: 1.85-inch round printer/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-systems.yaml: 1.85-inch round prusa/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-systems.yaml: 1.85-inch round smoothie-glcd/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-systems.yaml: 1.85-inch round universal/coordinate-systems.yaml 11 29.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: 3.49-inch bar, portrait cnc/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-systems.yaml: 3.49-inch bar, portrait laser/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/coordinate-systems.yaml: 3.49-inch bar, portrait lathe/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-systems.yaml: 3.49-inch bar, portrait marlin/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-systems.yaml: 3.49-inch bar, portrait plotter/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-systems.yaml: 3.49-inch bar, portrait printer/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-systems.yaml: 3.49-inch bar, portrait prusa/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-systems.yaml: 3.49-inch bar, portrait smoothie-glcd/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-systems.yaml: 3.49-inch bar, portrait universal/coordinate-systems.yaml 11 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s20
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s20). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: Work coordinate systems: Removing a repeated introduction brings all nine choices into view at this size. The grid symbol matches the selector and the footer stays visible.

### Historical comparison or proposal — astra-screen-design.html #coordinate-systems-0-4
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#coordinate-systems-0-4). Historic evidence; reconcile actual current revision before acting.

Nine origins at a glance: Now fully in view — G59.1, G59.2, G59.3 Make the coordinate selector easier to scan and keep the final G59.3 choice visible on the square and 144p panels. Tighten row spacing before reducing touch height, center the large three-column tiles, and let portrait rows use the empty space above Back and Stop. Keep round lists left-aligned and scrollable. Center the short state and pair Progress with its value in the large interface. The 144p compromise uses 20-pixel rows. Unpictured variants and focus reveal require render verification. The narrow portrait and larger round headers lack a symbol, which needs a structural edit. Check the clipped vertical titles and rail continuity with companion frames. Review Universal Large eligibility against the requested threshold above 800 × 600, separately from the generator minimum of 600 × 400.

### Historical comparison or proposal — astra-screen-design.html #coordinate-systems-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#coordinate-systems-0-0). Historic evidence; reconcile actual current revision before acting.

Nine origins at a glance: Now fully in view — G59.3 Make the coordinate selector easier to scan and keep the final G59.3 choice visible on the square and 144p panels. Tighten row spacing before reducing touch height, center the large three-column tiles, and let portrait rows use the empty space above Back and Stop. Keep round lists left-aligned and scrollable. Center the short state and pair Progress with its value in the large interface. The 144p compromise uses 20-pixel rows. Unpictured variants and focus reveal require render verification. The narrow portrait and larger round headers lack a symbol, which needs a structural edit. Check the clipped vertical titles and rail continuity with companion frames. Review Universal Large eligibility against the requested threshold above 800 × 600, separately from the generator minimum of 600 × 400.

### Historical comparison or proposal — astra-screen-design.html #coordinate-systems-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#coordinate-systems-0-3). Historic evidence; reconcile actual current revision before acting.

Nine origins at a glance: G59.3 · 166 × 60 → 166 × 110 px Make the coordinate selector easier to scan and keep the final G59.3 choice visible on the square and 144p panels. Tighten row spacing before reducing touch height, center the large three-column tiles, and let portrait rows use the empty space above Back and Stop. Keep round lists left-aligned and scrollable. Center the short state and pair Progress with its value in the large interface. The 144p compromise uses 20-pixel rows. Unpictured variants and focus reveal require render verification. The narrow portrait and larger round headers lack a symbol, which needs a structural edit. Check the clipped vertical titles and rail continuity with companion frames. Review Universal Large eligibility against the requested threshold above 800 × 600, separately from the generator minimum of 600 × 400.

### Historical comparison or proposal — iris-ui-proposal-comparisons-2026-12-24.html #cnc-active-frame-unavailable
Source: [iris-ui-proposal-comparisons-2026-12-24.html](../../../../docs/research/iris-ui-proposal-comparisons-2026-12-24.html#cnc-active-frame-unavailable). Historic evidence; reconcile actual current revision before acting.

2. Unknown active coordinate system: cnc · 800×480 · shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Real alert inserts a thin explicit unknown-state banner above all nine system controls, with no apparent loss of controls. Next validation: Useful, but text is very small even at native 800×480; tune font and verify compact/round variants. Baseline SHA256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071 Draft SHA256 7e655ae687597668ff886578f0f3e6705785eb048939fd132bceaa5c730f8177 Renderer SHA256 018c1d37a5eba95830d3eaf54481733c696dd77022a9b0d3978e664d14bfdabf

### Historical comparison or proposal — screen-layout-trials.html #trial1
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial1). Historic evidence; reconcile actual current revision before acting.

Work coordinate systems: My assessment Missed improvement. Compact spacing brings G59.1 and G59.2 fully above the footer at 360 px. The count rises from eight complete buttons to ten. The larger labels also differ despite the model’s explanation. Kilo The labels version is unchanged from the original and compact shrinks the G-code buttons, so neither improves label readability.

### Historical comparison or proposal — screen-layout-trials.html #trial1
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#trial1). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-systems.yaml: Work coordinate systems: My assessment Missed improvement. Compact spacing brings G59.1 and G59.2 fully above the footer at 360 px. The count rises from eight complete buttons to ten. The larger labels also differ despite the model’s explanation. Kilo The labels version is unchanged from the original and compact shrinks the G-code buttons, so neither improves label readability.

### Historical comparison or proposal — shift-notes.html #iris-screen-63a0cf25241dc830b7b82aad
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-screen-63a0cf25241dc830b7b82aad). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: Work system inspection has no current-system cue in this view: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 · blueprint-dark Observed: 800×480 grid shows all G54 through G59.3 equally. G54 has a down glyph indicating input hint; that is not proof G54 is active. No current system evidence visible in this frame. Recommendation: When reported active frame exists, show a distinct text badge (Active) without changing selection; if absent explicitly say active system not reported. Preserve inspection vs activation. This is a follow-up of older work-system notes; compare reported and unavailable cases, not a new independent bug. Component: badge · draft render requested. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-screen-63a0cf25241dc830b7b82aad
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-screen-63a0cf25241dc830b7b82aad). Historic evidence; reconcile actual current revision before acting.

Work system inspection has no current-system cue in this view: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 · blueprint-dark Observed: 800×480 grid shows all G54 through G59.3 equally. G54 has a down glyph indicating input hint; that is not proof G54 is active. No current system evidence visible in this frame. Recommendation: When reported active frame exists, show a distinct text badge (Active) without changing selection; if absent explicitly say active system not reported. Preserve inspection vs activation. This is a follow-up of older work-system notes; compare reported and unavailable cases, not a new independent bug. Component: badge · draft render requested. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-63a0cf25241dc830b7b82aad
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-63a0cf25241dc830b7b82aad). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: Active work-system ambiguity reproduced: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Observed: All nine tiles are equally styled; G54 has a focus/control hint, not an active-system marker. Recommendation: Repair and render proposed explicit unavailable-state cue. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-63a0cf25241dc830b7b82aad
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-63a0cf25241dc830b7b82aad). Historic evidence; reconcile actual current revision before acting.

Active work-system ambiguity reproduced: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Observed: All nine tiles are equally styled; G54 has a focus/control hint, not an active-system marker. Recommendation: Repair and render proposed explicit unavailable-state cue. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

cnc-active-frame-unavailable-draft — comparison unavailable: Native renderer rejected draft YAML. The original screen is retained above; no draft image or successful improvement exists.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-1b4678bbe2c2e38f2922196f
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-1b4678bbe2c2e38f2922196f). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: Round work-system list truncates final options: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Observed: G54 through G59.1 fit; lower entries are clipped with a small down hint. There is no explicit indication of current active system. Recommendation: Keep list with a visible scroll cue and distinguish active/unknown state from focus; verify all nine reachable by real input on round display. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-1b4678bbe2c2e38f2922196f
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-1b4678bbe2c2e38f2922196f). Historic evidence; reconcile actual current revision before acting.

Round work-system list truncates final options: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Observed: G54 through G59.1 fit; lower entries are clipped with a small down hint. There is no explicit indication of current active system. Recommendation: Keep list with a visible scroll cue and distinguish active/unknown state from focus; verify all nine reachable by real input on round display. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-63a0cf25241dc830b7b82aad
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-63a0cf25241dc830b7b82aad). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: CNC work-system baseline reproduced: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Observed: Exact R5 PNG: all nine systems fit but unknown active system is not explicit. Recommendation: Repair candidate alert ID and verify whether all nine system controls remain available without new clipping. Component candidate: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-63a0cf25241dc830b7b82aad
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-63a0cf25241dc830b7b82aad). Historic evidence; reconcile actual current revision before acting.

CNC work-system baseline reproduced: coordinate-systems.yaml → shared/machine-v1/motion/coordinate-systems.yaml · synthetic-connected-idle-v1 Observed: Exact R5 PNG: all nine systems fit but unknown active system is not explicit. Recommendation: Repair candidate alert ID and verify whether all nine system controls remain available without new clipping. Component candidate: alert. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../../docs/research/screen-reviews/cnc/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-systems.yaml: # CNC Coordinate Systems Reviewed the default-theme initial browser renders at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized from the harness JPEG to target dimensions, and the two larger geometries were checked in scaled previews. Exact hashes and reproduction are in the [capture matrix](browser-capture-matrix.md). Compact and round show the overflow marker over G55. Round truncates the title to “Work…”. The landscape preview shows G54 through G59. See the [shared cause ledger](../shared-causes.md) for the scroll marker and round title. Alternate themes, focus, scrolling and native behavior remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../../docs/research/screen-reviews/laser/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-systems.yaml: # Laser coordinate systems ## Browser initial 256×144 The work-origins explanation and G54 fit. The remaining coordinate links are scrollable. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `b814f34efc474c4c686d4a4a7df91d42bfefae39b7f7dca82bb25d15f8b78cf7`. Historical 720p browser replay JPEG SHA-256 `8d837f1f77118b920813813254510ddc4d6ccd2638f67b5e274bd81a44511c27` for laser. The initial viewport is byte-identical to the frame documented in the [marlin coordinate-systems review](../marlin/coordinate-systems.md). Interaction is tracked separately. Historical round Laser browser replay JPEG SHA-256 `69ae6bdf0235896dbe7e1febfc551376130b5a78a1711faf4d9eba306ba0845d`. The heading ellipsizes. The origins guidance and G54 fit; the next choice starts at the scroll cue.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../../docs/research/screen-reviews/lathe/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/coordinate-systems.yaml: # Lathe coordinate systems ## Browser initial 256×144 The work-origins explanation and G54 fit. The remaining coordinate links are scrollable. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `0303807096507441cf6af92567eaf3b12cd9d2f3b8b82e71338d923c181061ee`. Historical round Lathe browser replay JPEG SHA-256 `24aea758c9583af0294804ecb767cb79a4ac9b8152289d44fd719629dc25d0c3`. The historical heading ellipsizes. Origins guidance and G54 fit. The next choice meets the scroll cue. Historical desktop Lathe browser replay JPEG SHA-256 `c423f06e2d169c57281acb2a0a9141813a26cb33437fa8fb6e038ab7be8e947e`. All six coordinate destinations fit.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../../docs/research/screen-reviews/marlin/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-systems.yaml: # Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `09fccc69de2c6a99a450d1cb0d57925de18184a78fd5bc1d8953c7df4deb4774`). The Work origins card and G54 destination are readable. The historical header abbreviates before coordinate systems and G55 enters at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop coordinate review 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/coordinate-systems.md#historical-desktop-coordinate-review). No control was activated. JPEG SHA-256 `8d837f1f77118b920813813254510ddc4d6ccd2638f67b5e274bd81a44511c27`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `7d09f424e32d1ac0d69c9db687f125d53f821143f006fbec418d5d5f349e0a72` for marlin. The Work origins guidance and G54 link fit, with further systems below the scroll cue. No control was activated.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../../docs/research/screen-reviews/plotter/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-systems.yaml: # Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ae01018fd135dc28d9db40ab43c91b2030752f495c8091063922d47414da1124`). The Work origins card and G54 destination are readable. The historical header abbreviates before coordinate systems and G55 enters at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical initial 256×144 compact image match The retained JPEG is byte-identical to the [reviewed initial frame](../universal-large/coordinate-systems.md). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `fadc0ed8083bd4430591bd287ebd306b5abdc79278b30f51b69625c24c34d355`. ## Historical desktop coordinate review 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/coordinate-systems.md#historical-desktop-coordinate-review). No control was activated. JPEG SHA-256 `8d837f1f77118b920813813254510ddc4d6ccd2638f67b5e274bd81a44511c27`.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../../docs/research/screen-reviews/printer/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-systems.yaml: # Coordinate systems Source is `examples/interface-sets/printer/coordinate-systems.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `661356e2548e077231f6a1c5c3e4a651ecb76c2ba8579feb4465cad7f037324d`). The historical title is truncated after Work coordinate…. The Work origins card and G54 link are readable. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The rebuilt browser with the shared round title layout paints the complete Work coordinate systems title on two lines at 360×360. Work origins, G54 and the footer remain visible. Matched configuration at 256×144 and 1280×720 paints the full title on one line. Scene PNG SHA256 values are `0cfb59d8512f2abd2dabc3592fb7f5b59854949ea617373ff6ea3750a34ca875` (round), `2ffcfe6ae21713737ada2991c7e612b12f2599e904a5cde8501b3bc22ddd152a` (compact) and `fbf4d31ace8b5db8158a3b6817c15e90fe96be2d027492792c1df71c73175b2f` (wide). This is an additional consumer of the [shared heading repair](../host/round-header-fit.md). Historical compact Printer browser replay JPEG SHA-256 `24d68d8508423630360162df33278cf7576ac50942f80b8dddb56da5837a8708`. Origin guidance and G54 fit above the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `a6c7f1f6d8cdb2c23154a576d1c9a7d758d9a178e0b4db9b4a07e2bf901e56d7`. All six coordinate links fit.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../../docs/research/screen-reviews/prusa/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-systems.yaml: # Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `5a177b9bb90198ca200c29c1b7ec0ac96e4d45cc0ad5c1deacc9bb5827b87f2f`). The Work origins card and G54 destination are readable. The historical header abbreviates before coordinate systems and G55 enters at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop coordinate review 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/coordinate-systems.md#historical-desktop-coordinate-review). No control was activated. JPEG SHA-256 `8d837f1f77118b920813813254510ddc4d6ccd2638f67b5e274bd81a44511c27`. ## Historical compact operations review 5 256×144 engine viewport, 384×216 retained image, synthetic fixture. Work origins explains G54 through G59. G54 is visible and the scroll marker indicates further destinations. No control was activated. JPEG SHA-256 `a000a0da468d5e90ca547c2bc01fb965b210d4c21dc26be228bf89e514066d14`.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../../docs/research/screen-reviews/smoothie-glcd/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-systems.yaml: # Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b3667eed966916c0c0034aa2a8269c8161eff0438992f1904ef4b47a6feebb57`). The Work origins card and G54 destination are readable. The historical header abbreviates before coordinate systems and G55 enters at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop coordinate review 1280×720 engine viewport, scaled overview, synthetic fixture. All six coordinate-system destinations and the Work origins explanation fit above the fixed footer. No control was activated. JPEG SHA-256 `8d837f1f77118b920813813254510ddc4d6ccd2638f67b5e274bd81a44511c27`. ## Historical compact operations review 5 256×144 engine viewport, 384×216 retained image, synthetic fixture. Byte-identical to the [inspected initial frame](../prusa/coordinate-systems.md#historical-compact-operations-review-5). No control was activated. JPEG SHA-256 `a000a0da468d5e90ca547c2bc01fb965b210d4c21dc26be228bf89e514066d14`.

### Existing Markdown review (recorded at earlier revision) — coordinate-systems.md
Source: [coordinate-systems.md](../../../../docs/research/screen-reviews/universal/coordinate-systems.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-systems.yaml: # Work coordinate systems Historical compact browser first frame at 256×144 (JPEG `eeb1569c06da45711e989ec91be2d86520fbdcde66a84da5f00689b815540fd1`). Work origins and the first G54 action fit. The remaining systems continue in the scrolling viewport. Historical round Universal browser replay JPEG SHA-256 `aa778a1e5095e722a31adbf6bc61bab22cdf69bfa7180a97afdcde886202c96f`. Heading ellipsizes; the Work origins card provides context and the G54 link fits. Historical desktop Universal browser replay JPEG SHA-256 `f33367e5e076057352a7e6de0588d0aeb51ff9f114a93135af9e9a0936f53d3d`. All six work-origin destinations fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-24 · Iris R10 paired navigation evidence

Candidate only, not implemented. All nine work system labels and Home/Back remain visible. The unknown frame notice is small relative to buttons. G54 details and Back open; selection and coordinate changes were not executed. Actual same-fixture before/after screen and paired raw browser recordings: [comparison report](../../../../docs/research/iris-ui-proposal-comparisons-2026-12-24.html#cnc-active-frame-unavailable). One geometry, additional sizes and eligibility cases pending. NI-Build receipt 237b581121484fcca12c7028c1214b64.

### 2026-12-25 · R19 R19-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071. R19-S1-F4: Inspection catalogue marks G54 active; G55 separate.; R19-S1-F7: Catalogue reopened; G55 available.. See docs/research/shift-notes.html#ref-R19-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071. R19-S2-F4: Inspection catalogue; active text wraps.. See docs/research/shift-notes.html#ref-R19-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071. R19-S3-F3: Catalogue shows no active mark.. See docs/research/shift-notes.html#ref-R19-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S4 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071. R19-S4-F4: Catalogue correctly marks G59.2 active.. See docs/research/shift-notes.html#ref-R19-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071. R19-S7-F4: Catalogue marks G54 active.; R19-S7-F7: Back to catalogue.; R19-S7-F10: Catalogue with G55 focus.. See docs/research/shift-notes.html#ref-R19-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S8 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071. R19-S8-F4: Catalogue shows G55 active.; R19-S8-F7: Back to catalogue.. See docs/research/shift-notes.html#ref-R19-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S9 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071. R19-S9-F3: Catalogue no active mark.; R19-S9-F6: Catalogue.. See docs/research/shift-notes.html#ref-R19-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S10 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071. R19-S10-F4: Catalogue marks G59.2 active.; R19-S10-F7: Catalogue.. See docs/research/shift-notes.html#ref-R19-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S15 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 5a47042abaae2e8d7c8d33de4681c9c692abe0ec3cd63628c4be4582449fb071. R19-S15-F7: Work-coordinate catalogue.; R19-S15-F8: G54 active verified.. See docs/research/shift-notes.html#ref-R19-S15, exact trace and actual capture. No production change or physical qualification.
