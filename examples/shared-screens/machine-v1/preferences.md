# Interface preferences — screen design history

**Source:** [preferences.yaml](preferences.yaml) · ID `machine-v1-preferences` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b860b5537cdf86c0a71e0670cdf8032f040c2fa96d29f0c7377f1d2e3546d0ae` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Interface preferences such as the jog step and a feedback tone test.

- Root kind: `container`.
- Component/node kinds in current source: `button` (64), `container` (44), `text` (26), `set_state` (23), `back` (8), `navigate` (8), `play_sound` (8), `icon` (6), `fieldset` (3), `segmented_control` (3).
- Current visible labels from authored roots (sample, not a render): `Interface preferences`, `concat(text(session.jog_step ?? 0.1), " mm")`, `Exact preset (mm)`, `0.01`, `0.1`, `10`, `Test feedback tone`, `Back`, `Stop`, `Preferences`, `text(session.jog_step ?? "No reading")`, `Applies to Exact · X, Y, Z`, `0.01 mm`, `0.01 mm, current`, `0.1 mm`, `0.1 mm, current`.
- Addressable binding references (sample): `concat(text(session.jog_step ?? 0.1), " mm")`, `exact_choice`, `text(session.jog_step ?? 0.1)`, `text(session.jog_step ?? "No reading")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 45, "shape": "round", "min_width": 160}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 47}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Exact preset] Interface preferences
- CNC: CNC operating modes > [Settings] Settings and information > [Interface preferences] Interface preferences
- Laser: Laser workflow > [Move] Manual movement > [Exact preset] Interface preferences

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (15, not a reachability claim): [motion.md](../../interface-sets/cnc/motion.md), [settings.md](../../interface-sets/cnc/settings.md), [settings.md](../../interface-sets/laser/settings.md), [motion.md](../../interface-sets/lathe/motion.md), [settings.md](../../interface-sets/lathe/settings.md), [configuration.md](../../interface-sets/marlin/configuration.md), [settings.md](../../interface-sets/marlin/settings.md), [settings.md](../../interface-sets/plotter/settings.md), [settings.md](../../interface-sets/printer/settings.md), [settings.md](../../interface-sets/prusa/settings.md), [settings.md](../../interface-sets/smoothie-glcd/settings.md), [motion.md](../../interface-sets/universal/motion.md), [settings.md](../../interface-sets/universal/settings.md), [motion-alt.md](common/motion-alt.md), [motion.md](common/motion.md).

