# Temperature controls — screen design history

**Source:** [temperature-alt.yaml](temperature-alt.yaml) · ID `machine-v1-common-temperature-alt` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c6cfd6515199939211efd20ee8ade8a943df4051610fb37c3ee7aca388fc50e1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Root kind: `container`.
- Component/node kinds in current source: `button` (35), `container` (32), `navigate` (28), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Temperature controls`, `Hotend`, `Heated bed`, `Heaters`, `Back`, `Stop`, `Temperature`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Prusa: Home > [Preheat] Temperature controls
- Marlin: Info screen > [Menu] Main > [Temperature] Temperature controls
- Marlin: Info screen > [Tune] Tune job > [Temperatures] Temperature controls

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `heaters.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (13, not a reachability claim): [main.md](../../../interface-sets/marlin/main.md), [job-review.md](../../../interface-sets/printer/job-review.md), [print-preflight.md](../../../interface-sets/printer/print-preflight.md), [control.md](../../../interface-sets/prusa/control.md), [home.md](../../../interface-sets/prusa/home.md), [job-review.md](../../../interface-sets/universal/job-review.md), [prepare.md](../../../interface-sets/universal/prepare.md), [print-preflight.md](../../../interface-sets/universal/print-preflight.md), [tune.md](../../../interface-sets/universal/tune.md), [job-review.md](job-review.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md), [tune-alt.md](tune-alt.md).

