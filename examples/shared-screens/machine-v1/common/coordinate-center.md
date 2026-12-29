# Motion and coordinates — screen design history

**Source:** [coordinate-center.yaml](coordinate-center.yaml) · ID `machine-v1-common-coordinate-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f56a9a46d9df91fe2782f294b84383301ca512aa4ce69842fb2dfe4e092b5b32` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu grouping everything about positioning, such as jogging, homing, axis readings, work coordinates and Z offset.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (43), `back` (8), `text` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Motion and coordinates`, `Jog X`, `Reference`, `Axis positions`, `Select work system`, `Home Z offset`, `Back`, `Stop`, `Work system`, `Motion`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates
- Marlin: Info screen > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/axis-info.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `z-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [workspace-guide.md](../../../interface-sets/cnc/workspace-guide.md), [workspace-guide.md](workspace-guide.md).

Shared body for 4 explicit aliases: [cnc/coordinate-center.yaml](../../../interface-sets/cnc/coordinate-center.md), [marlin/coordinate-center.yaml](../../../interface-sets/marlin/coordinate-center.md), [printer/coordinate-center.yaml](../../../interface-sets/printer/coordinate-center.md), [prusa/coordinate-center.yaml](../../../interface-sets/prusa/coordinate-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2212/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+37/−37).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+96/−23).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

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

Catalogue case 52. The five existing links already work visually as a direct task menu at 800×480, with centered icon-caption groups in a two-plus-two-plus-one grid. The circle's single-column five-row arrangement is readable and fits above the exits. At 256×144 the Work system caption ends in an ellipsis because Axis positions receives disproportionate width. The 640×172 three-plus-two layout uses the available height but leaves its content small and start-aligned. These are navigation choices, not jog, reference or work-system commands. Proposal 1: stack · accept | n9 | Use a small-gap row stack for the compact Axis positions/Work system peers with equal growing children, zero basis and measured minimum widths. Fit the full Work system caption with its icon; allow a wider cell or wrapped label instead of ellipsis. Retain the two-plus-two-plus-one 800 layout, single round list and three-plus-two bar; center icon and label together in tall bar cells. Reflow from visible children with Jog X absent. | Recovers the missing 144p destination name and improves bar readability without reducing navigation to icons. Checks/uncertainties: Apply the compact peer-width correction to the resolved Work system node by stable ID and variant, noting that n8 is also used for Axis positions in other roots. Use explicit row stacks with small gaps, measured minima, grow 1 and basis 0, and wrap or redistribute rather than clip a distinguishing word. | Check all four consuming families, X present/absent, mapped IDs, pure-lathe radial caption versus hybrid profiles and any shorter root. Hidden Jog X must leave no vacant focus stop or misleading enlarged Reference action. | At 640×172 center icon-caption groups as a unit, preserving the title and right exit rail. Check page button fitting against the longest translations and physical key gutters. Keep the complete 360 list and 800 grid as controls. | Verify each push remains exactly as authored: shared jog-axis.yaml with axis=x, homing.yaml, axis-info.yaml, work-offset.yaml and family-local z-offset.yaml. Check family-specific resolution and one Back return to the initiating menu. | Exercise touch, mouse, keyboard arrows, encoder, joystick and buttons through every visible choice; preserve focus and scroll after return and resize. No navigation action should issue a machine request. Stop still pushes its separate shared route. | Do not substitute menu_link, segmented_control, tabs or a dropdown: the menu_link's fixed 48 px row and ellipsis do not solve 144p, and the other controls obscure independent destinations or introduce false selection state. | The hidden-X configuration, family-specific offset destinations, resolved compact root and actual key gutter sizes are not demonstrated. No evidence warrants adding axes or extra motion controls.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-center.yaml: 2.41-inch cnc/coordinate-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-center.yaml: 2.41-inch marlin/coordinate-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-center.yaml: 2.41-inch printer/coordinate-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-center.yaml: 2.41-inch prusa/coordinate-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-center.yaml: 1.85-inch round cnc/coordinate-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-center.yaml: 1.85-inch round marlin/coordinate-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-center.yaml: 1.85-inch round printer/coordinate-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-center.yaml: 1.85-inch round prusa/coordinate-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-center.yaml: 3.49-inch bar, portrait cnc/coordinate-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-center.yaml: 3.49-inch bar, portrait marlin/coordinate-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-center.yaml: 3.49-inch bar, portrait printer/coordinate-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-center.yaml: 3.49-inch bar, portrait prusa/coordinate-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s19
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s19). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-center.yaml: Motion and coordinates: A crosshair identifies the coordinate menu. The jog arrows, ruler and target below it distinguish movement, readings and work offsets.

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../../docs/research/screen-reviews/cnc/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-center.yaml: # CNC Coordinate Center Reviewed the default-theme browser start frame at 256×144, 360×360 round and 1280×720 from the synthetic controller fixture. The compact contact sheet scales the 384×216 harness JPEG to target dimensions. Round and landscape were checked in scaled previews. See the [capture matrix](browser-capture-matrix.md) for the scene hash and reproduction. All five motion and coordinate destinations fit above the footer. Round truncates the title and the marker intersects Work origin. Landscape keeps the five destinations visible. Alternate theme, scrolled, focused and native states remain open where applicable. See the [shared cause ledger](../shared-causes.md) for the overflow marker.

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../../docs/research/screen-reviews/marlin/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-center.yaml: # Marlin coordinate center ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/coordinate-center.md). SHA-256 `6e653421556344c91d131ae181d975aea3ce3300eeab8319020abd874a661d14`. Alternate states and interactions need separate evidence. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The header truncates at “Motion and…”. The first three navigation labels fit, and the scroll cue sits above the fixed footer. See the [shared round title work](../host/round-header-fit.md). No control was activated. JPEG SHA-256 `4991541fa3c75edbd45fd202ef24d53e89b171d52ece585144ba35d26d1f18b7`. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/coordinate-center.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `97658e36f3e22709e3c44c93c6673767d98fe35568191144b09009f48ee09c30`.

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../../docs/research/screen-reviews/printer/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-center.yaml: # Printer coordinate center ## Browser initial 256×144 All five destination labels fit above the fixed footer. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `5cc588a1e0f5e937cae27136eb1c6305370843658cce40f54acaca80e1b5e57e`. ## Browser initial 1280×720 desktop All five navigation items fit. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `e07eba1fee08c7d8ac7a2525290063b1ca355898a8548290e9083ccc8b9f03a9`. ## Browser initial 360×360 round The two-line title is complete. Three links fit initially and the remaining links are scrollable. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `02ff4c7b93581432fb2b252642b565365002e18b8253e67c38b7866504b32e13`.

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../../docs/research/screen-reviews/prusa/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-center.yaml: # Prusa coordinate center ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/coordinate-center.md). SHA-256 `6e653421556344c91d131ae181d975aea3ce3300eeab8319020abd874a661d14`. Alternate states and interactions need separate evidence. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/coordinate-center.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `97658e36f3e22709e3c44c93c6673767d98fe35568191144b09009f48ee09c30`. ### Historical Prusa round initial view 360×360 browser viewport. The title truncates. Jog increments, Machine reference and Coordinate systems fit. Exact JPEG SHA-256 `2f9e5447866855d90b396d150ac88ba955c34045306453516721f8be7b33249a` for prusa. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
