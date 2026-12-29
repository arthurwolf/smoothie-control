# Tools and coordinates — screen design history

**Source:** [machine-settings.yaml](machine-settings.yaml) · ID `machine-v1-machine-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e349d082ddb6cc2e95ee07e2bc2d31736bdd0dfc61a03a9b2d0210890a8c7397` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for machine setup (configuration readback, tools, work coordinates).

- Root kind: `container`.
- Component/node kinds in current source: `button` (40), `container` (36), `navigate` (32), `back` (8), `text` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Tools and coordinates`, `Detected hardware`, `Open machine configuration readback`, `Tool selection`, `Work system`, `Back`, `Stop`, `Tools`, `Setup`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates
- Marlin: Info screen > [Menu] Main > [Configuration] Configuration > [Advanced settings] Advanced settings > [Tools and coordinates] Tools and coordinates

Outgoing authored navigation targets (sample): `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (10, not a reachability claim): [settings.md](../../interface-sets/cnc/settings.md), [settings.md](../../interface-sets/laser/settings.md), [settings.md](../../interface-sets/lathe/settings.md), [advanced.md](../../interface-sets/marlin/advanced.md), [settings.md](../../interface-sets/marlin/settings.md), [settings.md](../../interface-sets/plotter/settings.md), [settings.md](../../interface-sets/printer/settings.md), [settings.md](../../interface-sets/prusa/settings.md), [settings.md](../../interface-sets/smoothie-glcd/settings.md), [settings.md](../../interface-sets/universal/settings.md).

