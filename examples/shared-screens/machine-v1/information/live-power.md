# Power observations — screen design history

**Source:** [live-power.yaml](live-power.yaml) · ID `machine-v1-information-live-power` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The controller's power state, voltage and current.

- Root kind: `container`.
- Component/node kinds in current source: `container` (73), `text` (53), `button` (24), `back` (8), `machine_request` (8), `navigate` (8), `refresh_status` (8), `icon` (7), `card` (3), `stat` (2).
- Current visible labels from authored roots (sample, not a render): `Power observations`, `Refresh`, `Refresh observations`, `Power state`, `concat(text(machine.power.state ?? "No reading"), "")`, `Voltage (V)`, `Current (A)`, `Back`, `Stop`, `Power`, `concat(text(machine.power.state ?? "—"), "")`, `Volts`.
- Addressable binding references (sample): `concat(text(machine.power.state ?? "No reading"), "")`, `machine.power.voltage.value`, `machine.power.current.value`, `concat(text(machine.power.state ?? "—"), "")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Power] Power observations

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [overview.md](../diagnostics/overview.md).

Shared body for 9 explicit aliases: [cnc/live-power.yaml](../../../interface-sets/cnc/live-power.md), [laser/live-power.yaml](../../../interface-sets/laser/live-power.md), [lathe/live-power.yaml](../../../interface-sets/lathe/live-power.md), [marlin/live-power.yaml](../../../interface-sets/marlin/live-power.md), [plotter/live-power.yaml](../../../interface-sets/plotter/live-power.md), [printer/live-power.yaml](../../../interface-sets/printer/live-power.md), [prusa/live-power.yaml](../../../interface-sets/prusa/live-power.md), [smoothie-glcd/live-power.yaml](../../../interface-sets/smoothie-glcd/live-power.md), [universal/live-power.yaml](../../../interface-sets/universal/live-power.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2889/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+34/−151).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+75/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+8/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+291/−172).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/information/live-power.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 78. At 800×480 the three outlined cards make Power state, Voltage (V) and Current (A) more prominent than the values. The 360 layout sensibly gives Current a full second row; the 640×172 bar fits three readable groups, and 256×144 uses compact inline dashes. The simulated absence of all readings must not be represented as supply Off. Existing supply_voltage and supply_current stats already handle exact two-decimal observations in some roots. The historical power_status and meter proposals fail here: no supply thresholds or trustworthy range are supplied, and power_status would use raw fallbacks and a green lamp by default. Proposal 1: stat · accept | supply_voltage and supply_current; Voltage (V) and Current (A) compact variants | Use centered small stats on the bar and round roots when measured to fit, with V/A and decimals 2, no trend. Reuse each exact known-unit, non-null, lossless rounding guard independently. Preserve the full-precision text path for values not representable at two decimals. On 800×480 reduce caption emphasis and keep numeric boxes stable across updates. | Makes valid readings easier to scan than card titles without pretending to know healthy supply thresholds. Proposal 2: label · revise | n9/n12/n15 compact fallback; n13/n16 stale branches | Keep compact bound text where its alignment matters, using No data when space demands and Stale plus age only when observation time is positive and not in the future. Permit the full stale line or a separate readable age where required. Use Voltage and Current as visible captions when valid values include V and A. Preserve the Power state binding separately and all manual refresh feedback. | A label replacement can lose the existing centered compact value alignment. The stale text can exceed the current one-line ellipsis, and labels already repeating V/A should not duplicate the units in a valid reading. Checks/uncertainties: For every root render known 0 V/0 A, signed values, exact one/two-decimal readings, higher precision, wrong units and mixed availability. Confirm one and only one stat or fallback for each channel. | Use stat align:center, decimals:2, unit:V or A, no delta or trend. Measure expanded row including the 4 px gap, unit, theme font and caption; keep exact text instead on compact widths that cannot accommodate it. | Check stale versus missing observation times, explicit power Off with positive/absent measurements and unchanged source precision. No inferred healthy supply, wattage, thresholds or fabricated ranges. | Compare light/dark and translated labels across all nine host aliases. Verify Refresh dispatches only the original refresh_status, pending/no reply/not sent remain distinct, and Back/Home/Stop work with touch, encoder, joystick, keyboard and buttons. | No valid power data, actual supply specification, native-font measurements or supported automatic observation cadence is supplied.

### Historical comparison or proposal — component-adoption-gallery.html #view11
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#view11). Historic evidence; reconcile actual current revision before acting.

Power: Voltage and current keep their units and validity checks.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-power.yaml: 3.49-inch bar, landscape cnc/live-power.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-power.yaml: 3.49-inch bar, landscape laser/live-power.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-power.yaml: 3.49-inch bar, landscape lathe/live-power.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-power.yaml: 3.49-inch bar, landscape marlin/live-power.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-power.yaml: 3.49-inch bar, landscape plotter/live-power.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-power.yaml: 3.49-inch bar, landscape printer/live-power.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-power.yaml: 3.49-inch bar, landscape prusa/live-power.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-power.yaml: 3.49-inch bar, landscape smoothie-glcd/live-power.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-power.yaml: 3.49-inch bar, landscape universal/live-power.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-power.yaml: 2.41-inch cnc/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-power.yaml: 2.41-inch laser/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-power.yaml: 2.41-inch lathe/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-power.yaml: 2.41-inch marlin/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-power.yaml: 2.41-inch plotter/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-power.yaml: 2.41-inch printer/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-power.yaml: 2.41-inch prusa/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-power.yaml: 2.41-inch smoothie-glcd/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-power.yaml: 2.41-inch universal/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-power.yaml: 1.85-inch round cnc/live-power.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-power.yaml: 1.85-inch round laser/live-power.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-power.yaml: 1.85-inch round lathe/live-power.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-power.yaml: 1.85-inch round marlin/live-power.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-power.yaml: 1.85-inch round plotter/live-power.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-power.yaml: 1.85-inch round printer/live-power.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-power.yaml: 1.85-inch round prusa/live-power.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-power.yaml: 1.85-inch round smoothie-glcd/live-power.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-power.yaml: 1.85-inch round universal/live-power.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-power.yaml: 3.49-inch bar, portrait cnc/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-power.yaml: 3.49-inch bar, portrait laser/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-power.yaml: 3.49-inch bar, portrait lathe/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-power.yaml: 3.49-inch bar, portrait marlin/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-power.yaml: 3.49-inch bar, portrait plotter/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-power.yaml: 3.49-inch bar, portrait printer/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-power.yaml: 3.49-inch bar, portrait prusa/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-power.yaml: 3.49-inch bar, portrait smoothie-glcd/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-power.yaml: 3.49-inch bar, portrait universal/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #live-power-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-power-0-3). Historic evidence; reconcile actual current revision before acting.

Three instruments, one power check: Layout changes · basis, direction, gap, grow, max height, min height, text align, text role Center each reading beneath its label so State, Voltage and Current form a coherent instrument cluster. On the narrow portrait bar, give each reading its own full-width tile to protect signed values and units, using the otherwise empty vertical space. On landscape bars, let the readings occupy the unused height beneath Refresh. Keep the compact footer, round boundaries, scrolling and large navigation rail intact. The unpictured short and small-round variants receive alignment only. Populated readings, refresh capability, rail movement between destinations and the missing portrait title symbol need separate verification. Review Universal Large eligibility on compact panels against the requested threshold above 800 × 600. The unavailable state wording and progress percentage placement require changes outside the permitted fields.

### Historical comparison or proposal — astra-screen-design.html #live-power-0-7
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-power-0-7). Historic evidence; reconcile actual current revision before acting.

Three instruments, one power check: Layout changes · icon stack, max height, text align Center each reading beneath its label so State, Voltage and Current form a coherent instrument cluster. On the narrow portrait bar, give each reading its own full-width tile to protect signed values and units, using the otherwise empty vertical space. On landscape bars, let the readings occupy the unused height beneath Refresh. Keep the compact footer, round boundaries, scrolling and large navigation rail intact. The unpictured short and small-round variants receive alignment only. Populated readings, refresh capability, rail movement between destinations and the missing portrait title symbol need separate verification. Review Universal Large eligibility on compact panels against the requested threshold above 800 × 600. The unavailable state wording and progress percentage placement require changes outside the permitted fields.

### Historical comparison or proposal — astra-screen-design.html #live-power-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-power-0-2). Historic evidence; reconcile actual current revision before acting.

Three instruments, one power check: Layout changes · icon stack, max height, text align Center each reading beneath its label so State, Voltage and Current form a coherent instrument cluster. On the narrow portrait bar, give each reading its own full-width tile to protect signed values and units, using the otherwise empty vertical space. On landscape bars, let the readings occupy the unused height beneath Refresh. Keep the compact footer, round boundaries, scrolling and large navigation rail intact. The unpictured short and small-round variants receive alignment only. Populated readings, refresh capability, rail movement between destinations and the missing portrait title symbol need separate verification. Review Universal Large eligibility on compact panels against the requested threshold above 800 × 600. The unavailable state wording and progress percentage placement require changes outside the permitted fields.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../../docs/research/screen-reviews/cnc/live-power.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-power.yaml: # CNC — Live power The browser qualification capture for `examples/interface-sets/cnc/live-power.yaml` uses the loopback controller fixture and the 360×360 round panel preset. The retained scene is a 540×541 JPEG at the harness capture scale. Build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `1b81d4de98a313c6c6580071082ac6d9b149fc202f8164642b30925dd099bd4e`. The heading renders as “Power…” and the first card repeats “Power”. Missing voltage reads “— V”, which is harder to distinguish from a measured value than the plain dash used by State. The scroll indicator overlays the partially visible Current card. Compare other missing-value measures before changing formatting. This is the initial browser frame only. Native panel pixels, alternate geometry, themes, preview capability states, scrolling and physical input remain pending. ## Additional browser sizes Compact shows the full title and the top of the two metrics. Wide confirms both “— V” and “— A” missing-value forms. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`. - 144p original scene JPEG SHA-256 `07c7e06ddf0b53b46f152a5bbe419736dba37df9b24c7dcd19fc0b57d0ac96f9` - 720p original scene JPEG SHA-256 `98fe04dbae1211b6b2e20e74fa48fed28a83edd1af6fece40114ab99b52d11ec` The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-1.md) was also inspected at logical panel size. The historical heading ellipsizes and repeats on the first card. Missing voltage displays a dash with a unit and the current card begins at the scroll marker. JPEG SHA-256 `9cf51e54a48e84ae986b39a6f8d34f05072b7f8b354bd34c7a5575a42c83c8ca`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../../docs/research/screen-reviews/laser/live-power.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-power.yaml: # Live power The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `1a6c70389f807fba3be6013d8678d4cb4cfe32ebbf898d2111c0e90b8774cbe8` | [Reviewed frame](../prusa/live-power.md) | Historical 720p browser replay JPEG SHA-256 `3078682b557bc9c880ab9e698bde05795b05ee9d36615795a21d5dc4ba8ae120` for laser. The initial viewport is byte-identical to the frame documented in the [marlin live-power review](../marlin/live-power.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `3ade03e27519350671ef2f78b9c19de63787d51122c2f6a3c2110b1558bc2ae5`. Host-reported power guidance fits. State and Voltage begin at the scroll edge. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../../docs/research/screen-reviews/lathe/live-power.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-power.yaml: # Live power Source is `examples/interface-sets/lathe/live-power.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `28ce885263146376e2201aafe8a69cb17ad05704eda3a585f3d3652231192f92`). The historical title truncates. The Power explanation and missing State and Voltage fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `d12670658e976ba22365a792f2d73f361f8a7dfd1c77a1bffd8c91f99cd1f333`. The opening power observation fits. State and Voltage start at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `c2a3d4fe8d7fdb766fdbbb5b273bd27dbfbf44238e5a772aa9965a7952eba718`. Power readings and Refresh fit. Missing readings retain their units. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../../docs/research/screen-reviews/marlin/live-power.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-power.yaml: # Power observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `c3a1aab338c4967a30c192294ec6cead6270903de746f0b94d534e9cdffe116b`). The no-switching guidance and State and Voltage labels fit. The readings start below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `51a753fb4549d7062beb68028a0006a613b02e7965bcad92679fbaa65ce686a8`). The old heading ellipsizes, but Power and the observation-only guidance fit. State and Voltage placeholders are visible. Current continues below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-power.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `3078682b557bc9c880ab9e698bde05795b05ee9d36615795a21d5dc4ba8ae120`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../../docs/research/screen-reviews/plotter/live-power.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-power.yaml: # Power observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `d31f3224ef8267458a931684939117f6169fb10f37653f1d78bb43f14ccbc240`). The no-switching guidance and State and Voltage labels fit. The readings start below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `daafee6e9c870240fa0dab0a9696c0d60e7a8e8cbd80769234e1250374af5bce`). The old heading ellipsizes, but Power and the observation-only guidance fit. State and Voltage placeholders are visible. Current continues below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-power.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `3078682b557bc9c880ab9e698bde05795b05ee9d36615795a21d5dc4ba8ae120`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../../docs/research/screen-reviews/printer/live-power.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-power.yaml: # Live power Source is `examples/interface-sets/printer/live-power.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `d5ff8dada22b797cc73e0e077e4ce1c3758747f6b7fe389f72eec93761041323`). The two-line title, Power explanation and missing State and Voltage fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `c7f84b5f92171f396a42778f9b9a12c1c49bb2ce7ac5cfd1c22f57c03f16a8c7`. The power observation explanation fits. State and Voltage start at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `0c9a9863aba6f8b4de18bc5e462967b577cfda0299cf46578c14c5798aaaf2ee`. Power readings and Refresh fit. Missing readings retain their units. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../../docs/research/screen-reviews/prusa/live-power.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-power.yaml: # Power observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `414a85ebb441d8ca6d5414eb0f973a8909766bedc07c9b301d7710a5f3e53371`). The no-switching guidance and State and Voltage labels fit. The readings start below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `1a6c70389f807fba3be6013d8678d4cb4cfe32ebbf898d2111c0e90b8774cbe8`). The old heading ellipsizes, but Power and the observation-only guidance fit. State and Voltage placeholders are visible. Current continues below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-power.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `3078682b557bc9c880ab9e698bde05795b05ee9d36615795a21d5dc4ba8ae120`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../../docs/research/screen-reviews/smoothie-glcd/live-power.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-power.yaml: # Power observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `414a85ebb441d8ca6d5414eb0f973a8909766bedc07c9b301d7710a5f3e53371`). The no-switching guidance and State and Voltage labels fit. The readings start below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `a5b74ec220fc5de8eccff08dd4eb2ad90f56c87fc0ea146fa66dd191a7e93e28`). The old heading ellipsizes, but Power and the observation-only guidance fit. State and Voltage placeholders are visible. Current continues below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The unreported state, voltage and current values and Refresh observations fit. No control was activated. JPEG SHA-256 `3078682b557bc9c880ab9e698bde05795b05ee9d36615795a21d5dc4ba8ae120`. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../../docs/research/screen-reviews/universal/live-power.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-power.yaml: # Live power Source is `examples/interface-sets/universal/live-power.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `5b51cf3a266efc86eaf160d863d8be143815a2bfcfd87fe840fe4659d593eedf`). The power explanation, unknown state and missing voltage fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `2889e1ec05be00494aa412e72d2daaea156cf980ab69de36cdaaafe63bd561fc`. Power guidance fits. State and Voltage start at the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `0c9a9863aba6f8b4de18bc5e462967b577cfda0299cf46578c14c5798aaaf2ee`. Power observation placeholders and Refresh fit. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S2 actual operator navigation
Read-only synthetic cnc, 1440p; staged YAML SHA-256 06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a. R14-S2-F4: Power state, voltage and current explicitly show No reading; Refresh was not invoked.. See docs/research/shift-notes.html#ref-R14-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S1 actual operator navigation
Read-only synthetic cnc, panel-portrait; staged YAML SHA-256 06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a. R15-S1-F4: Power observations shows three No reading cards.; R15-S1-F5: Refresh is visibly available immediately before clicking.; R15-S1-F6: After click, label is Not sent; no pending transition was observed.; R15-S1-F7: Endpoint remains the same negative-control state.. See docs/research/shift-notes.html#ref-R15-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S14 actual operator navigation
Read-only synthetic cnc, panel-portrait; staged YAML SHA-256 06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a. R15-S14-F4: Power shows three absent readings.; R15-S14-F5: Refresh before click.; R15-S14-F6: Refresh regains its label with focus after verified response; no unsupported power values invented.. See docs/research/shift-notes.html#ref-R15-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R26 astra-77-2: isolated comparison
Only passive bound text wrapping, max-lines and measured text roles. Exact nodes, layouts, data bindings, guards, all navigation/typed events, and wording retained; no change to data validity or machine behavior. 3/3 matching static pairs. Round original displays unknown power state, Stale voltage and No reading current; candidate smaller with no fit gain. Pre-existing clipped Stop label remains. Fixture current unit A is not accepted by existing formatter, so signed current fit not validated. Bar all existing observations already fit; candidate shrinks text. Keep original; signed current not validated. Wide original more readable; candidate shrinks readings without addressing any clipping. Current No reading is an existing formatter result, not proof of signed current rendering. No production change or workflow approval. Baseline `06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a`; draft `1301bd1fa9187d762361f161962842b4f2fe2d4af0471ca0780dbad659b4886c`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r26-astra-77-2).

