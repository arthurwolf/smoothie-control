# Prepare machine — screen design history

**Source:** [prepare.yaml](prepare.yaml) · ID `universal-prepare` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4e9b5a9c86218e6f66b7f67d5e144305b56de9ebd367b449ba82ee7e9e9da47d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu before a job (homing, movement, temperature, filament, calibration, origin, tool).

- Root kind: `container`.
- Component/node kinds in current source: `button` (128), `navigate` (120), `container` (80), `text` (16), `back` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Prepare machine`, `Machine type not detected`, `Detect machine`, `Preparation`, `Reference`, `Move axes`, `Tool selection`, `Temperature`, `Filament`, `Bed / calibration`, `Work origin`, `Back`, `Stop`, `Prepare`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine

Outgoing authored navigation targets (sample): `discovery.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `preflight-center.yaml`, `shared/machine-v1/common/homing.yaml`, `motion.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `filament.yaml`, `leveling.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+930/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4357/−289).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+147/−461).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+124/−112).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+106/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+312/−16).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 497. At 800×480 full-width links stop after Filament despite clear horizontal room for parallel choices. The circle, 256×144 and 640×172 bar show Preparation, Reference, Move axes and Temperature followed by overflow. The visible Preparation caption does not establish whether it opens one preflight or the library; the merged facts include different parent branches and variant IDs. Historical prepare stack and heading proposals support grouping, but an accordion or extra headings would hide or displace routine actions and cannot reproduce arbitrary live item filtering. Proposal 1: panel · accept | n7 / n10 / n13 / n16 / n19 / n22 / n24–n30 | Resolve each variant's conditional parent before editing. In a plain wrapping panel use two equal growing columns on 800 and the bar, preserving logical order, minimum widths, gaps and the existing compact single-column layouts. Name direct preparation pushes Print prep, Milling prep, Laser prep, Drawing prep or Turning prep as appropriate; call the preflight-center action Preparation library. Preserve all capability guards and fixed routes, including tool-or-spindle and extruder-or-bed. | Uses spare width to show more tasks and removes indistinguishable Preparation destinations without guessing that all merged nodes coexist. Proposal 2: alert · revise | prepare-machine-unknown / prepare-detect | Use status-specific short text and one Detect machine navigation action under the original guard. On roots where measured alert action bounds and the literal 16-character action limit are acceptable, use a small nonclosable alert with events.action pushing discovery.yaml. Otherwise retain a separately bounded button. Keep every independently available preparation link and avoid duplicated detection triggers. | A small alert's action is positioned below the message and has no explicit minimum hit height. The original non-ready predicate includes loading, unknown and error. On micro a replacement may cost more than the existing line and independent button. Proposal 3: scroll_area · accept | Prepare machine | Use one vertical fill viewport around the action region; keep the wrapping panel itself non-scrolling. Include all offscreen links in focus traversal and preserve the selected route and position on return; keep the title and exits fixed. | Maintains access to lower items such as Work origin without splitting the setup menu or shrinking controls. Checks/uncertainties: Resolve actual conditional parents and aliases for printer, CNC, laser, plotter, lathe, hybrid and unknown profiles. Check that displayed preflight labels match their pushes, and that preflight-center remains the fallback where authored. | Verify tool-or-spindle, extruder-or-bed, extruder-only and printer-only predicates against the actual selected root, including the compact ID shifts. Preserve Reference, Move axes and Work origin even when optional groups disappear. | Compare full visible routes and hit geometry on 800 and 640 before accepting a grid. Ensure the wrapping content has measured nonshrinking row height under its vertical viewport, and keep round and micro single-column labels readable. | Use touch, wheel, arrows, encoder, joystick and two buttons through the last offscreen entry, return and resize; confirm no motion, homing, heating or other machine command on menu activation. | Only one resolved preparation route and a partial list are visible. The supplied excerpts do not prove simultaneous duplicate Preparation links, complete filtered ordering, or actual viewport focus behavior.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/prepare.yaml 12 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/prepare.yaml 14 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/prepare.yaml 14 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/prepare.yaml 7 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #prepare-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#prepare-0-6). Historic evidence; reconcile actual current revision before acting.

Give the preparation choices the space: Now fully in view — Temperature Make choosing the next preparation operation the dominant task. Reduce oversized selector surrounds so more destinations are readable before scrolling, especially the clipped Temperature row on round displays. Equalize peer action heights and let portrait actions expand into the unused space above Back and Stop. Keep the existing horizontal bar rails, compact Universal Small layouts and fixed exits. On Universal Large, compact the status rail and pair Progress (%) with its value horizontally while preserving job filename space. The proposed dimensions need rendering checks for conditional selectors, long labels, focus reveal, unpictured compact roots and the largest displays. Request companion frames to verify rail consistency across destinations and a Universal Large size-policy check against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #prepare-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#prepare-0-1). Historic evidence; reconcile actual current revision before acting.

Give the preparation choices the space: Now fully in view — Temperature, Filament Make choosing the next preparation operation the dominant task. Reduce oversized selector surrounds so more destinations are readable before scrolling, especially the clipped Temperature row on round displays. Equalize peer action heights and let portrait actions expand into the unused space above Back and Stop. Keep the existing horizontal bar rails, compact Universal Small layouts and fixed exits. On Universal Large, compact the status rail and pair Progress (%) with its value horizontally while preserving job filename space. The proposed dimensions need rendering checks for conditional selectors, long labels, focus reveal, unpictured compact roots and the largest displays. Request companion frames to verify rail consistency across destinations and a Universal Large size-policy check against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../docs/research/screen-reviews/universal/prepare.md). Historic evidence; reconcile actual current revision before acting.

# Prepare Source is `examples/interface-sets/universal/prepare.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `52907d9a9a808120423b26e4cd5d3ea057ba1d5fab9d71f5eff435569c236381`). Guided preparation and Reference axes fit. Move axes starts at the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `9cefd7c0761207e86343940056db9bbed58ae46d39a47f94d898ca23fbe7e7cd`. The guiding card and first two setup links fit. Historical desktop Universal browser replay JPEG SHA-256 `6c06ca42db1df622e9033e322c2befded7cb5f9edcf089cfacb949518a0c871a`. Guided preparation and seven machine setup destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
