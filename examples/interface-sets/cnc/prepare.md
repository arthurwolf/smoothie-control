# Prepare machine — screen design history

**Source:** [prepare.yaml](prepare.yaml) · ID `cnc-prepare` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d8154527fd7a6451406015746694b5cf4ce85c18b428722459bcff1eba54d966` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu before a job (homing, movement, temperature, filament, calibration, origin, tool).

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `navigate` (64), `container` (40), `text` (16), `back` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Prepare machine`, `Machine type not detected`, `Detect machine`, `Preparation`, `Reference`, `Move axes`, `Temperature`, `Work origin`, `Tool selection`, `Back`, `Stop`, `Prepare`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine

Outgoing authored navigation targets (sample): `discovery.yaml`, `milling-preflight.yaml`, `shared/machine-v1/common/homing.yaml`, `motion.yaml`, `shared/machine-v1/common/temperature.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1846/−293).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+92/−254).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+59/−47).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+91/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+305/−9).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-08 · Agent report (not independent verification), Claude db15e56c-f080-4dbf-b423-ad20b0bc8b21 item d5e4c4b1-fe64-45db-af15-ef54571b28df: `cnc/prepare.yaml` also has a "Guided preparation" button leading to this page, but I found no screen that links to `prepare.yaml` itself, so that route appears to be dead.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/interface-sets/cnc/prepare.yaml:1557: target: "shared/machine-v1/common/temperature.yaml"
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control/examples/interface-sets; grep -n -A3 'target: "shared/machine-v1/common/temperature.yaml"' cnc/prepare.yaml | grep -A3 "n11" | head -3; awk '/id: "n11"/{f=1} f&&NR<400' cnc/prepare.yaml | sed -n 1,4p | cut -c1-200; for p in fans heaters switches; do echo "== $p"; grep -ln "target: \"$p.yaml\"" cnc/*.yaml | head -3; done; grep -n -B2 -A12 'target: "fans.yaml"' cnc/peripherals.yaml | grep -n "visible_when\|text:\|enabled_when" -A1 | head -12 | cut -c1-200; grep -n "empty\|No fans\|none" cnc/fans.yaml | head -5 | cut -c1-160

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

Catalogue case 93. At 800×480 five full-width rows fit but Tool selection is initially below the fold. At 360, 256×144 and 640×172 four complete entries appear before a partial Work origin row. That is plausible continuous overflow, though the wide layouts waste width. Preparation repeats the page concept and actually opens Milling preparation. The six entries are navigation, with Temperature conditional; the historical CNC preparation multiselect and dropdown proposals would incorrectly merge tasks or obscure independent destinations. Proposal 1: panel · revise | Preparation through Tool selection | Use Milling preparation or measured Milling prep for n7/n6. Trial a plain stretching grid with two measured peer widths including gap and insets, maintaining source order, equal height and usable minima. Put the grid at natural height inside the one vertical scroll owner when necessary, or use explicit row stacks. Refit pinned peers only after checking the longest caption and device fonts. Preserve Temperature's extruder OR heated_bed condition. | The arrival title is Milling preparation, not Milling preflight. A wrapping row panel with overflow:scroll would scroll horizontally, and defaults can clip or squeeze a multiline grid. Proposal 2: scroll_area · accept | Prepare machine destination body | Use one vertical fill viewport with accessible label and visible overflow affordance around the destination body, replacing any existing same-axis scroller. Keep 360 and 256 in a readable single column where necessary; preserve fixed exits and reveal the complete focused row. | Makes Tool selection discoverable without reducing touch heights or paging. Proposal 3: alert · revise | prepare-machine-unknown; prepare-detect | Use a nonclosable warning alert with short text and action_text: Detect machine for a verified profile failure where it fits. For initial loading or unknown use a compact ordinary state and the distinct detection button if preferable. Retain the original not-ready visibility and events.action or activate push to discovery.yaml; no transport copy or automatic reads. | The small alert expansion places its action below the message and offers no separate sized action slot. Treating every non-ready profile as a warning could hide the first useful preparation route. Checks/uncertainties: Check five/six ready routes, non-ready detection and transitions with and without Temperature. Confirm actual homing, motion, shared temperature, work-offset and tools routes plus local milling-preflight.yaml; no request from menu navigation. | Compare 800×480 and 640×172 two-column layouts with the current list. At 360 and 256 prioritize complete names and use the existing continuous list where needed. Check edge gaps, key badges, translated labels and right rail. | Use touch, wheel, encoder, joystick, arrows and buttons to select the last item and return. Check scroll restoration and focus after detection disappears or the panel resizes. | Only the ready, Temperature-visible CNC fixture is shown. Actual overflow ownership and whether profile detection changes other destinations are not available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/prepare.yaml 5 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/prepare.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/prepare.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/prepare.yaml 3 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../docs/research/screen-reviews/cnc/prepare.md). Historic evidence; reconcile actual current revision before acting.

# CNC Prepare Reviewed the historical initial browser previews in the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [capture matrix](browser-capture-matrix.md). Round truncates Prepare machine and the historical marker covers part of Move axes. Compact shows the guided preparation card and the first direct links. Landscape exposes the remaining routes. See the [shared findings](../shared-causes.md). Current renders, alternate themes, editors, and physical behavior remain open where applicable.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