Shared body for 9 explicit aliases: [cnc/preferences.yaml](../../interface-sets/cnc/preferences.md), [laser/preferences.yaml](../../interface-sets/laser/preferences.md), [lathe/preferences.yaml](../../interface-sets/lathe/preferences.md), [marlin/preferences.yaml](../../interface-sets/marlin/preferences.md), [plotter/preferences.yaml](../../interface-sets/plotter/preferences.md), [printer/preferences.yaml](../../interface-sets/printer/preferences.md), [prusa/preferences.yaml](../../interface-sets/prusa/preferences.md), [smoothie-glcd/preferences.yaml](../../interface-sets/smoothie-glcd/preferences.md), [universal/preferences.yaml](../../interface-sets/universal/preferences.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2641/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+26/−111).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+78/−72).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+7/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+926/−156).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 92. The existing 800×480 fieldset and 360 circle already show 0.1 mm above a controlled four-option segmented control. Both leave spare space below Test feedback tone. At 256×144 and 640×172 the separate compact buttons make the selection conspicuous but the readout and scope are scattered, and the bar uses small text. This is a discrete session preset for later exact movement, not a live jog increment editor. A radio list, dropdown, slider or stepper would make four immediately visible logarithmically spaced choices less efficient. Proposal 1: segmented_control · revise | preset_distance; n11–n18 in compact roots | Keep the existing literal keys, bind:exact_choice and allowlisted numeric change mapping. Use the consumer's verified effective default 0.1 where applicable; for genuinely unset or custom values use an explicit nonmatching controlled key, not an empty string, and display the actual state. Compare small 32 px and medium 44 px compact controls before replacing existing buttons. Make selected versus focus contrast a scoped theme/part issue, not an unsupported node field. | An empty segmented_control value highlights the first item. Its highlight and border are generated parts, not author-level props, and its nonshrinking cells size to content. Compact buttons cannot be replaced without checking available height and key gutters. Proposal 2: label · revise | n8 | Keep the centered numeric text where already correct. Apply a measured metric role on roomy roots and a readable smaller role on compact ones, always showing mm with the effective value. Use a fixed Exact preset legend and a separate bound short scope label derived from eligible XYZ mappings, without advertising rotary use. Do not add general instructions. | label has no direct centering prop, while fieldset.legend is fixed. Naming XYZ unconditionally can misrepresent a machine with only X/Z. Proposal 3: stack · accept | exact_preset and n20 | Group the fieldset and tone button in a stretch-aligned column with a measured gap; center the group in the available 800 and round body. Give the preset area priority over tone height. Compact roots should use the recovered readout space for usable controls; keep exits fixed. | Reduces empty space without turning a secondary test into the main action. Checks/uncertainties: Exercise all four values 0.01, 0.1, 1 and 10 by touch, keyboard, encoder, joystick and buttons. Verify selected indication is distinct from focus and only the numeric session.jog_step changes. | Check null/default, out-of-set and two-axis profiles; changing the preset must not change fixed step pairs or seed a different axis's existing draft. Verify the XYZ-only consumer and original Back behavior from Motion and Settings. | Inspect round chord clearance, 144p layout, bar rail and long translations. Verify the separate tone test remains play_sound 600 Hz for 70 ms once per activation and no motion request. | The effective default for every caller, native selected-state contrast and compact segmented fit are not established by these images.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/preferences.yaml: 3.49-inch bar, landscape cnc/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/preferences.yaml: 3.49-inch bar, landscape laser/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/preferences.yaml: 3.49-inch bar, landscape lathe/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/preferences.yaml: 3.49-inch bar, landscape marlin/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/preferences.yaml: 3.49-inch bar, landscape plotter/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/preferences.yaml: 3.49-inch bar, landscape printer/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/preferences.yaml: 3.49-inch bar, landscape prusa/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/preferences.yaml: 3.49-inch bar, landscape smoothie-glcd/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/preferences.yaml: 3.49-inch bar, landscape universal/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/preferences.yaml: 2.41-inch cnc/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/preferences.yaml: 2.41-inch laser/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/preferences.yaml: 2.41-inch lathe/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/preferences.yaml: 2.41-inch marlin/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/preferences.yaml: 2.41-inch plotter/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/preferences.yaml: 2.41-inch printer/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/preferences.yaml: 2.41-inch prusa/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/preferences.yaml: 2.41-inch smoothie-glcd/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/preferences.yaml: 2.41-inch universal/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/preferences.yaml: 1.85-inch round cnc/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/preferences.yaml: 1.85-inch round laser/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/preferences.yaml: 1.85-inch round lathe/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/preferences.yaml: 1.85-inch round marlin/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/preferences.yaml: 1.85-inch round plotter/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/preferences.yaml: 1.85-inch round printer/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/preferences.yaml: 1.85-inch round prusa/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/preferences.yaml: 1.85-inch round smoothie-glcd/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/preferences.yaml: 1.85-inch round universal/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/preferences.yaml: 3.49-inch bar, portrait cnc/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/preferences.yaml: 3.49-inch bar, portrait laser/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/preferences.yaml: 3.49-inch bar, portrait lathe/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/preferences.yaml: 3.49-inch bar, portrait marlin/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/preferences.yaml: 3.49-inch bar, portrait plotter/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/preferences.yaml: 3.49-inch bar, portrait printer/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/preferences.yaml: 3.49-inch bar, portrait prusa/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/preferences.yaml: 3.49-inch bar, portrait smoothie-glcd/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/preferences.yaml: 3.49-inch bar, portrait universal/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-24
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-24). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/preferences.yaml: Interface preferences: Interface preferences opens with jog-step choices and shows the selected step in millimetres. Session transcript line 68017. Interface preferences puts the jog-step choices first and shows the selected step in millimetres. Before route examples/interface-sets/universal/preferences.yaml · source SHA-256 718aca23d5a119e614eda7a53d2f18411746f0ce22f4c7d1fbf83afe3808f29c After route examples/interface-sets/universal/preferences.yaml · source SHA-256 cb3f77f27e39225a2c6c5dece8f7bd00b627cc14b2d97b6f2437f10e2df688fd Selected rendered-source diff

