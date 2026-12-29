# Filament — screen design history

**Source:** [filament.yaml](filament.yaml) · ID `machine-v1-common-filament` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9c7773894fd9995bfef4fb41b8ef89c9186b62ae549284bc79126710002b7da3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Entry point for printer filament work, leading to preheating and extrusion override.

- Root kind: `container`.
- Component/node kinds in current source: `container` (70), `button` (63), `text` (42), `machine_request` (35), `jog` (28), `navigate` (21), `back` (7), `icon` (7), `query` (7).
- Current visible labels from authored roots (sample, not a render): `Filament`, `Measured`, `No reading`, `Reported target`, `Filament feed unavailable`, `Check controller firmware`, `Load 1 mm`, `Unload 1 mm`, `Load 5 mm`, `Unload 5 mm`, `Hotend controls`, `Print flow`, `Back`, `Stop`, `Target`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Prusa: Home > [Filament] Filament
- Marlin: Info screen > [Menu] Main > [Filament settings] Filament
- Printer: Printer dashboard > [Move] Manual movement > [Filament setup] Filament

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `shared/machine-v1/overrides/with-extruder/override-overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (7, not a reachability claim): [main.md](../../../interface-sets/marlin/main.md), [print-preflight.md](../../../interface-sets/printer/print-preflight.md), [home.md](../../../interface-sets/prusa/home.md), [main.md](../../../interface-sets/smoothie-glcd/main.md), [motion-alt.md](motion-alt.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md).

Shared body for 4 explicit aliases: [marlin/filament.yaml](../../../interface-sets/marlin/filament.md), [printer/filament.yaml](../../../interface-sets/printer/filament.md), [prusa/filament.yaml](../../../interface-sets/prusa/filament.md), [smoothie-glcd/filament.yaml](../../../interface-sets/smoothie-glcd/filament.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2342/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+52/−36).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1890/−171).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b11/examples/interface-sets/printer/filament.yaml -> shared/machine-v1/common/filament.yaml [{'shape': 'rect', 'min_width': 400, 'min_height': 180, 'max_height': 240}, {'shape': 'rect', 'min_wid
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/filament.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 186. This shared screen already has guarded Load and Unload actions for 1 and 5 mm; it does not need another filament procedure. The sample shows 24 °C measured, a legitimate 0 °C target and unsupported feed. At 800×480 four large disabled actions displace useful heater/flow links. At 360 Hotend controls is reachable on the first fold, but the 256×144 and 640×172 examples expose only the first pair fully. The current reason checks more prerequisites than the button predicates. That mismatch matters more than changing the temperature display. A general axis_jog_steps, hold button or flow slider is not an equivalent extruder operation. Proposal 1: alert · accept | n13 / n14 | Use a nonclosable small warning for blocked feed on roomy roots, substituting a short foreground reason on tiny roots. Keep n14 directly beside the verification reason when its existing query gate allows it. Put Hotend controls first among corrective links when heat is the blocker. | Makes the next available action visible instead of presenting a large disabled grid first. Proposal 2: label · accept | n13 / filament_load_1 / filament_unload_1 / filament_load_5 / filament_unload_5 | Use a foreground ready-rate label only when all n13 prerequisites agree with the four activation gates. Keep existing jog, extruder, verified and ready checks; fail closed for incompatible tool count, job and machine readiness if not already guaranteed by the host. Add distinct disabled borders. | Avoids a command that contradicts its own displayed blocker without inferring readiness from temperature. Proposal 3: temperature_view · revise | n9 / n12 | Retain the existing exact centered text unless a measured custom-view comparison improves legibility. If adopted, use independent source:custom, unit:celsius, show_target:false views with required accessible names only for known nonnull exactly representable observations from the same mapped hotend ID. Use mutually exclusive text for unmapped, wrong unit, stale age and missing data, including compact dashes. Preserve a valid target zero. | Separate custom temperature_view instances are possible, but the 800 centered values already compare well. The component accepts at most two decimals and adds padding; invalid bound values have internal fallback behavior. It cannot represent a stale age or a mismatch as its numeric value. Proposal 4: panel · accept | filament_load_1 / n21 / n22 | At 800×480 and 640×172 use a plain two-column body: equal growing Load/Unload rows on one side and visible firmware/heating/flow links on the other. On narrow roots place relevant correction links before disabled feed rows. Preserve every route and argument. | Makes active alternatives reachable sooner; trades some width from overly wide disabled buttons. Proposal 5: scroll_area · revise | filament_load_1 | Use a single labeled vertical window with the engine's verified overflow cue and fade:false, or reserve sufficient trailing clearance. Keep readiness and exits visible where practical; avoid scrolling over an active control or nesting vertical panes. | An unconditional trailing fade inside a short action viewport can obscure a consequential final row. The default scroll_area gradient does not know whether more content remains. Checks/uncertainties: Cross Marlin, printer, Prusa, Smoothie GLCD and direct entry, Pi/non-Pi, firmware verification true/false, one versus multiple tools, unknown playback and supported idle exceptions. | Check the displayed reason and actual authorization for all job exclusions, Idle, stale status, cold or unready extruder. Never infer readiness from 170 °C or a target alone. In nonactuating traces verify only E ±1/±5 at feed_rate 60 and no sends while blocked. | Verify firmware_identity query gate, heater=hotend and override=flow pushes, delayed telemetry and return. Test touch, wheel and physical reveal of all disabled/active choices at all four sizes. | The service guarantee behind jog.extruder.ready and the full containment gates are not shown. The unsupported sample does not establish enabled layout or hardware behavior.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/filament.yaml: 2.41-inch marlin/filament.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/filament.yaml: 2.41-inch printer/filament.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/filament.yaml: 2.41-inch prusa/filament.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/filament.yaml: 1.85-inch round marlin/filament.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/filament.yaml: 1.85-inch round printer/filament.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/filament.yaml: 1.85-inch round prusa/filament.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/filament.yaml: 3.49-inch bar, portrait marlin/filament.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/filament.yaml: 3.49-inch bar, portrait printer/filament.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/filament.yaml: 3.49-inch bar, portrait prusa/filament.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-28
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-28). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/filament.yaml: Filament preparation: Filament controls suppress numeric readings when the controller is disconnected or the configured output units do not match the panel. Session transcript line 24844. Filament and output panels hide numeric readings when the controller is disconnected or the configured output units do not match the panel. Before route examples/interface-sets/printer/filament.yaml · source SHA-256 85a8f29cacd1251c5859e0acbd4d9181c8ea5a8907b0337c644f919a880fb494 After route examples/interface-sets/printer/filament.yaml · source SHA-256 b5f38e9b69e17a6f7f44c710435368fb36db50984c0cfe448e7a36e6045a9762

### Historical comparison or proposal — screen-layout-trials.html #saved13
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved13). Historic evidence; reconcile actual current revision before acting.

Filament preparation: Measured and target values floated at the left. Center each pair and align the two links beneath them.

### Historical comparison or proposal — screen-layout-trials.html #saved13
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved13). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/filament.yaml: Filament preparation: Measured and target values floated at the left. Center each pair and align the two links beneath them.

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../../docs/research/screen-reviews/marlin/filament.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/filament.yaml: # Filament Historical round browser first frame at 360×360 with the synthetic profile (JPEG `858b2a70c857dbef2a42f3fb153ef68ecc108136a68b3cc9181205e83dacfda1`). Both navigation links fit. The historical title truncates and the long cold-extrusion policy note continues below the initial scroller edge. See the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/filament.md#browser-initial-256144-compact). SHA-256 `edbbbb6b9013326e4b54a1a8ae7d7b16ea8c40adbda0f05887b0851399e09e30`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/filament.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `7ed23fd7e7bfaecaee0de21e07180109cd151d3bdbb423a8a64c6f827fd86fa5`.

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../../docs/research/screen-reviews/printer/filament.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/filament.yaml: # Filament Source is `examples/interface-sets/printer/filament.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `f88d3b69e14d5552751916e08afbf2e19971f09bbcd09eae72b0dffa20e5009b`). Both navigation links fit under the two-line heading. The extruder requirement continues below the visible scroll region. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `4013ca679864565221d2c4a038a6d0e2356cecaf5f0d309c379539d66d4413ba`. Both navigation links, the load policy and subdued action fit. Historical desktop Printer browser replay JPEG SHA-256 `6f68457aca4f2e03eee9fc09c42373236310d396b2f5e84e1c011c4a8545979a`. Both preparation links, subdued action and policy explanation fit.

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../../docs/research/screen-reviews/prusa/filament.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/filament.yaml: # Filament Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7344f3349df430761496065d6afba47639a9fbf625f28926c42b83a244784697`). Both navigation links fit. The historical title truncates and the long cold-extrusion policy note continues below the initial scroller edge. See the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/filament.md#browser-initial-256144-compact). SHA-256 `edbbbb6b9013326e4b54a1a8ae7d7b16ea8c40adbda0f05887b0851399e09e30`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/filament.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `7ed23fd7e7bfaecaee0de21e07180109cd151d3bdbb423a8a64c6f827fd86fa5`.