Shared body for 5 explicit aliases: [marlin/temperature.yaml](../../../interface-sets/marlin/temperature.md), [printer/temperature.yaml](../../../interface-sets/printer/temperature.md), [prusa/temperature.yaml](../../../interface-sets/prusa/temperature.md), [smoothie-glcd/temperature.yaml](../../../interface-sets/smoothie-glcd/temperature.md), [universal/temperature.yaml](../../../interface-sets/universal/temperature.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1294/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+434/−131).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+47/−47).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+22/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+442/−16).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-10 · Session input (authorship unverified), Claude 77cc14e8-bec4-4bc6-b71e-03c6505d04bc item f0cec31a-8e0a-4e91-b31f-b3e534acbadc: - examples/interface-sets/presentation.py:91 `node.setdefault('text_align', 'start')` for transparent links turned into buttons (from 2026-12-09 commit 58922997). examples screens: temperature.yaml is a route alias to examples/shared-screens/machine-v1/common/temperature-alt.yaml. ~8,744 button definitions are start+icon; 10,617 of 15,212 button defs with set height are <36 px (authored heights, all size variants, before grow; 28 px most common, ≈3.7 mm on 1.85" 360px round panel). 8080 authored `padding:` uses in 353 example files; 89 of 153 component YAMLs have literal paddings (chip.yaml and fab.yaml use "{{size_pad}}").
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type": "warning", "path": "examples/shared-screens/machine-v1/common/temperature-alt.yaml", "message": "no description in descriptions.yaml"}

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

Catalogue case 208. The current two-device presentation is effective: 800×480 shows Hotend 24 → 0 °C and Heated bed 22 → 0 °C as large centered links, 360 stacks distinct flame/bed symbols above the captions, 256×144 retains both complete links, and 640×172 uses two comfortable columns. The main deficiency is that the combined caption drops target information whenever either side is invalid. A generic card conversion must not make the well-fitting navigation harder. Proposal 1: temperature_view · revise | n6 / n7 | Use mutually exclusive authored views: a custom measured/target view only when both mapped Celsius readings are valid and exactly representable at the same precision, and a measured-only custom view plus independent target text otherwise. Use bindings.value and bindings.target with the same nonempty mapping. Use exact text for unsupported decimals or explicit stale, missing and unit-mismatch states. Supply fixed accessible names. | show_target is decode-time. temperature_view formats both figures to the same 0–2 decimals and has no independent target-state treatment. Binding a null value alone is not a reliable missing-state presentation. Proposal 2: card · revise | Hotend / Heated bed | Trial a headerless filled card per eligible heater only where separating the two readings improves comparison. Put the stable named button and passive reading group in children, not the right-aligned actions slot. Preserve distinct admitted icons and substantial button height. Keep the current whole-action layout on micro and any round/bar root where it is superior, improving the fallback captions rather than layering invisible hits. | The pictured large single-action tiles already offer excellent hit areas. Small-padding cards add surface and gap overhead and may reduce the round action to a subordinate strip. Proposal 3: key_value · accept | n6 / n7 target fallback | When only one side is reported, use a short inline Target pair with its own validated Celsius value, Stale or No reading alongside an explicit Actual state; do not repeat the target when the paired thermal view already displays it. | Retains useful target context even when the original combined-caption expression drops it. Proposal 4: empty_state · accept | heaters_link | Show a centered compact state only when the final individual and plural visibility conditions all fail. Distinguish profile loading/error from no configured heaters. When multiple devices leave only the Heaters link, audit direct navigation to heaters.yaml with no redundant history entry if it is a safe list and no state is owned here; never bypass an individual heater observation. | Eliminates an unexplained blank or redundant one-link page without collapsing useful observations. Checks/uncertainties: Check no profile, bed-only, hotend-only, both, multiple hotends, multiple beds and conflicting flags. Verify local heaters.yaml on all five callers and no bypass loop. | Compare known zero targets, fractional readings, missing sensor with valid target, stale target with valid sensor, remapping and unit mismatch. | Test touch, encoder, buttons and keyboard activation on the named button only; preserve heater:hotend or heater:bed and Back context. No heat request on page entry or display touch. | Check long captions, circle edges and compact action heights. | Only valid paired telemetry is pictured. No temperature history, validated dial ranges or editable interval is provided; historical gauge, line_chart, sparkline, temperature_graph and range_slider proposals lack the necessary data or task.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/temperature.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Two large symmetric targets show actual and requested values with unit and arrow, no clipping. recommendation: Preserve concise current-to-target pattern; consider explicit labels if novice testing reveals ambiguity.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/temperature.yaml: 2.41-inch marlin/temperature.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/temperature.yaml: 2.41-inch printer/temperature.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/temperature.yaml: 2.41-inch prusa/temperature.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/temperature.yaml: 2.41-inch universal/temperature.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/temperature.yaml: 1.85-inch round marlin/temperature.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/temperature.yaml: 1.85-inch round printer/temperature.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/temperature.yaml: 1.85-inch round prusa/temperature.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/temperature.yaml: 1.85-inch round universal/temperature.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/temperature.yaml: 3.49-inch bar, portrait marlin/temperature.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/temperature.yaml: 3.49-inch bar, portrait printer/temperature.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/temperature.yaml: 3.49-inch bar, portrait prusa/temperature.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/temperature.yaml: 3.49-inch bar, portrait universal/temperature.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #temperature-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#temperature-0-3). Historic evidence; reconcile actual current revision before acting.

Make Heaters a deliberate destination: Layout changes · max height, text align Center the heater icon and label together on the oversized navigation surfaces. Let Hotend and Heated bed share available space equally with Heaters when configured, removing the height caps that favor the generic destination. Preserve inline controls on short displays, the existing action rails, scrolling and exits. Center the large interface’s state value and bring Progress and its percentage together. The supplied renders show only Heaters, so request populated device and alarm frames to verify coverage, readings, refresh and preset limits. Review whether the single-link page can be bypassed safely with one-step Back to its meaningful parent. Check rail continuity with companion destination frames and Universal Large eligibility against the requested above-800 × 600 threshold. Unpictured roots and populated states remain visually unverified.

### Historical comparison or proposal — astra-screen-design.html #temperature-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#temperature-0-0). Historic evidence; reconcile actual current revision before acting.

Make Heaters a deliberate destination: Layout changes · max height, text align Center the heater icon and label together on the oversized navigation surfaces. Let Hotend and Heated bed share available space equally with Heaters when configured, removing the height caps that favor the generic destination. Preserve inline controls on short displays, the existing action rails, scrolling and exits. Center the large interface’s state value and bring Progress and its percentage together. The supplied renders show only Heaters, so request populated device and alarm frames to verify coverage, readings, refresh and preset limits. Review whether the single-link page can be bypassed safely with one-step Back to its meaningful parent. Check rail continuity with companion destination frames and Universal Large eligibility against the requested above-800 × 600 threshold. Unpictured roots and populated states remain visually unverified.

### Historical comparison or proposal — astra-screen-design.html #temperature-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#temperature-0-2). Historic evidence; reconcile actual current revision before acting.

Make Heaters a deliberate destination: Layout changes · max height, text align Center the heater icon and label together on the oversized navigation surfaces. Let Hotend and Heated bed share available space equally with Heaters when configured, removing the height caps that favor the generic destination. Preserve inline controls on short displays, the existing action rails, scrolling and exits. Center the large interface’s state value and bring Progress and its percentage together. The supplied renders show only Heaters, so request populated device and alarm frames to verify coverage, readings, refresh and preset limits. Review whether the single-link page can be bypassed safely with one-step Back to its meaningful parent. Check rail continuity with companion destination frames and Universal Large eligibility against the requested above-800 × 600 threshold. Unpictured roots and populated states remain visually unverified.

### Historical comparison or proposal — shift-notes.html #iris-r7-screen-1aaa1ddacf674218561d855a
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r7-screen-1aaa1ddacf674218561d855a). Historic evidence; reconcile actual current revision before acting.