### Historical comparison or proposal — panel-design-study.html #s26
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s26). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/preferences.yaml: Interface preferences: The current step has more weight. The four presets grow into the available height and a speaker identifies the separate sound test.

### Historical comparison or proposal — astra-screen-design.html #preferences-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#preferences-0-2). Historic evidence; reconcile actual current revision before acting.

Give the jog presets the space the tone test gets: 1 · 71 × 28 → 110 × 40 px The immediate decision is which jog increment to use. Give the four presets equal, larger touch targets, emphasize the current value and keep the tone test secondary. On round displays, use two balanced rows instead of three presets above a solitary 10. On the narrow portrait bar, enlarge the existing wrapped controls. On the shortest landscape screen, reclaim readout padding for the presets. Preserve the dedicated landscape rail, normal shared square layout, scrolling and Back/Stop. Center the short machine state in both large sidebar variants. Unpictured compact, round and large fallback roots need render verification, particularly wrapping, physical hints and round-edge clearance. Check rail continuity with companion destinations, live value refresh and valid preset limits separately. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400.

### Historical comparison or proposal — astra-screen-design.html #preferences-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#preferences-0-4). Historic evidence; reconcile actual current revision before acting.

Give the jog presets the space the tone test gets: 10 · 59 × 18 → 59 × 26 px The immediate decision is which jog increment to use. Give the four presets equal, larger touch targets, emphasize the current value and keep the tone test secondary. On round displays, use two balanced rows instead of three presets above a solitary 10. On the narrow portrait bar, enlarge the existing wrapped controls. On the shortest landscape screen, reclaim readout padding for the presets. Preserve the dedicated landscape rail, normal shared square layout, scrolling and Back/Stop. Center the short machine state in both large sidebar variants. Unpictured compact, round and large fallback roots need render verification, particularly wrapping, physical hints and round-edge clearance. Check rail continuity with companion destinations, live value refresh and valid preset limits separately. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400.

### Historical comparison or proposal — astra-screen-design.html #preferences-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#preferences-0-3). Historic evidence; reconcile actual current revision before acting.

Give the jog presets the space the tone test gets: 10 · 80 × 28 → 80 × 58 px The immediate decision is which jog increment to use. Give the four presets equal, larger touch targets, emphasize the current value and keep the tone test secondary. On round displays, use two balanced rows instead of three presets above a solitary 10. On the narrow portrait bar, enlarge the existing wrapped controls. On the shortest landscape screen, reclaim readout padding for the presets. Preserve the dedicated landscape rail, normal shared square layout, scrolling and Back/Stop. Center the short machine state in both large sidebar variants. Unpictured compact, round and large fallback roots need render verification, particularly wrapping, physical hints and round-edge clearance. Check rail continuity with companion destinations, live value refresh and valid preset limits separately. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400.

### Historical comparison or proposal — screen-layout-trials.html #saved41
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved41). Historic evidence; reconcile actual current revision before acting.

Interface preferences: Make the current jog step caption and numeric choices easier to compare. Keep the tone action separate.