Shared body for 9 explicit aliases: [cnc/machine-settings.yaml](../../interface-sets/cnc/machine-settings.md), [laser/machine-settings.yaml](../../interface-sets/laser/machine-settings.md), [lathe/machine-settings.yaml](../../interface-sets/lathe/machine-settings.md), [marlin/machine-settings.yaml](../../interface-sets/marlin/machine-settings.md), [plotter/machine-settings.yaml](../../interface-sets/plotter/machine-settings.md), [printer/machine-settings.yaml](../../interface-sets/printer/machine-settings.md), [prusa/machine-settings.yaml](../../interface-sets/prusa/machine-settings.md), [smoothie-glcd/machine-settings.yaml](../../interface-sets/smoothie-glcd/machine-settings.md), [universal/machine-settings.yaml](../../interface-sets/universal/machine-settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1792/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+51/−145).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+32/−29).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−18).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+48/−46).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 79. The three destinations are independent, not sections of an editable settings form. The 800×480 three tall centered strips are balanced and complete. At 360 the Detected hardware icon is stacked while Tool selection and Work system are inline; all fit. At 256×144 the aligned inline list is readable. At 640×172 the first upper action is left-aligned and the second stacked, with Work system occupying the full lower width despite its short name. The historical accordion, fieldset, section and panel examples do not warrant hiding these three direct links. Proposal 1: stack · accept | n7, n8, n9 | For 800×480 and 640×172 compare a full-width Detected hardware row above a row of equally growing Tool selection and Work system buttons. Center icon and caption together with equal insets and consistent inline or stacked placement per row. Remove mismatched fixed text sizes only after remeasuring page-wide fit. Keep the compact single-column list and the existing action order on narrow/round roots. | Makes the related tool and coordinate choices peers and spends excess bar width on legible names; the current three strips remain preferable if translations cannot fit a pair. Proposal 2: heading · revise | n4 Tools / Setup compact headings | Preserve the complete existing title wherever fitted. On compact horizontal roots currently labeled Tools or Setup trial a centered h3 heading with the verified existing symbol and a short localized Tools & coordinates or Tools & offsets label. Keep the rotated primitive on 640×172, and use the current shorter title if a heading would push a complete action offscreen. | The 256×144 title already reads Tools and coordinates. heading has no rotated title or short_text support, and its h3 icon is 18 px with an 8 px gap. Generic replacement could reduce the existing first-row clearance. Checks/uncertainties: Compare the 800×480 pairing trial with the existing three-strip baseline; retain the original if the longest translated paired captions lose readability. On the bar measure aligned icon/caption units and refit the pinned 11/22 px choices against their actual cells. | Check the 360 top chord, footer and physical key gutters. At 256×144 preserve complete order and accessible names without forcing a taller heading or extra scrolling. | Activate Detected hardware, Tool selection and Work system via touch, keyboard, encoder, joystick and buttons across all nine host aliases. Verify shared discovery.yaml, tools.yaml and work-offset.yaml pushes, no configuration read or work-system change on menu activation. | Check Back through the CNC settings and Marlin advanced-settings paths, retaining focus, shell alignment and stable Stop. | Only the CNC fixture is pictured. Host-specific theme measurements, arrival labels, translated captions and whether the proposed pair actually improves the roomy baseline are unverified.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/machine-settings.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Long-bar tool settings fits detected hardware, tool selection and work system, but labels tiny relative to tile area. recommendation: Increase text relative to available space and compare readable button stack.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/machine-settings.yaml: 2.41-inch cnc/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/machine-settings.yaml: 2.41-inch laser/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/machine-settings.yaml: 2.41-inch lathe/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/machine-settings.yaml: 2.41-inch marlin/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/machine-settings.yaml: 2.41-inch plotter/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/machine-settings.yaml: 2.41-inch printer/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/machine-settings.yaml: 2.41-inch prusa/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/machine-settings.yaml: 2.41-inch smoothie-glcd/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/machine-settings.yaml: 2.41-inch universal/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/machine-settings.yaml: 1.85-inch round cnc/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/machine-settings.yaml: 1.85-inch round laser/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/machine-settings.yaml: 1.85-inch round lathe/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/machine-settings.yaml: 1.85-inch round marlin/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/machine-settings.yaml: 1.85-inch round plotter/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/machine-settings.yaml: 1.85-inch round printer/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/machine-settings.yaml: 1.85-inch round prusa/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/machine-settings.yaml: 1.85-inch round smoothie-glcd/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/machine-settings.yaml: 1.85-inch round universal/machine-settings.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/machine-settings.yaml: 3.49-inch bar, portrait cnc/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/machine-settings.yaml: 3.49-inch bar, portrait laser/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/machine-settings.yaml: 3.49-inch bar, portrait lathe/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/machine-settings.yaml: 3.49-inch bar, portrait marlin/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/machine-settings.yaml: 3.49-inch bar, portrait plotter/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/machine-settings.yaml: 3.49-inch bar, portrait printer/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/machine-settings.yaml: 3.49-inch bar, portrait prusa/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/machine-settings.yaml: 3.49-inch bar, portrait smoothie-glcd/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/machine-settings.yaml: 3.49-inch bar, portrait universal/machine-settings.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-23
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-23). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/machine-settings.yaml: Machine configuration: Machine setup names configuration readback as a destination and moves settings changes into explicit controller-maintenance guidance. Session transcript line 67571. Machine setup identifies configuration readback as a destination and explains how to change settings through controller maintenance. Before route examples/interface-sets/cnc/machine-settings.yaml · source SHA-256 0b0aeb7fe8d357db0b4c882550f9e757b77d2d5eb10a6bb03a08527890988c04 After route examples/interface-sets/cnc/machine-settings.yaml · source SHA-256 60c05f78cad7bfc54805ee07296dbf69528f5cdb01076e91786df23a2df6ea7a

### Historical comparison or proposal — astra-screen-design.html #machine-settings-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#machine-settings-0-3). Historic evidence; reconcile actual current revision before acting.

Three clear destinations and a compact live readout: Layout changes · icon stack, text align Machine setup is a choice between three peer destinations. Center their icons and labels together on roomy tiles, retaining inline labels on short displays and the existing Back and Stop positions. Give the narrow portrait tiles stacked icons to use their substantial vertical space. On Universal Large, center the state and place Progress beside its percentage value, recovering rail space for navigation while keeping the job filename on its own line. Preserve the compact 144p list, round layouts and unpictured short rectangular layout where horizontal clearance is uncertain. The narrow portrait title lacks a symbol and the smallest round title is generic, both outside the permitted edits. Verify unpictured roots, long state values, physical key hints and rail continuity across destinations with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No runtime or additional size verification was available.

### Historical comparison or proposal — astra-screen-design.html #machine-settings-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#machine-settings-0-0). Historic evidence; reconcile actual current revision before acting.