printer · temperature.yaml: shared/machine-v1/common/temperature-alt.yaml · synthetic-connected-idle-v1 Observed: Two large symmetric targets show actual and requested values with unit and arrow, no clipping. Recommendation: Preserve concise current-to-target pattern; consider explicit labels if novice testing reveals ambiguity.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../../docs/research/screen-reviews/marlin/temperature.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/temperature.yaml: # Temperature Historical round browser first frame at 360×360 with the synthetic profile (JPEG `28b750e332d8ff7a1a0e6e581a04686c3e55ffbd00072b72daa50af9388c84f2`). The heading ellipsizes, but Hotend and Heated bed are both fully visible with the simulated thermal fixture. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/temperature.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `1db7d03437a3877606ffaa77229b4254945a514459c9b54b0c0b490f644e6d79`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Hotend and Heated bed both fit above the fixed Back and Stop footer. No control was activated. JPEG SHA-256 `8f17ffea65f5c44ca005d58831bb809ef83ca97dd99b8445647cb2b65a9884ab`.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../../docs/research/screen-reviews/printer/temperature.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/temperature.yaml: # Temperature Source is `examples/interface-sets/printer/temperature.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `abdfc5fc8d49a3220aefa2cb993e66c59a68f270e3ac036419e68b7427d2fb52`). Both Hotend and Heated bed fit with the two-line title. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `767c32db15156bcb1e4e7661fa8277710165cc9655683bb2590942b469140c7e`. Both temperature destinations fit. Historical desktop Printer browser replay JPEG SHA-256 `36b28f7c6d39212514e276dbf51e44457e998f3e94149b8c77df975306acd4ed`. Both temperature destinations fit.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../../docs/research/screen-reviews/prusa/temperature.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/temperature.yaml: # Temperature Historical round browser first frame at 360×360 with the synthetic profile (JPEG `28b750e332d8ff7a1a0e6e581a04686c3e55ffbd00072b72daa50af9388c84f2`). The JPEG exactly matches the [Marlin review](../marlin/temperature.md). Both thermal entries are readable. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/temperature.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `1db7d03437a3877606ffaa77229b4254945a514459c9b54b0c0b490f644e6d79`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/temperature.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `8f17ffea65f5c44ca005d58831bb809ef83ca97dd99b8445647cb2b65a9884ab`.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../../docs/research/screen-reviews/smoothie-glcd/temperature.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/temperature.yaml: # Temperature Historical round browser first frame at 360×360 with the synthetic profile (JPEG `28b750e332d8ff7a1a0e6e581a04686c3e55ffbd00072b72daa50af9388c84f2`). The JPEG exactly matches the [Marlin review](../marlin/temperature.md). Both thermal entries are readable. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. Hotend and Heated bed labels fit with the first key hint and the footer. No control was activated. JPEG SHA-256 `1db7d03437a3877606ffaa77229b4254945a514459c9b54b0c0b490f644e6d79`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/temperature.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `8f17ffea65f5c44ca005d58831bb809ef83ca97dd99b8445647cb2b65a9884ab`.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../../docs/research/screen-reviews/universal/temperature.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/temperature.yaml: # Temperature Source is `examples/interface-sets/universal/temperature.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `abdfc5fc8d49a3220aefa2cb993e66c59a68f270e3ac036419e68b7427d2fb52`). Hotend and Heated bed fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `767c32db15156bcb1e4e7661fa8277710165cc9655683bb2590942b469140c7e`. Hotend and Heated bed links fit above the footer. Historical desktop Universal browser replay JPEG SHA-256 `36b28f7c6d39212514e276dbf51e44457e998f3e94149b8c77df975306acd4ed`. Both temperature destinations fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R25 R25-S1 actual operator navigation
Synthetic read-only browser preview printer, panel-landscape; staged YAML SHA-256 c6cfd6515199939211efd20ee8ade8a943df4051610fb37c3ee7aca388fc50e1. R25-S1-F3: Thermal menu reports both current and target.; R25-S1-F4: Same values verified.; R25-S1-F5: Visible scroll retained; unchanged thermal readings.; R25-S1-F8: Back, hotend focus restored with both values.. See docs/research/shift-notes.html#ref-R25-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S2 actual operator navigation
Synthetic read-only browser preview printer, panel-portrait; staged YAML SHA-256 c6cfd6515199939211efd20ee8ade8a943df4051610fb37c3ee7aca388fc50e1. R25-S2-F2: Temperature page shows hotend 24→0, bed 40→60.; R25-S2-F3: Same thermal hub verified.; R25-S2-F6: Return to menu, 40→60 again with bed focus.. See docs/research/shift-notes.html#ref-R25-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S3 actual operator navigation
Synthetic read-only browser preview printer, esp-square; staged YAML SHA-256 c6cfd6515199939211efd20ee8ade8a943df4051610fb37c3ee7aca388fc50e1. R25-S3-F3: Hotend 24°C without arrow, bed 22→0.; R25-S3-F4: Hub verifies target absent.; R25-S3-F7: Back restores hotend focus.. See docs/research/shift-notes.html#ref-R25-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S5 actual operator navigation
Synthetic read-only browser preview printer, wide; staged YAML SHA-256 c6cfd6515199939211efd20ee8ade8a943df4051610fb37c3ee7aca388fc50e1. R25-S5-F3: Only Hotend · no data; giant empty card.; R25-S5-F4: Verified raw T exists independently of missing mapping.. See docs/research/shift-notes.html#ref-R25-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-portrait; staged YAML SHA-256 c6cfd6515199939211efd20ee8ade8a943df4051610fb37c3ee7aca388fc50e1. R25-S7-F4: Single heated bed 22→0; very large card.; R25-S7-F5: Verified independent readings.; R25-S7-F6: Scroll frame unchanged, bed link remains.; R25-S7-F9: Back restores Heated bed focus.. See docs/research/shift-notes.html#ref-R25-S7, exact trace and actual capture. No production change or physical qualification.