### Historical comparison or proposal — screen-layout-trials.html #saved41
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved41). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/preferences.yaml: Interface preferences: Make the current jog step caption and numeric choices easier to compare. Keep the tone action separate.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/cnc/preferences.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/preferences.yaml: # CNC Preferences Reviewed the historical initial browser previews in the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [capture matrix](browser-capture-matrix.md). Compact jog defaults wrap the mm suffix inside several small buttons. Round truncates the title and the historical marker meets the presets. The landscape view retains the current jog step and tone action. This is a separate consumer from the repaired axis jog preset group. See the [shared findings](../shared-causes.md). Current renders, alternate themes, editors, and physical behavior remain open where applicable. The [shared numeric preset repair](../host/numeric-preset-fit.md) records the current implementation and verification evidence. ## Native rectangular and long-bar initial states Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings. | Viewport | Observation | PNG SHA-256 | | --- | --- | --- | | 600×450 | All four jog presets, selected value and feedback button fit. | `32962cafb3dce770fc2b1ba30331ed37924cfb8682341752354d8f00e96745c2` | | 800×480 | All four jog presets, selected value and feedback button fit. | `e4371933da47660f076d293f024174b3efb4fadb62a9327dd40ad88dab1bc911` | | 640×172 | The introductory copy fills the initial viewport. Presets are below the scroll indicator. | `07f51e6f4daf534674b4345a06d57433ed003a2b1126aff0cd1e48f1a65bfc32` | | 172×640 | The heading ellipsizes. Presets use two rows and the selected step and feedback button fit. | `04ddcabb7315fb73297aa6e49442d28107535dd4f8f5e77c0538dcd5d8f7655b` | A keyboard replay at 640×172 revealed the complete focused control. At 360×160 the bottom of the outline still clips. See the [short landscape boundary replay](../inventory/geometry-boundaries.md#focus-at-the-short-landscape-boundary) for the neighboring sizes. ## Current compact and round access to jog preferences Improve the layout. The current native Linux renderer, with Blueprint Dark and the catalogue-matched source (`0dce38ed92561a72e785e558f0b9d84e178ab6ae95acdb8ab9bf3e0861513eff`), places two paragraphs ahead of the four jog choices. At 256×144 and round 360×360, the first view clips the entire row of numeric labels at the scroll edge. Back and Stop remain visible in both. On the round layout, Arrow Down and Arrow Right reveal the four one-line choices, confirming that the numeric-label repair still works when the row is visible. The selected jog step readback remains below that view. Bring the current jog setting and its four choices ahead of host-configuration guidance. Keep the unit, session scope, accessible names and existing tone action. Verify the shared authoring change in its eleven consumers, including the selected value after changing the preset, continuous scrolling to the tone action and Back from the normal entry route. The shared generator now puts the default jog step and four choices first, followed by the selected step in millimetres. Session scope, host settings guidance and tone are in the same scrolling body. The eleven regenerated routes retain their metadata, variant counts and exact action sequences. The native CNC pilot showed all four choices and the selected 0.1 mm value in the initial view at 256×144 and round 360×360. The current CNC source digest is `49ea4058a389e3edd98edfb7f82be0a214a0ab1041c391f5f46cc757741837e2`. Initial native frame digests are `2e4f76ac8823fce922c9838fef6766b890e88c1eedae3937c0c384420686d356` and `4463be78dfa059ab662027bc3281246a8997df9dc3e153af678921b4759f9c9d` respectively. Cross-family interaction replay, pack qualification and browser catalogue refresh remain open. The shared-engine encoder replay passed 360 checks across five viewports. It exercised Settings in all eleven interfaces and the additional Marlin Configuration entry. Each journey selected all four presets and checked the exact value readback, scrolled to the tone action and checked the single 600 Hz, 70 ms sound request, then confirmed that Back restored the caller and entry-link focus. No machine request was emitted. The native Blueprint Dark matrix produced 55 initial frames and nine unique images. The 256×144, 172×640, 360×360 round and 800×480 initial views show the four choices and current value. At 640×172, ten interfaces share a render that still clips the lower part of the preset row behind Back and Stop. Universal Small already shows the complete choices and current value at that size. The layout disposition remains improve for the short rectangle. Verify the compact short-rectangle variant in every consumer before refreshing the browser catalogue. The shared generator now selects compact controls on rectangular viewports 160–240 px high. The eleven new variants leave the prior roots intact. All eleven 640×172 Blueprint Dark native renders show the complete preset row and selected value and produce the same image digest, `d72315a780cd0f9ec7f181f8d583af516edffff59a9a9e7823e1a5442caa2c5e`. The 360 encoder checks passed again on the final sources. The five-target pack build passed. The verifier matched all 55 returned packs to the current authored sourc

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/laser/preferences.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/preferences.yaml: # Preferences Source is `examples/interface-sets/laser/preferences.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `afc84476226e73c5f761729818f98fba9cafcda9f54fc5757a3091c01a42705e`). The historical title truncates. Both explanations and four presets are visible. The first hint touches text and the units wrap. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `b68bf4e5d20c0aaa4305fdc1f3a159102c65dce771b3356c40c80dd2a03e6d58` for laser. The initial viewport is byte-identical to the frame documented in the [marlin preferences review](../marlin/preferences.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `aed06f2b102887d3380bbf959da818c9bc73e2710c10c9764e65e87bb6e2b450`. Historical compact jog presets wrap their units and the bottoms of the labels are clipped. The selected value remains readable. See the [shared numeric preset repair](../host/numeric-preset-fit.md).

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/lathe/preferences.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/preferences.yaml: # Preferences Source is `examples/interface-sets/lathe/preferences.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `f4ef2183ae8bf9b24dd16ec74e8f638d379d2664875ecf447a49add31ce64f1a`). The historical title truncates. Both explanations and four presets fit. The first hint touches text and units wrap. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `8455e0081ad6668a263785a9eba78bc0d21004a9a059a867831204d0a9556ccf`. Historical jog-step labels wrap and clip. See the shared numeric preset repair. Historical desktop Lathe browser replay JPEG SHA-256 `5539c6c5517b586f611bde232b4926a620943c2d2f1c69276baa98d56bfc082b`. Historical jog-step labels wrap their units even at desktop width. See the shared numeric preset repair.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/marlin/preferences.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/preferences.yaml: # Interface preferences Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e5df604559dc8f61527ae7f0e00f63a6218f9429744d74267038bee674b478bb`). The historical header truncates and mm wraps onto its own line on each preset where the first key hint competes with the number. The two explanation blocks fit. Recheck the [shared title, hint and preset repairs](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. The session-local preferences and selected 0.1 reading fit. The 0.01 mm preset wraps and its key hint crowds the text. See the [shared preset findings](../shared-causes.md). No action was invoked. JPEG SHA-256 `b68bf4e5d20c0aaa4305fdc1f3a159102c65dce771b3356c40c80dd2a03e6d58`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `ff20c353e65b5b8d3bf3fcfcdfc459e4cff558481f7618fb42076369e615d7ca` for marlin. Historical jog presets wrap and clip units, and the first key hint crowds its value. The selected-step card fits. See the [shared preset and hint findings](../shared-causes.md). No control was activated.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/plotter/preferences.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/preferences.yaml: # Interface preferences Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e122be3b4d3eee639b3905f9bc7563a2769b243ae15fe6723f2f17c86e3a715e`). The historical header truncates and mm wraps onto its own line on each preset where the first key hint competes with the number. The two explanation blocks fit. Recheck the [shared title, hint and preset repairs](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/preferences.md#historical-desktop-preferences-probe-and-output-batch). No action was invoked. JPEG SHA-256 `b68bf4e5d20c0aaa4305fdc1f3a159102c65dce771b3356c40c80dd2a03e6d58`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `67c7fbedc95b868540e286d1f243d723ad4ca41cac7c2a1e3f5726320bb7d379` for plotter. Historical jog presets wrap and clip units, and the first key hint crowds its value. The selected-step card fits. See the [shared preset and hint findings](../shared-causes.md). No control was activated.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/printer/preferences.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/preferences.yaml: # Preferences Source is `examples/interface-sets/printer/preferences.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `364b17a3938a64e4db9bd9c2ea1e744672a2899e4dbf5d0883df6bad3ab3dfc2`). Both preference explanations fit. The historical first preset hint overlaps 0.01. See the [shared hint findings](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `f81673fdd672b2e638ee8557564f9f18ee084414ae5d2d79eb29a43fdbf170bb`. The millimetre unit is in the advisory and every numeric preset fits. Historical desktop Printer browser replay JPEG SHA-256 `d631e897b2e9f773c2128fc323f216c46df2d459200edd91c5375f2489578685`. The advisory, four concise presets, selected value and feedback action fit.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/prusa/preferences.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/preferences.yaml: # Interface preferences Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e122be3b4d3eee639b3905f9bc7563a2769b243ae15fe6723f2f17c86e3a715e`). The historical header truncates and mm wraps onto its own line on each preset where the first key hint competes with the number. The two explanation blocks fit. Recheck the [shared title, hint and preset repairs](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/preferences.md#historical-desktop-preferences-probe-and-output-batch). No action was invoked. JPEG SHA-256 `b68bf4e5d20c0aaa4305fdc1f3a159102c65dce771b3356c40c80dd2a03e6d58`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `7ab8976d7ba96355dd35b1cb5004ad5e43fed697aefe439a1a79a4ad58ffedbe` for prusa. Historical jog presets wrap and clip units, and the first key hint crowds its value. The selected-step card fits. See the [shared preset and hint findings](../shared-causes.md). No control was activated.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/smoothie-glcd/preferences.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/preferences.yaml: # Interface preferences Historical round browser first frame at 360×360 with the synthetic profile (JPEG `583899acecb33c8949ba426c9e52af0cfe9c26a68d1348a622ec9ae8845badc5`). The historical header truncates and mm wraps onto its own line on each preset where the first key hint competes with the number. The two explanation blocks fit. Recheck the [shared title, hint and preset repairs](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop preferences, probe and output batch 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/preferences.md#historical-desktop-preferences-probe-and-output-batch). No action was invoked. JPEG SHA-256 `b68bf4e5d20c0aaa4305fdc1f3a159102c65dce771b3356c40c80dd2a03e6d58`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `24cefadf134753aebc8ff431396fca2183669bc99904b5f5d13f3144d1a020bd` for smoothie-glcd. Historical jog presets wrap and clip units, and the first key hint crowds its value. The selected-step card fits. See the [shared preset and hint findings](../shared-causes.md). No control was activated.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/universal/preferences.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/preferences.yaml: # Preferences Source is `examples/interface-sets/universal/preferences.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `29cb06ef1c5b66bd914aa815ea0e725eb25a2af4a1a0ec641b4b00ee20f60372`). Both explanatory cards are readable. The historical first preset key hint touches 0.01. See the [shared hint findings](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `387fcc4a49fc14fe420c7d616ddcaeae2a0e7b11ae6717a30387bdd9caa00b79`. The advisory, four concise presets and selected value fit. Historical desktop Universal browser replay JPEG SHA-256 `d631e897b2e9f773c2128fc323f216c46df2d459200edd91c5375f2489578685`. Step choices, current value and feedback action fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S17 actual operator navigation
Read-only synthetic printer, pi-touch; staged YAML SHA-256 b860b5537cdf86c0a71e0670cdf8032f040c2fa96d29f0c7377f1d2e3546d0ae. R14-S17-F4: UI preferences show 0.1 mm active with other increments and Test feedback tone. No input changed.. See docs/research/shift-notes.html#ref-R14-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S20 actual operator navigation
Read-only synthetic printer, pi-touch; staged YAML SHA-256 b860b5537cdf86c0a71e0670cdf8032f040c2fa96d29f0c7377f1d2e3546d0ae. R14-S20-F4: Preferences displays 0.1 mm and feedback controls; nothing altered.. See docs/research/shift-notes.html#ref-R14-S20, exact trace and actual capture. No production change or physical qualification.