Three clear destinations and a compact live readout: Layout changes · text align Machine setup is a choice between three peer destinations. Center their icons and labels together on roomy tiles, retaining inline labels on short displays and the existing Back and Stop positions. Give the narrow portrait tiles stacked icons to use their substantial vertical space. On Universal Large, center the state and place Progress beside its percentage value, recovering rail space for navigation while keeping the job filename on its own line. Preserve the compact 144p list, round layouts and unpictured short rectangular layout where horizontal clearance is uncertain. The narrow portrait title lacks a symbol and the smallest round title is generic, both outside the permitted edits. Verify unpictured roots, long state values, physical key hints and rail continuity across destinations with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No runtime or additional size verification was available.

### Historical comparison or proposal — astra-screen-design.html #machine-settings-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#machine-settings-0-1). Historic evidence; reconcile actual current revision before acting.

Three clear destinations and a compact live readout: Layout changes · text align Machine setup is a choice between three peer destinations. Center their icons and labels together on roomy tiles, retaining inline labels on short displays and the existing Back and Stop positions. Give the narrow portrait tiles stacked icons to use their substantial vertical space. On Universal Large, center the state and place Progress beside its percentage value, recovering rail space for navigation while keeping the job filename on its own line. Preserve the compact 144p list, round layouts and unpictured short rectangular layout where horizontal clearance is uncertain. The narrow portrait title lacks a symbol and the smallest round title is generic, both outside the permitted edits. Verify unpictured roots, long state values, physical key hints and rail continuity across destinations with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No runtime or additional size verification was available.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-d8617b44937370af531be54b
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-d8617b44937370af531be54b). Historic evidence; reconcile actual current revision before acting.

