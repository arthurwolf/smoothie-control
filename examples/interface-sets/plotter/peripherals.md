# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `plotter-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `58814ed91b59eb3876e907ba62b96aad5966aa2010ee17544e4131b9d2356b71` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Root kind: `container`.
- Component/node kinds in current source: `button` (63), `navigate` (56), `container` (51), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Installed peripherals`, `Precision output controls`, `Heated bed`, `Cooling fan`, `Spindle`, `Spindles`, `Probe`, `Pen / media`, `Back`, `Stop`, `Peripherals`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/output-editors.yaml`, `shared/machine-v1/outputs/without-extruder/heater-presets.yaml`, `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/spindle.yaml`, `spindles.yaml`, `shared/machine-v1/common/probe.yaml`, `pen.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1905/−432).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+96/−248).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+352/−52).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+80/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+26/−20).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 228. The plotter Installed peripherals page differs materially from the printer-family one: it has no Hotend link and includes Pen/media. At 800×480 two paired rows are followed by oversized standalone Probe and Pen/media strips. The 360 list fits six destinations. At 256×144 Precision output contr… is visibly truncated, and the bar's 3+2+1 layout gives the last link an entire row. Correct the name and layout without importing extruder controls. Proposal 1: panel · revise | n6 / n8 / n9 / n10 / spindles_link / n12 / n14 | Set measured child minimum widths that include actual icons, gutters and gaps, or use explicit peer row stacks. Prefer three balanced pairs at 800 and a measured compact grid at 256 with Output editors and the full accessible name. Use three bar columns only if every caption fits; otherwise pairs. Keep Probe and Pen/media as independent links. Preserve each original guard and route without broadening spindle eligibility. | A wrapping panel's basis-zero root and inner shrink behavior do not guarantee a desired grid, especially inside a vertical viewport. The plural route is count-only while the singular spindle also depends on profile support. Proposal 2: scroll_area · accept | Installed peripherals | Use a single vertical body viewport around the non-scrolling panel for genuine overflow, with a clear affordance and stable exits. Keep the compact Peripherals title where the longer heading reduces usable chord space. | Preserves readable device links and physical access without introducing pages. Checks/uncertainties: Check all combinations of bed, fan and probe flags, zero/one/multiple spindles and the profile-false/multiple-record conflict. Verify no exposed Hotend or phantom empty state when n6 and n14 remain. | Confirm n8 uses outputs/without-extruder/heater-presets.yaml with heater:bed, n9 opens fan, n10 uses shared spindle.yaml rather than spindle-alt, plural opens local spindles.yaml and n14 opens pen.yaml. | Test long translated labels, paired hit rectangles and focus order at 144p and the 640 bar. Use swipe, wheel and physical traversal to the last visible link, return and resize after filtering. | Retain fixed shell navigation and no machine request on any menu activation. | The pictured fully populated profile does not establish sparse-grid behavior or plural-route validity. No live color property supports a color_picker; fixed menu items or navigation_rail would not preserve dynamic availability and the existing links.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/peripherals.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/peripherals.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/peripherals.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #peripherals-3-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#peripherals-3-4). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Spindle · 81 × 56 → 166 × 54 px The immediate task is choosing an installed device while keeping Back and Stop accessible. Precision output controls is repeatedly clipped, especially on square displays and short landscape bars. Give it a larger share of its row, keep its icon inline and use smaller lettering where necessary. On narrow portrait displays, turn paired rows into full-width lists so device names remain distinguishable and the enormous gaps between rows disappear. Match button height limits to their rows on larger panels. Compact the Universal Large status column with inline State and Progress readouts while retaining the job filename and independent scrolling. Leave the readable round lists unchanged. The portrait title lacks a symbol, which needs a structural change. Verify conditional Spindles visibility, populated device coverage, focus reveal, rail continuity between destinations and unpictured sizes after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. These presentation changes cannot enforce that policy or establish runtime behavior.

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../docs/research/screen-reviews/plotter/peripherals.md). Historic evidence; reconcile actual current revision before acting.

# Installed peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `f9084b863de0bc203a86d1dc87c63ddc3998df8f471fda1ec7ef9ead06b7df13`). The heading truncates. Precision output controls, Hotend and Heated bed fit. The next link meets the historical scroll marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `97cffe59c55c8cdde6d6696a3bd2f1c5c14ef9560a4d981726bc84e7b2df4a5f` for plotter. Seven links fit, including Pen / media, with Back and Stop visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `585293da0d3464bcae63ceff49382a95c3b3a5eb99d4d06299d814a3f89451a8` for plotter. Four peripheral links fit. Spindle reaches the scroll edge above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
