# Prepare machine — screen design history

**Source:** [prepare.yaml](prepare.yaml) · ID `laser-prepare` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d522f6540bf2072d8e770138c084ce0cb880ce623cbe97f9c19529aa932e92b2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu before a job (homing, movement, temperature, filament, calibration, origin, tool).

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `navigate` (64), `container` (40), `text` (16), `back` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Prepare machine`, `Machine type not detected`, `Detect machine`, `Preparation`, `Reference`, `Move axes`, `Temperature`, `Work origin`, `Tool selection`, `Back`, `Stop`, `Prepare`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine

Outgoing authored navigation targets (sample): `discovery.yaml`, `laser-preflight.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/common/motion.yaml`, `shared/machine-v1/common/temperature.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1846/−293).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+100/−262).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+59/−47).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+91/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+305/−9).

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

Catalogue case 134. The 800×480 Prepare machine view shows five large full-width links and a continuation cue; Tool selection is below the initial viewport despite ample width. The 360 circle exposes four full links and the next row boundary. Both 256×144 and 640×172 reach Temperature before further scrolling. Preparation immediately beneath Prepare machine is ambiguous; its actual destination is Laser preparation. Only Temperature is gated by the extruder/bed profile in the supplied task links. Detect machine belongs to the non-ready branch. Proposal 1: panel · accept | Preparation through Tool selection | Use a plain wrapping row panel with two equal-growth columns on 800×480 and 640×172, three rows for six visible actions, and content-based reflow when Temperature is absent. Keep the source order, profile gates, gaps and edge inset. Use single-column round; try two columns on micro only after label/hit measurement. Keep the short-bar side rails unchanged. | Exposes origin and tools earlier without making operators scroll through full-width strips. Proposal 2: scroll_area · accept | Preparation task list | Use one labeled vertical viewport for overflow between header and fixed exits; show a clear cue only when needed. Preserve full minimum row size and focus restoration. | Allows reliable access to Tool selection on round and 144p rather than paging or cutting buttons. Proposal 3: alert · revise | prepare-machine-unknown / prepare-detect | Use a nonclosable titleless alert with the supported loading/error/unknown message and events.action→push discovery.yaml only where measured fit and focus are good. Otherwise retain a short wrapping reason with the existing separate Detect machine button. Preserve the original non-ready visibility, no automatic discovery and the ordinary task links. | The alert's action expands below the message with no guaranteed comfortable full-width hit. Its action_text limit is 16 characters. The 144px layout may lose most of its task area to the alert. Proposal 4: heading · revise | Prepare machine / n7 | Use Laser preparation for the first link where it fits, matching the rendered destination and its icon. Keep the current Prepare machine title or a measured centered heading with a fitting level; retain compact Prepare and the rotated bar title where applicable. Match nodes by resolved action and stable variant identity. | Laser preflight is a filename-derived term, not the shown destination title. heading has predefined h1–h4 levels rather than a general compact-title prop. Checks/uncertainties: Check non-ready detection transitions and the five- versus six-task ready layouts, including no heaters, hybrid roles and no reported tools. Do not invent filament or calibration routes. | Verify all destinations and parameters, especially laser-preflight.yaml, Reference→homing, Move axes→motion, Temperature, Work origin→work-offset and tools. These are pushes, not machine commands. | Compare two-column 800 and bar counts, micro target sizes and round chords, long captions, pinned type and icon groups, theme boundaries and physical key gutters. | Test swipe, mouse wheel and all supported physical navigation through Tool selection, Back to More controls, resizing and profile changes without stale focus. | Only the ready fixture is shown. The actual populated tool list and the suitability of a two-column 256px layout remain unverified. A collapsible accordion or wizard would add unnecessary navigation and imply an order not present in the tasks.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/prepare.yaml 5 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/prepare.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/prepare.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/prepare.yaml 3 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../docs/research/screen-reviews/laser/prepare.md). Historic evidence; reconcile actual current revision before acting.

# Prepare Source is `examples/interface-sets/laser/prepare.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `098dfc6a5177bd7d160c2e33f8ba59d8b38dc923a63a4f50a687b5949205844c`). The historical title truncates. Guided preparation, Reference axes and Move axes fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `44257f55f7cde485e6dda4d7bab53dcdf814aa371b4514b97f7e2e924e0a97a5` for laser. The initial viewport is byte-identical to the frame documented in the [universal-small prepare review](../universal-small/prepare.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `739484263f252a013933a14575a4b8c5d7ba06535535fd95c093e979aa3ca080` for laser. The initial viewport is byte-identical to the frame documented in the [plotter prepare review](../plotter/prepare.md). Interaction is tracked separately.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R14 astra-133-4: isolated comparison
Rename only the existing link to its actual arrival title, retaining its action and icon. 3/3 matching static pairs. Laser preparation fits on one line and still has the same icon. Existing footer Home/Stop overlap remains; lower choices require scroll. Laser preparation fits the first row. Existing partially hidden fourth row and scroll cue are unchanged. Laser preparation matches the destination label and fits without moving any visible control. No production change or workflow approval. Baseline `d522f6540bf2072d8e770138c084ce0cb880ce623cbe97f9c19529aa932e92b2`; draft `bf445db8f5447180871fa65b3db234d7c7367f094cdc085c1df6f8f24514381a`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r14-astra-133-4).