cnc/machine-settings.yaml: shared/machine-v1/machine-settings.yaml · synthetic-connected-idle-v1 Observed: Long-bar tool settings fits detected hardware, tool selection and work system, but labels tiny relative to tile area. Recommendation: Increase text relative to available space and compare readable button stack.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-d8617b44937370af531be54b
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-d8617b44937370af531be54b). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/machine-settings.yaml: cnc/machine-settings.yaml: shared/machine-v1/machine-settings.yaml · synthetic-connected-idle-v1 Observed: Long-bar tool settings fits detected hardware, tool selection and work system, but labels tiny relative to tile area. Recommendation: Increase text relative to available space and compare readable button stack.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/cnc/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/machine-settings.yaml: # CNC Machine Settings Reviewed the initial browser frames with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the capture harness JPEG to target dimensions. Round and landscape were reviewed in scaled previews. Reproduction and frame hashes are in the [browser capture matrix](browser-capture-matrix.md). The round header truncates to “Machine…”. Read installed configuration wraps visibly, and the marker touches the partially visible disabled configuration control. Compact shows the three navigation choices, but the longer disabled section meets the marker at the fold. Landscape shows the disabled action and explanation in full. See [shared findings](../shared-causes.md) for heading and scroll indicator issues. Alternate themes, focus, scrolled and native states remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/laser/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/machine-settings.yaml: # Machine settings Source is `examples/interface-sets/laser/machine-settings.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `c525f94d2a1bcb294c85618691c4dd1ea750031a722515db0bb48b472959e6d0`). The historical title truncates. All three links fit and the disabled writes block starts at the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `a5492f1aae8b559b08c69c737ea322c179a58ed8b325e995138eb798d7f7f032` for laser. The initial viewport is byte-identical to the frame documented in the [marlin machine-settings review](../marlin/machine-settings.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `233780c7255dcbb0e6ee8f509f594688a60b77d286f61afa9714e9e22967eca7`. The three configuration routes and subdued write action fit. The explanation continues beyond the scroll edge.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/lathe/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/machine-settings.yaml: # Machine settings Source is `examples/interface-sets/lathe/machine-settings.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `991099a83185d94426f4e684bb03c42ba90abbc2a5809107d2823f19596e94fe`). The historical title truncates. The three configuration links fit. The disabled write notice starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `7e0dad5768c9e479d58898596b2ac5801870203b2e410f7890a97d4f9656a649`. Three navigation choices and the subdued write action fit. The explanation continues below the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `48b63a1116f597716f34c8ea02f9a5e69b582b16beca29aab9f59163e0bccaf8`. Three navigation choices, subdued write action and its explanatory copy fit.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/marlin/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/machine-settings.yaml: # Machine settings Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e1b6a0e05e7924bed9209bc327f9af610b5b38817da22fe3b7ad062269b4dda1`). The heading truncates. Read installed configuration, Tool selection and Work coordinates fit with a partly visible disabled configuration write action below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/machine-settings.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `a5492f1aae8b559b08c69c737ea322c179a58ed8b325e995138eb798d7f7f032`. ## Historical compact controls batch 7 256×144 engine viewport, 384×216 retained image, synthetic fixture. The three navigation rows and subdued configuration write action fit. The advisory continues below the scroll edge. No control was activated. JPEG SHA-256 `decace113c6dbfb912ad4d6725e93f36866492d234eeaaa10a33c514f8aa769d`.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/plotter/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/machine-settings.yaml: # Machine settings Historical round browser first frame at 360×360 with the synthetic profile (JPEG `10b9753f8a84c2e1785ce22ee75fd81860327cc1ca8775ff628439e01190e921`). The heading truncates. Read installed configuration, Tool selection and Work coordinates fit with a partly visible disabled configuration write action below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/machine-settings.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `a5492f1aae8b559b08c69c737ea322c179a58ed8b325e995138eb798d7f7f032`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `189366f47de990084fb4852cd83931fa3bd161c086fbb1ce3598b5f2dc6320fd` for plotter. The three configuration links and the unavailable write row fit. The write explanation reaches the scroll edge above the footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/printer/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/machine-settings.yaml: # Machine settings Source is `examples/interface-sets/printer/machine-settings.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `cf9f0838a7a45431f70afccafbbd111bf4fb31360046b6cd73ab57aa8e350f9b`). The configuration, tool and coordinate links fit. The disabled writes block begins at the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `0f19dd13ba4c81eec364be028bc91915905b755dc4d0d5488cb94db50ede17ed`. Three destinations and the subdued write action fit. The explanation continues below. Historical desktop Printer browser replay JPEG SHA-256 `a44a0f505f881839ca43523815503aae008cad8080a83c24f6ba385ef741ff2d`. The three destinations, subdued write action and explanation fit.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/prusa/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/machine-settings.yaml: # Machine settings Historical round browser first frame at 360×360 with the synthetic profile (JPEG `cd1624e89b943216388971ce1e2b2a0b990c212dff8228c9c228f69afe26b2ab`). The heading truncates. Read installed configuration, Tool selection and Work coordinates fit with a partly visible disabled configuration write action below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/machine-settings.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `a5492f1aae8b559b08c69c737ea322c179a58ed8b325e995138eb798d7f7f032`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `7e81b4c3e3bddeb663651615b8311e9ae5844336643d95e02a9d5da5ecbb6c3b` for prusa. The three configuration links and the unavailable write row fit. The write explanation reaches the scroll edge above the footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/smoothie-glcd/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/machine-settings.yaml: # Machine settings Historical round browser first frame at 360×360 with the synthetic profile (JPEG `10b9753f8a84c2e1785ce22ee75fd81860327cc1ca8775ff628439e01190e921`). The JPEG exactly matches the [Plotter review](../plotter/machine-settings.md). The first three links and clipped disabled write action have the same layout. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The three destinations, subdued write action and complete write-limit explanation fit in this full-width layout. No control was activated. JPEG SHA-256 `a5492f1aae8b559b08c69c737ea322c179a58ed8b325e995138eb798d7f7f032`. ## Historical compact controls batch 8 256×144 engine viewport, 384×216 retained image, synthetic fixture. The three navigation rows and subdued configuration write action fit. The advisory continues below the scroll edge. No control was activated. JPEG SHA-256 `8ff04e19a00c975d7c030e41a9d5bd7561d318737bc5f272e0b3ff856afd14b1`.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/universal/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/machine-settings.yaml: # Machine settings Source is `examples/interface-sets/universal/machine-settings.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `2e6574caacc09cec2046802cc5c622bee1860538573754da65b91de05c0723fb`). The configuration, tool and coordinate links fit. The disabled writes text starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `469fb446b71b88451c750b23c27d4574fb6adc1f26eaf047b178e4eaaeeaa6fe`. Three links and the subdued write action fit. The explanation continues below. Historical desktop Universal browser replay JPEG SHA-256 `a44a0f505f881839ca43523815503aae008cad8080a83c24f6ba385ef741ff2d`. Read action, destinations, disabled writes and wrapped policy copy fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S15 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 e349d082ddb6cc2e95ee07e2bc2d31736bdd0dfc61a03a9b2d0210890a8c7397. R19-S15-F3: Tools and coordinates.; R19-S15-F11: Tools and coordinates.. See docs/research/shift-notes.html#ref-R19-S15, exact trace and actual capture. No production change or physical qualification.