### Existing Markdown review (recorded at earlier revision) — filament.md
Source: [filament.md](../../../../docs/research/screen-reviews/smoothie-glcd/filament.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/filament.yaml: # Filament Historical round browser first frame at 360×360 with the synthetic profile (JPEG `f24c70bbd212db4d30b4af84febee35a2ab524c34392da1d726db3755f645031`). Both navigation links fit. The historical title truncates and the long cold-extrusion policy note continues below the initial scroller edge. See the [round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 256×144 compact Both links and both guidance statements are readable. The load/unload action appears disabled, with the policy requirement fully visible above it. The fixed footer fits. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `edbbbb6b9013326e4b54a1a8ae7d7b16ea8c40adbda0f05887b0851399e09e30`. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The temperature and flow destinations, cold-extrusion advisory and subdued load/unload row fit. No control was activated. JPEG SHA-256 `7ed23fd7e7bfaecaee0de21e07180109cd151d3bdbb423a8a64c6f827fd86fa5`.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · A12/A13 manual feed and mapped hotend
18/18 passive native journeys show correct measured/target, unsupported feed blocked. Isolated V2 labels manual instructions and selected controller output in dual-tool fixture, hides both unsupported feed groups only when explicitly false; 9/9 unverified feed cases unchanged. Initial Hotend/Print flow visibility improves, 54/54 fully visible after focus, no activation. [Evidence and exact proposal](../../../../docs/research/shift-notes-iris-20261224/A12-A13-FILAMENT-MANUAL-MODE-CLOUD-20261229.json). No owner adoption or compositor review.
