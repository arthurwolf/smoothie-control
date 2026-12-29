# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `universal-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d6abd6f434c807396a9add950dc90d3136dc57ad4561db0652119cd03681d368` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Root kind: `container`.
- Component/node kinds in current source: `button` (84), `navigate` (77), `container` (56), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Installed peripherals`, `Precision output controls`, `Hotend`, `Heated bed`, `Cooling fan`, `Spindle`, `Spindles`, `Probe`, `Laser controls`, `Pen / media`, `Turning setup`, `Back`, `Stop`, `Peripherals`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/output-editors.yaml`, `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/spindle-alt.yaml`, `spindles.yaml`, `shared/machine-v1/common/probe.yaml`, `laser-setup.yaml`, `pen.yaml`, `turning.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+930/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2810/−540).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+123/−326).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+394/−146).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+162/−135).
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

Catalogue case 495. At 800×480 nine destinations appear in 3+2+3+1 groups with an exaggerated last Turning setup row and smaller Precision output controls text. The 640×172 bar has the same imbalance but fits all nine. The 360 list and 256×144 grid legitimately show lower items beyond their viewport. Hotend and Heated bed use the same symbol. The historical color_picker and toggle_button substitutions for peripherals/switches lack RGB or binary-control bindings here: these are links, not output commands. Proposal 1: panel · revise | n6–n15 / spindles_link | Use measured row widths or explicit row stacks to test 3×3 at 800 and 640, retaining compact Precision outputs wording with a full accessible name where required. Preserve ordered eligibility, singular and plural spindle predicates, and all existing heater arguments. Verify destination resolution for multiple fans/heaters before changing any routing; do not silently pick another device. Audit a sole editor route for safe entry bypass only after confirming its content and history. | Three equal columns are a useful trial but not guaranteed by panel wrap plus grow. The heater and fan links do not include device indices; the plural spindle case is the only explicit multiplicity routing supplied. A missing list cannot automatically imply a safe default device. Proposal 2: badge · revise | spindles_link | Only trial a small neutral badge on sufficiently wide plural rows where an actual count helps. Bind its value to text(len(machine.devices.spindle)), gated by the exact >1 branch. Prefer a single button caption incorporating the count via bindings.text if that keeps the full hit and accessible name together. Keep the existing spindles.yaml push. | A badge adds width and another passive surface to an already crowded bar. Its value is bindable text, but it cannot by itself provide a dynamically named adjacent button, and the plural label already signals selection. Proposal 3: scroll_area · accept | Installed peripherals | Wrap the filtered actions in one vertical fill viewport with an overflow cue; keep panel wrapping non-scrolling and retain fixed navigation outside. Preserve logical focus by route as profile flags change. | Makes Pen/media and Turning setup reachable without squeezing all round targets or adding pages. Checks/uncertainties: Check zero, one, several and maximum device lists independently of flags, including bed-only, extruder-only, multiple fans and spindle count changes while focused. Verify the appropriate destination and no output request. | Measure actual 256 and circle scrolling through Pen / media and Turning setup via touch, wheel, arrows, rotary, joystick and two buttons; preserve offset, selection and Back after resize. | Check long translations, distinct verified hotend/bed assets, accessible names, physical key gutters and stable rail. Compare 800 and bar full-grid outcomes against the current layout. | The multi-heater/fan default-target policy, dynamic accessible name handling and singular fallback when no spindle list exists are not shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/peripherals.yaml 8 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/peripherals.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/peripherals.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/peripherals.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-random-check.html #s15
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s15). Historic evidence; reconcile actual current revision before acting.

Installed peripherals: Identical · 0 pixels changed (0.00%) Spindle still spans the full width between paired controls.

### Historical comparison or proposal — astra-screen-design.html #peripherals-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#peripherals-0-6). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Now fully in view — Hotend, Heated bed, Cooling fan, Spindle The immediate task is choosing an installed device while keeping Back and Stop accessible. Precision output controls is repeatedly clipped, especially on square displays and short landscape bars. Give it a larger share of its row, keep its icon inline and use smaller lettering where necessary. On narrow portrait displays, turn paired rows into full-width lists so device names remain distinguishable and the enormous gaps between rows disappear. Match button height limits to their rows on larger panels. Compact the Universal Large status column with inline State and Progress readouts while retaining the job filename and independent scrolling. Leave the readable round lists unchanged. The portrait title lacks a symbol, which needs a structural change. Verify conditional Spindles visibility, populated device coverage, focus reveal, rail continuity between destinations and unpictured sizes after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. These presentation changes cannot enforce that policy or establish runtime behavior.

### Historical comparison or proposal — astra-screen-design.html #peripherals-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#peripherals-0-4). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Turning setup · 81 × 56 → 166 × 52 px The immediate task is choosing an installed device while keeping Back and Stop accessible. Precision output controls is repeatedly clipped, especially on square displays and short landscape bars. Give it a larger share of its row, keep its icon inline and use smaller lettering where necessary. On narrow portrait displays, turn paired rows into full-width lists so device names remain distinguishable and the enormous gaps between rows disappear. Match button height limits to their rows on larger panels. Compact the Universal Large status column with inline State and Progress readouts while retaining the job filename and independent scrolling. Leave the readable round lists unchanged. The portrait title lacks a symbol, which needs a structural change. Verify conditional Spindles visibility, populated device coverage, focus reveal, rail continuity between destinations and unpictured sizes after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. These presentation changes cannot enforce that policy or establish runtime behavior.

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../docs/research/screen-reviews/universal/peripherals.md). Historic evidence; reconcile actual current revision before acting.

# Peripherals Source is `examples/interface-sets/universal/peripherals.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `b204337f68f610f170a1a015e5b4eb336ba5488b6c203a0bb29398c88e6b4521`). Precision output controls, Hotend and Heated bed fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `f6382b9a9ddcfb98beaec8d40c0bbb931b01f2cbcfee7dbec0af837a2657f515`. Four destinations fit. Spindle starts at the scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `172cf705290919dff8e16fbd77803edd8d5260943dbb67e93bfbe99e7b3da9aa`. All eight peripheral destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
