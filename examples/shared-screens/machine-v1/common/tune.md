# Tune job — screen design history

**Source:** [tune.yaml](tune.yaml) · ID `machine-v1-common-tune` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `71feffb4e5f321d5b896508989b1bf709e8cecab068ace08d594aa972887ec3c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Adjust a running job (feed, flow or laser overrides, temperatures, fan, live Z).

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `navigate` (63), `container` (54), `text` (18), `back` (9), `icon` (9).
- Current visible labels from authored roots (sample, not a render): `Tune job`, `Feed`, `Adjust feed %`, `Presets`, `Temperatures`, `Fan`, `Fans`, `Switches`, `Back`, `Stop`, `Tune`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 8 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"max_width": 479, "priority": 41, "shape": "round", "min_height": 320, "max_height": 479}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job

Outgoing authored navigation targets (sample): `shared/machine-v1/overrides/without-extruder/override-adjust.yaml`, `shared/machine-v1/overrides/without-extruder/override-presets.yaml`, `shared/machine-v1/common/temperature.yaml`, `shared/machine-v1/outputs/fan.yaml`, `fans.yaml`, `switches.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job.md](../../../interface-sets/cnc/job.md), [job.md](../../../interface-sets/lathe/job.md), [job.md](../../../interface-sets/plotter/job.md).

Shared body for 3 explicit aliases: [cnc/tune.yaml](../../../interface-sets/cnc/tune.md), [lathe/tune.yaml](../../../interface-sets/lathe/tune.md), [plotter/tune.yaml](../../../interface-sets/plotter/tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2946/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+491/−415).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+63/−65).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+28/−28).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 106. At 800×480 the Feed caption sits high and left of two visually merged white actions, while Temperatures and Fan each occupy a taller strip. The round view leaves a large band below Fan. At 256×144 and 640×172 the Feed pair is compact but its separate action boundaries remain weak. The actual nodes provide Feed, optional temperature and fan/switch navigation, not flow or laser controls. Do not infer those from the general description or add extrusion tasks to a lathe. Proposal 1: key_value · accept | n17; n19 | Replace the detached Feed heading and conditional combined button text with an inline foreground Feed pair. Bind the reported percentage using verified percent units, known validity and non-null value, otherwise Stale or No reading. Keep a stable Edit button with accessible Feed Edit name and the original override=feed argument. | The operator sees the actual observation independently from an edit or preset action, including when no reading exists. Proposal 2: card · revise | Feed | Use a filled card with padding:small, no title, and the Feed observation plus a stretch row stack in children. Give each Edit and Presets button its own visible themed border or raised fill and equal growth. Use a single row for the observation and action group on wide roots; preserve a compact existing container at 256 if needed. | card's header is optional but its actions slot defaults to an end-packed, nonshrinking group. Merely using the slot would not create two balanced touch targets; its extra padding can also consume compact height. Proposal 3: stack · accept | n19; n20; n21; n22; tune_fans_link; tune_switches_link | Align Edit and Presets in an equal-growth stretch row with a visible gap, with the value above on narrow displays and beside them on 800. Trial an equal-width companion row for Temperatures and Fan/Fans on 800 and the bar, adding Switches only under its original length guard. Keep the Fan/Fans alternatives mutually exclusive and use free round height for larger targets. | Recovers useful space and puts related controls on a single visual baseline rather than inflating ancillary strips. Proposal 4: scroll_area · accept | Tune job body | Use one bounded vertical viewport for genuinely overflowing groups after layout, with visible overflow affordance and fixed exits. Keep the Feed group at entry; do not add page controls. | Maintains readable hit areas and access to Switches when all branches are present. Checks/uncertainties: Check feed known zero, large supported percentages, stale, missing and incompatible units. Do not show a local preset or session draft as telemetry. | Preserve both without-extruder override pushes with override=feed. Compare CNC, lathe and plotter resolution of local fans.yaml and switches.yaml; check zero/one/many fans, profile-only fan, optional heaters and switches. | Check 800×480 and bar paired destinations, circle growth without chord loss and micro readable targets. Recheck page fit including key gutters, both themes and any hidden alternatives. | Traverse to the final link by swipe, wheel, arrows, encoder, joystick and two buttons; return and resize with valid downstream drafts intact. No machine request from this hub. | A valid reported feed unit contract, active-job presentation, downstream states and profile filtering in all callers remain unseen. Historical Tune slider, knob and bottom-sheet proposals introduce draft/commit or overlay behavior already owned by the editor; no supplied range justifies adding them here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tune.yaml: 3.49-inch bar, landscape cnc/tune.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tune.yaml: 2.41-inch cnc/tune.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tune.yaml: 2.41-inch lathe/tune.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tune.yaml: 2.41-inch plotter/tune.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tune.yaml: 1.85-inch round cnc/tune.yaml 5 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tune.yaml: 1.85-inch round lathe/tune.yaml 4 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tune.yaml: 1.85-inch round plotter/tune.yaml 4 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tune.yaml: 3.49-inch bar, portrait cnc/tune.yaml 4 9.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tune.yaml: 3.49-inch bar, portrait lathe/tune.yaml 4 9.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tune.yaml: 3.49-inch bar, portrait plotter/tune.yaml 4 9.5 x 3.7