### 2026-12-25 · R24 R24-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a. R24-S3-F5: Power state clipped to No re…; voltage and current explicitly No reading.; R24-S3-F6: Same power screen readback verified without interpreting missing data as zero.. See docs/research/shift-notes.html#ref-R24-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S10 actual operator navigation
Synthetic read-only browser preview lathe, wide; staged YAML SHA-256 06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a. R24-S10-F5: All three power observations explicitly No reading; no inferred physical power. Wide layout leaves blank area below cards.; R24-S10-F6: All three power observations explicitly No reading; no inferred physical power. Verified.. See docs/research/shift-notes.html#ref-R24-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S11 actual operator navigation
Synthetic read-only browser preview laser, small-panel; staged YAML SHA-256 06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a. R24-S11-F5: All three power observations explicitly No reading; no inferred physical power. Compact screen has readable No reading values.; R24-S11-F6: All three power observations explicitly No reading; no inferred physical power. Verified.. See docs/research/shift-notes.html#ref-R24-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S14 actual operator navigation
Synthetic read-only browser preview lathe, long-bar-portrait; staged YAML SHA-256 06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a. R24-S14-F5: All three power observations explicitly No reading; no inferred physical power. Tall narrow arrangement stacks power cards, all readings visible.; R24-S14-F6: All three power observations explicitly No reading; no inferred physical power. Verified.. See docs/research/shift-notes.html#ref-R24-S14, exact trace and actual capture. No production change or physical qualification.
