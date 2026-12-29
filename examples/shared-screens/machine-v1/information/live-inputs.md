# Live inputs — screen design history

**Source:** [live-inputs.yaml](live-inputs.yaml) · ID `machine-v1-information-live-inputs` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Live readings of probe, door, coolant and light inputs.

- Root kind: `container`.
- Component/node kinds in current source: `container` (81), `text` (72), `button` (24), `back` (8), `machine_request` (8), `navigate` (8), `refresh_status` (8), `icon` (7), `card` (4).
- Current visible labels from authored roots (sample, not a render): `Live inputs`, `Refresh`, `Refresh observations`, `Probe`, `concat(text(machine.probe ?? "No reading"), "")`, `Door`, `concat(text(machine.door ?? "No reading"), "")`, `Coolant`, `concat(text(machine.coolant ?? "No reading"), "")`, `Light`, `concat(text(machine.light ?? "No reading"), "")`, `Back`, `Stop`, `concat(text(machine.probe ?? "—"), "")`, `concat(text(machine.door ?? "—"), "")`, `concat(text(machine.coolant ?? "—"), "")`.
- Addressable binding references (sample): `concat(text(machine.probe ?? "No reading"), "")`, `concat(text(machine.door ?? "No reading"), "")`, `concat(text(machine.coolant ?? "No reading"), "")`, `concat(text(machine.light ?? "No reading"), "")`, `concat(text(machine.probe ?? "—"), "")`, `concat(text(machine.door ?? "—"), "")`, `concat(text(machine.coolant ?? "—"), "")`, `concat(text(machine.light ?? "—"), "")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Inputs] Live inputs

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [overview.md](../diagnostics/overview.md).

Shared body for 9 explicit aliases: [cnc/live-inputs.yaml](../../../interface-sets/cnc/live-inputs.md), [laser/live-inputs.yaml](../../../interface-sets/laser/live-inputs.md), [lathe/live-inputs.yaml](../../../interface-sets/lathe/live-inputs.md), [marlin/live-inputs.yaml](../../../interface-sets/marlin/live-inputs.md), [plotter/live-inputs.yaml](../../../interface-sets/plotter/live-inputs.md), [printer/live-inputs.yaml](../../../interface-sets/printer/live-inputs.md), [prusa/live-inputs.yaml](../../../interface-sets/prusa/live-inputs.md), [smoothie-glcd/live-inputs.yaml](../../../interface-sets/smoothie-glcd/live-inputs.md), [universal/live-inputs.yaml](../../../interface-sets/universal/live-inputs.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3200/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+34/−160).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+66/−38).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+11/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+128/−71).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/information/live-inputs.yaml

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

Catalogue case 75. Preserve the restored design. At 800×480 all four rounded tiles have centered muted captions and larger No reading values; the small-padding card uses authored radius, padding and alignment rather than its generic header. The 360 circle has the existing two-by-two compact treatment, and 640×172 has four inset readings under Refresh with the right rail. At 256×144 the inline Probe, Door, Coolant and Light entries show dashes. The historical status_led proposal is not appropriate here: the signals are not established booleans and a dark lamp could look like a verified inactive input. No component replacement should change these surfaces or hierarchy. Proposal 1: label · revise | n9/n12/n15/n18 compact value bindings | Only change the existing dash-root value bindings to use text(machine.probe ?? 'No data') and equivalent door, coolant and light expressions. Keep their existing role, alignment, dimensions, rounded surfaces and larger-root No reading wording. If No reading fits the compact cell without reducing hit sizes or altering alignment, prefer it for consistency. Preserve false, zero and all actual raw state words. Keep Probe's existing profile condition on its whole tile. | The compact ambiguity is real, but label expands into a row and growing text child, with no direct text_align or wrap control. Replacing the compact value primitive can move the combined caption/value unit, change typography and undermine the restored appearance. Checks/uncertainties: Compare all four matched layouts before and after, requiring no unrelated geometry or style changes. Inspect centered muted captions and larger values on the restored card root, plus the existing compact and bar treatments. | Test known triggered/open and other reported strings, false, zero, empty, missing and unusually long readings. Show stale only where an authoritative freshness signal exists; do not infer it from the text or Refresh outcome. | Exercise configured and absent Probe on all nine host aliases; verify the three remaining tiles keep their original order and usable spacing. | Check Refresh issues only refresh_status once per activation, with Checking…, No reply and Not sent preserved. Test navigation and restoration through touch, encoder, joystick, keyboard and physical buttons, including system recovery. | Only absent readings are pictured. Signal domains, individual freshness metadata, automatic sampling and whether longer compact missing-state text fits native fonts are not established.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-inputs.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Probe, Door and Coolant all truncate No reading as No re…, while Light is complete. recommendation: Prefer short explicit unknown states or two-column layout; avoid truncating the condition users need to interpret.

### Historical comparison or proposal — component-adoption-gallery.html #view9
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#view9). Historic evidence; reconcile actual current revision before acting.

Live inputs: The label and reported value share a boundary. The screenshot uses a fixture without input readings.

### Historical comparison or proposal — component-adoption-gallery.html #restored
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#restored). Historic evidence; reconcile actual current revision before acting.

Live inputs: The four readings keep their cards. The smaller captions and larger values are centered again, with rounded corners and no outline. The restored view matches the original image pixel for pixel at 800 × 480. Both captures use the light theme and a simulated machine without input readings.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-inputs.yaml: 3.49-inch bar, landscape cnc/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-inputs.yaml: 3.49-inch bar, landscape laser/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-inputs.yaml: 3.49-inch bar, landscape lathe/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-inputs.yaml: 3.49-inch bar, landscape marlin/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-inputs.yaml: 3.49-inch bar, landscape plotter/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-inputs.yaml: 3.49-inch bar, landscape printer/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-inputs.yaml: 3.49-inch bar, landscape prusa/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-inputs.yaml: 3.49-inch bar, landscape smoothie-glcd/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-inputs.yaml: 3.49-inch bar, landscape universal/live-inputs.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-inputs.yaml: 2.41-inch cnc/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-inputs.yaml: 2.41-inch laser/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-inputs.yaml: 2.41-inch lathe/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-inputs.yaml: 2.41-inch marlin/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-inputs.yaml: 2.41-inch plotter/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-inputs.yaml: 2.41-inch printer/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-inputs.yaml: 2.41-inch prusa/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-inputs.yaml: 2.41-inch smoothie-glcd/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-inputs.yaml: 2.41-inch universal/live-inputs.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-inputs.yaml: 1.85-inch round cnc/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-inputs.yaml: 1.85-inch round laser/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-inputs.yaml: 1.85-inch round lathe/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-inputs.yaml: 1.85-inch round marlin/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-inputs.yaml: 1.85-inch round plotter/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-inputs.yaml: 1.85-inch round printer/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-inputs.yaml: 1.85-inch round prusa/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-inputs.yaml: 1.85-inch round smoothie-glcd/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-inputs.yaml: 1.85-inch round universal/live-inputs.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-inputs.yaml: 3.49-inch bar, portrait cnc/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-inputs.yaml: 3.49-inch bar, portrait laser/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-inputs.yaml: 3.49-inch bar, portrait lathe/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-inputs.yaml: 3.49-inch bar, portrait marlin/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-inputs.yaml: 3.49-inch bar, portrait plotter/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-inputs.yaml: 3.49-inch bar, portrait printer/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-inputs.yaml: 3.49-inch bar, portrait prusa/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-inputs.yaml: 3.49-inch bar, portrait smoothie-glcd/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-inputs.yaml: 3.49-inch bar, portrait universal/live-inputs.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #live-inputs-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-inputs-0-3). Historic evidence; reconcile actual current revision before acting.

Give the narrow display a four-reading instrument strip: Layout changes · basis, direction, gap, max height, min height, text role The task is to check Probe, Door, Coolant and Light, refresh their observations and retain immediate access to Back and Stop. On the 172 × 640 portrait bar, four full-width readings replace the cramped two-column cluster and use the vacant middle of the display. On square and compact rectangular layouts, a shorter Light row reduces its accidental prominence while preserving the wider value area. On landscape bars and normal wide panels, taller reading tiles use spare space beside the fixed controls. The short landscape variants without presets receive the same balanced treatment with conservative minimum heights. The 256 × 144 layout and round layouts retain their existing geometry because their edge and height margins are tight. The large interface keeps its two-column reading grid and centers the machine state in its sidebar. Populated readings, refresh capability, configured device coverage, missing-value wording, physical key hints and navigation between rail destinations still need separate verification. The supplied images establish only the empty reading state. Unpictured sizes and declared variants remain visually unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #live-inputs-0-7
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-inputs-0-7). Historic evidence; reconcile actual current revision before acting.

Give the narrow display a four-reading instrument strip: Layout changes · gap, max height The task is to check Probe, Door, Coolant and Light, refresh their observations and retain immediate access to Back and Stop. On the 172 × 640 portrait bar, four full-width readings replace the cramped two-column cluster and use the vacant middle of the display. On square and compact rectangular layouts, a shorter Light row reduces its accidental prominence while preserving the wider value area. On landscape bars and normal wide panels, taller reading tiles use spare space beside the fixed controls. The short landscape variants without presets receive the same balanced treatment with conservative minimum heights. The 256 × 144 layout and round layouts retain their existing geometry because their edge and height margins are tight. The large interface keeps its two-column reading grid and centers the machine state in its sidebar. Populated readings, refresh capability, configured device coverage, missing-value wording, physical key hints and navigation between rail destinations still need separate verification. The supplied images establish only the empty reading state. Unpictured sizes and declared variants remain visually unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #live-inputs-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-inputs-0-0). Historic evidence; reconcile actual current revision before acting.

Give the narrow display a four-reading instrument strip: Layout changes · grow, max height The task is to check Probe, Door, Coolant and Light, refresh their observations and retain immediate access to Back and Stop. On the 172 × 640 portrait bar, four full-width readings replace the cramped two-column cluster and use the vacant middle of the display. On square and compact rectangular layouts, a shorter Light row reduces its accidental prominence while preserving the wider value area. On landscape bars and normal wide panels, taller reading tiles use spare space beside the fixed controls. The short landscape variants without presets receive the same balanced treatment with conservative minimum heights. The 256 × 144 layout and round layouts retain their existing geometry because their edge and height margins are tight. The large interface keeps its two-column reading grid and centers the machine state in its sidebar. Populated readings, refresh capability, configured device coverage, missing-value wording, physical key hints and navigation between rail destinations still need separate verification. The supplied images establish only the empty reading state. Unpictured sizes and declared variants remain visually unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #live-inputs-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-inputs-0-2). Historic evidence; reconcile actual current revision before acting.

Give the narrow display a four-reading instrument strip: Layout changes · grow, max height The task is to check Probe, Door, Coolant and Light, refresh their observations and retain immediate access to Back and Stop. On the 172 × 640 portrait bar, four full-width readings replace the cramped two-column cluster and use the vacant middle of the display. On square and compact rectangular layouts, a shorter Light row reduces its accidental prominence while preserving the wider value area. On landscape bars and normal wide panels, taller reading tiles use spare space beside the fixed controls. The short landscape variants without presets receive the same balanced treatment with conservative minimum heights. The 256 × 144 layout and round layouts retain their existing geometry because their edge and height margins are tight. The large interface keeps its two-column reading grid and centers the machine state in its sidebar. Populated readings, refresh capability, configured device coverage, missing-value wording, physical key hints and navigation between rail destinations still need separate verification. The supplied images establish only the empty reading state. Unpictured sizes and declared variants remain visually unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-c9aa8e53783d67797a6992eb
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-c9aa8e53783d67797a6992eb). Historic evidence; reconcile actual current revision before acting.

laser/live-inputs.yaml: shared/machine-v1/information/live-inputs.yaml · synthetic-connected-idle-v1 Observed: Probe, Door and Coolant all truncate No reading as No re…, while Light is complete. Recommendation: Prefer short explicit unknown states or two-column layout; avoid truncating the condition users need to interpret.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-c9aa8e53783d67797a6992eb
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-c9aa8e53783d67797a6992eb). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-inputs.yaml: laser/live-inputs.yaml: shared/machine-v1/information/live-inputs.yaml · synthetic-connected-idle-v1 Observed: Probe, Door and Coolant all truncate No reading as No re…, while Light is complete. Recommendation: Prefer short explicit unknown states or two-column layout; avoid truncating the condition users need to interpret.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../../docs/research/screen-reviews/cnc/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-inputs.yaml: # CNC Live Inputs Reviewed the initial browser frames with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the capture harness JPEG to target dimensions. Round and landscape were reviewed in scaled previews. Reproduction and frame hashes are in the [browser capture matrix](browser-capture-matrix.md). The compact scroll marker overlays the Probe and Door area. The round marker crosses the partially visible Coolant and Light row. Landscape shows all observed cards and Refresh. The fixture has no Probe or Door observation, and the dashes correctly preserve that uncertainty. See [shared findings](../shared-causes.md) for heading and scroll indicator issues. Alternate themes, focus, scrolled and native states remain open where applicable. The [native scroll indicator comparison](../host/shared-scroll-indicator.md#unrelated-cnc-routes-in-the-native-renderer) confirms separate marker space at 256×144, including scrolled and end states. The matching wide frames show a separate vertically clipped body-card heading at 600×450. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../../docs/research/screen-reviews/laser/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-inputs.yaml: # Live inputs Source is `examples/interface-sets/laser/live-inputs.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `7fba3e2b8b782c12c9ce40ed0a628a6b717e00d7cb906cc46a16fd7be0cfd7d6`). The input summary and missing Probe and Door values fit. Coolant and Light begin at the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `ff5e2413d70011033e7ce029de13cee5315583f7c20cdf7228fd7e23c0ccccb1` for laser. The initial viewport is byte-identical to the frame documented in the [marlin live-inputs review](../marlin/live-inputs.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `6aad936b9c1f3fe92539101be3df8bb2212bac3473cb3f8eab5aa38a33672564`. The opening input guidance fits. The probe and door cards begin at the scroll edge. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../../docs/research/screen-reviews/lathe/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-inputs.yaml: # Live inputs The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 256×144 compact | `19944995301d853517424397eadf99a4bb94238ea6792aa20f106267b1251e47` | [Reviewed frame](../universal-large/live-inputs.md) | Historical round Lathe browser replay JPEG SHA-256 `a15c168340f5487ff30e5eb52caec8fa4dfb661f9d0d71aad5b076ce9f91cb90`. Probe and Door show missing values. Coolant and Light start above the footer. Historical desktop Lathe browser replay JPEG SHA-256 `9f925d0bfc6b5fdae92f973cfcd69e204bb9e34fd3640838e27c6b4a6907d145`. All four missing input readings and Refresh fit. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../../docs/research/screen-reviews/marlin/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-inputs.yaml: # Live inputs Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `54804974fe9d47aae119f16e3a0a237d84a59541ced7f59db2c155bd859ce0df`). The observation-only guidance and Probe and Door labels are readable. Their values begin below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `e1d304532f696c5497744ac9a7f3829db832def2a1a9f02eb36683648fba1bd8`). Live inputs, guidance and the Probe and Door placeholders fit. Coolant and Light values continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-inputs.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `ff5e2413d70011033e7ce029de13cee5315583f7c20cdf7228fd7e23c0ccccb1`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../../docs/research/screen-reviews/plotter/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-inputs.yaml: # Live inputs Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `4957dc2ae985cf49f923cdf90a46b2bde462fddf2634be5624426dc45171e060`). The observation-only guidance and Probe and Door labels are readable. Their values begin below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `b32e014d047485d8959202871e47a7ccb422107a65f8d3def8a696e4f56dfb37`). Live inputs, guidance and the Probe and Door placeholders fit. Coolant and Light values continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-inputs.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `ff5e2413d70011033e7ce029de13cee5315583f7c20cdf7228fd7e23c0ccccb1`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../../docs/research/screen-reviews/printer/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-inputs.yaml: # Live inputs Source is `examples/interface-sets/printer/live-inputs.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `ad598871de6af83a692966d238c1b12cf958bc80a189d157aed5e60167631bcf`). The inputs heading and unknown Probe and Door cards fit. The coolant and lights row reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `044909ec6cfacc7cc5b5a01d145c3764e29f8bd3b4ad95261349ffdbf5a1e07a`. The observations-only explanation fits. Probe and Door begin above the footer. Historical desktop Printer browser replay JPEG SHA-256 `6def2e9d5cffeb71fdab1f84716737db2fc0883cd59acb5737b7dfad924a2c63`. All four missing input readings and Refresh fit. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../../docs/research/screen-reviews/prusa/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-inputs.yaml: # Live inputs Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `77c7bd9efe357f6eb7dfb43e8a77d025c2509bb8d4c12f10835cdaccdb197ade`). The observation-only guidance and Probe and Door labels are readable. Their values begin below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `ecb831204cc8c441d01883cf9b05060e5950c42205d743afa3c6df82ab7674fb`). Live inputs, guidance and the Probe and Door placeholders fit. Coolant and Light values continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-inputs.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `ff5e2413d70011033e7ce029de13cee5315583f7c20cdf7228fd7e23c0ccccb1`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../../docs/research/screen-reviews/smoothie-glcd/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-inputs.yaml: # Live inputs Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `77c7bd9efe357f6eb7dfb43e8a77d025c2509bb8d4c12f10835cdaccdb197ade`). The observation-only guidance and Probe and Door labels are readable. Their values begin below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `86fcaaa8739c8b91c7d8535ed1a26f7161da2923bc2d48599351643ff3be2b3a`). Live inputs, guidance and the Probe and Door placeholders fit. Coolant and Light values continue below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The four unreported input cards and Refresh observations fit above the footer. No control was activated. JPEG SHA-256 `ff5e2413d70011033e7ce029de13cee5315583f7c20cdf7228fd7e23c0ccccb1`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-inputs.md
Source: [live-inputs.md](../../../../docs/research/screen-reviews/universal/live-inputs.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-inputs.yaml: # Live inputs Source is `examples/interface-sets/universal/live-inputs.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6ef506893ed51eeb1c816e2258c5f163faac1c78020c082616f0bb4a47e0df9a`). The input summary and missing Probe and Door values fit. Further rows need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `c3409f10093babd7233f166f9c6ec186c8de851e9c1330bcf62ad963fc760e43`. The observation guidance fits. Probe and Door begin above the scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `6def2e9d5cffeb71fdab1f84716737db2fc0883cd59acb5737b7dfad924a2c63`. Four observation placeholders and Refresh fit. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S2 actual operator navigation
Read-only synthetic cnc, esp-round; staged YAML SHA-256 3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2. R13-S2-F5: Door, coolant and light explicitly say No reading; Refresh is visible but was not invoked.. See docs/research/shift-notes.html#ref-R13-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S2 actual operator navigation
Read-only synthetic cnc, esp-square; staged YAML SHA-256 3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2. R15-S2-F6: Live inputs renders three absence cards.; R15-S2-F7: Refresh visible before click.; R15-S2-F8: Not sent appears after the click; no actual refresh proof.; R15-S2-F9: Same negative-control endpoint.. See docs/research/shift-notes.html#ref-R15-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S7 actual operator navigation
Read-only synthetic plotter, vga; staged YAML SHA-256 3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2. R15-S7-F5: Live inputs has three No reading cards.; R15-S7-F6: Refresh remains visible before click.; R15-S7-F7: Not sent after click.; R15-S7-F8: Same negative-control endpoint.. See docs/research/shift-notes.html#ref-R15-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S15 actual operator navigation
Read-only synthetic cnc, esp-square; staged YAML SHA-256 3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2. R15-S15-F6: Live inputs has three absence cards.; R15-S15-F7: Before Refresh.; R15-S15-F8: Refresh after verified readbacks; no unsupported input readings invented.. See docs/research/shift-notes.html#ref-R15-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S20 actual operator navigation
Read-only synthetic plotter, vga; staged YAML SHA-256 3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2. R15-S20-F5: Live inputs shows three absence cards.; R15-S20-F6: Before Refresh.; R15-S20-F7: Verified readbacks; Refresh label restored and all missing readings remain explicit.. See docs/research/shift-notes.html#ref-R15-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S12 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2. R22-S12-F4: Live inputs Probe triggered, others No read... clipped.; R22-S12-F5: Confirmed raw triggered reading and unavailable labels.. See docs/research/shift-notes.html#ref-R22-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S13 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2. R22-S13-F7: Live inputs omits probe, other inputs No reading.; R22-S13-F8: Blocked expectation of nonexistent Probe card.. See docs/research/shift-notes.html#ref-R22-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S19 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2. R22-S19-F7: Live inputs only unreported Door/Coolant/Light.; R22-S19-F8: Confirmed absence of Probe, distinct raw endstop states.. See docs/research/shift-notes.html#ref-R22-S19, exact trace and actual capture. No production change or physical qualification.