### Historical comparison or proposal — astra-screen-design.html #tune-2-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#tune-2-1). Historic evidence; reconcile actual current revision before acting.

Give the live percentage the longer half: Now fully in view — Switches Tune job should let the operator read the current override, choose Edit or Presets, and retain immediate access to Back and Stop. The narrow portrait renders truncate the percentage despite substantial unused vertical space. Stack each action pair there with explicit vertical bases. On round displays, give the longer live-value button three fifths of the available row and tighten the card inset, retaining inline presets and scroll. On wide panels, turn each parameter into a single horizontal strip with a consistent heading column and two expanding actions, bringing more adjustments into view without reducing button height. Compact the shortest cards to expose more of the next parameter. Keep the existing landscape action rail and the normal square layouts. The Universal Large sidebar keeps its separate scroll and gains a centered state and inline progress reading. Unpictured roots and sizes remain visually unverified, particularly small circles, long translated labels, physical hints, and the largest displays. Check button surfaces separately because the allowed fields cannot add them. Request companion frames for sidebar movement, populated device and alarm fixtures, live refresh and preset-limit checks, and a Universal Large eligibility review against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../../docs/research/screen-reviews/cnc/tune.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tune.yaml: # CNC Running adjustments Historical default-theme browser replay of `tune.yaml` with the synthetic profile. The [capture matrix](browser-capture-matrix-2.md) records the 256×144, 360×360 round and 1280×720 evidence. Feed override and Extrusion flow each appear twice. The paired labels lead to distinct overview and numeric editor routes, so visual repetition makes the operator guess the destination. Both routes should have distinct captions. Round also truncates the heading. Additional themes, native rendering and physical input remain open. ## Shared generator repair The generator now calls the numeric editor links Adjust feed %, Adjust flow % and Adjust laser %. The overview links retain Feed override, Extrusion flow and Laser power scale. All 11 consumers were regenerated. A parsed comparison found exactly 102 editor link labels and their accessible equivalents changed. Targets, arguments, enabled/visible conditions and IDs stayed identical. Both routes remain independently reachable. Replay the browser qualification harness from build receipt `c9ba73d59b204e04811b52e8f43fbb1d`, swapping in the current generated `tune.yaml` for CNC, Laser and Universal. Set Preview to the synthetic capability-rich profile. All nine candidate renders had distinct button labels. In each case, focus and activate the two Feed links and confirm they arrive at the numeric editor and the overview respectively. Only navigation was exercised. The current round title comes from the separate [standard title repair](../host/round-header-fit.md). The Laser 360×360 scene PNG changed from `5a31c05f2335c97cc969846b6dedba969ca54fc55be1807e94f2f0256e5e939d` to `84a4801fc1e7028ffec04713220d3f900a913a2992a7a403f1733d60f28a8804`. All 55 packs compiled on the five target modes and passed file header and size readback, build receipt `c1eccfb6c43143be8e3011b0ddbdc444`. The other family renderings, other display modes and physical input remain open. ## Native rectangular and long-bar initial states Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings. | Viewport | Observation | PNG SHA-256 | | --- | --- | --- | | 600×450 | Both adjustment links and the footer fit. | `dec674a231250c0999712c917d1e026daadb390d38eff7ee6f51750103e8f7ba` | | 800×480 | Both adjustment links and the footer fit. | `2fcbbad2b798751e9253712fa329ca5cf6a1e53ea52ca6b397aaeeaecbac108d` | | 640×172 | Adjust feed is visible. The second link requires scrolling. | `b61c2d56ae29b1e66160b0af11c659f2785bf5921d76a778ce9b1327a99d563d` | | 172×640 | The title ellipsizes to “Running…”. Both links fit. | `ef97ac7b8fe4d6d3cc47032e365d546bffeac70f2f975b80e555a16b8a56016b` | A keyboard replay at 640×172 revealed the complete focused control. At 360×160 the bottom of the outline still clips. See the [short landscape boundary replay](../inventory/geometry-boundaries.md#focus-at-the-short-landscape-boundary) for the neighboring sizes.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../../docs/research/screen-reviews/lathe/tune.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tune.yaml: # Tune Source is `examples/interface-sets/lathe/tune.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `13a0ccabc5281e8d212930a062d9ec5b90af368a7ab45a13f7af877acd3d2096`). The historical title truncates and two links repeat Feed override. See the [shared label repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `ac4389ce1e439f7e8be961e2980e2144459651da823dfa5e5ad6d1fd2a54b3f4`. Historical labels for different override routes repeat. See the shared generator repair. Historical desktop Lathe browser replay JPEG SHA-256 `ef34a90d0a9d8612f2cf39680d207bdf21518012db846d891c2fe231d3a186b9`. Historical override labels repeat. See the shared generator repair.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../../docs/research/screen-reviews/plotter/tune.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tune.yaml: # Tune Historical round browser first frame at 360×360 with the synthetic profile (JPEG `cb06e6f0d3f75e69113074e1cac4d1e0ae90b124e1d9dbf66a2075fa3a790525`). The historical title is truncated and the feed labels repeat. See the current label repair in [Shared causes](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `aebbafb1b1e1354850127c22068d7a7c03df972537cd847a6944aa508d9d5249` for plotter. The historical menu repeats captions for different destinations. See the [shared Running adjustments repair](../cnc/tune.md). The fixed footer fits. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `bb5e54fa331ea2db4a50c72dbd46e45b64bf43686374f2cadb9f0d025e8b13b4` for plotter. The running adjustments menu repeats labels in its historical capture. The next route starts at the scroll edge above Back and Stop. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R23 R23-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 71feffb4e5f321d5b896508989b1bf709e8cecab068ace08d594aa972887ec3c. R23-S1-F3: Tune shows Feed 75% · Edit.; R23-S1-F4: Tune shows Feed 75% · Edit.; R23-S1-F7: Tune shows Feed 75% · Edit. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 71feffb4e5f321d5b896508989b1bf709e8cecab068ace08d594aa972887ec3c. R23-S2-F3: Tune shows Feed 125% · Edit.; R23-S2-F4: Tune shows Feed 125% · Edit.; R23-S2-F7: Tune shows Feed 125% · Edit. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 71feffb4e5f321d5b896508989b1bf709e8cecab068ace08d594aa972887ec3c. R23-S3-F3: Tune shows Adjust feed % without a reported value.; R23-S3-F4: Tune shows Adjust feed % without a reported value.; R23-S3-F7: Tune shows Adjust feed % without a reported value. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S4 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 71feffb4e5f321d5b896508989b1bf709e8cecab068ace08d594aa972887ec3c. R23-S4-F3: Tune shows Adjust feed % without a reported value.; R23-S4-F4: Tune shows Adjust feed % without a reported value.; R23-S4-F7: Tune shows Adjust feed % without a reported value. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S5 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 71feffb4e5f321d5b896508989b1bf709e8cecab068ace08d594aa972887ec3c. R23-S5-F3: Tune shows Feed 95% · Edit.; R23-S5-F4: Tune shows Feed 95% · Edit.; R23-S5-F7: Tune shows Feed 95% · Edit. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S5, exact trace and actual capture. No production change or physical qualification.
