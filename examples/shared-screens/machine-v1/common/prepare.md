# Prepare machine — screen design history

**Source:** [prepare.yaml](prepare.yaml) · ID `machine-v1-common-prepare` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `72f6f2e5effb5c9263a783430fee528a3a3036f7530ca979d1a3f7f85a96d858` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu before a job (homing, movement, temperature, filament, calibration, origin, tool).

- Root kind: `container`.
- Component/node kinds in current source: `button` (88), `navigate` (80), `container` (40), `text` (16), `back` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Prepare machine`, `Machine type not detected`, `Detect machine`, `Preparation`, `Reference`, `Move axes`, `Temperature`, `Filament`, `Bed / calibration`, `Work origin`, `Tool selection`, `Back`, `Stop`, `Prepare`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Prusa: Home > [More controls] More controls > [All preparation] Prepare machine
- Smoothie GLCD: Watch > [Menu] Main menu > [Prepare] Prepare machine

Outgoing authored navigation targets (sample): `discovery.yaml`, `print-preflight.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/common/motion-alt.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/common/filament.yaml`, `shared/machine-v1/common/leveling.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [main.md](../../../interface-sets/smoothie-glcd/main.md).

Shared body for 4 explicit aliases: [marlin/prepare.yaml](../../../interface-sets/marlin/prepare.md), [printer/prepare.yaml](../../../interface-sets/printer/prepare.md), [prusa/prepare.yaml](../../../interface-sets/prusa/prepare.md), [smoothie-glcd/prepare.yaml](../../../interface-sets/smoothie-glcd/prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2737/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+79/−67).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+121/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+312/−16).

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

Catalogue case 201. The 800×480 page shows only Preparation, Reference, Move axes, Temperature and Filament despite wide empty strips; Bed/calibration, Work origin and Tool selection are below. On 360, 256×144 and 640×172 the first four links are complete and the following edge signals scrolling. This is a menu of independent preparations with a conditional profile-remediation route, not an ordered workflow. Proposal 1: panel · revise | n7–n15 preparation links | Use a two-column arrangement on 800 and 640 with equal growing peers inside measured rows or adequately sized wrapping children. Give the wrapping content natural height inside one vertical viewport. Preserve the ordered links, extruder-or-bed temperature rule and extruder-only filament rule, removing empty rows. Verify each local print-preflight.yaml before adopting Print preparation, and match Reference to the actual homing destination. Refit pinned peer sizes while retaining single-column compact lists. | Zero-basis children in one wrapping panel need measured minimums or explicit rows to force two columns; a panel also defaults to clip. The local print-preflight destination can differ by host. Proposal 2: scroll_area · accept | Move axes / Tool selection | Use one vertical fill viewport for the full filtered sequence where it exceeds the body; retain the current shell and make overflow apparent with a trailing cue. Do not scroll each column separately. Preserve target minima rather than shrinking micro rows. | Makes the last tools discoverable without paging or sacrificing navigation. Proposal 3: alert · revise | prepare-machine-unknown / prepare-detect | Use a titleless, small, nonclosable tonal alert with bound configuration-specific text and action_text:Detect machine, events.action pushing discovery.yaml, under the original non-ready condition. Place it at the start of the continuous body where it cannot fit externally; keep the standalone labeled action if its usable hit region otherwise shrinks. | The alert template places its action below the message even at small size. A fixed external warning could consume most of the micro body. Checks/uncertainties: Compare all eight ordered pushes at each root on Marlin, printer, Prusa and GLCD, including local discovery and preflight resolution. | Exercise profile loading, error, unknown, ready, bed-only, extruder-only, both and neither; preserve focus safely when conditional controls disappear. | Check 640×172 with four rows and the fixed rail, 360 chords, and 144p long labels. Traverse to Tool selection by swipe, wheel, rotary, joystick and buttons, then return and resize. | Confirm no homing, movement, thermal request or automatic discovery from navigation. | The actual selected layout roots and full local preflight aliases are not supplied for every caller. Historical heading and stack proposals suit grouping, but tabs, stepper, wizard and checkbox would wrongly suggest ordered or completed prerequisites.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/prepare.yaml: 3.49-inch bar, landscape marlin/prepare.yaml 8 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/prepare.yaml: 3.49-inch bar, landscape printer/prepare.yaml 8 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/prepare.yaml: 3.49-inch bar, landscape prusa/prepare.yaml 8 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/prepare.yaml: 3.49-inch bar, landscape smoothie-glcd/prepare.yaml 6 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/prepare.yaml: 2.41-inch marlin/prepare.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/prepare.yaml: 2.41-inch printer/prepare.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/prepare.yaml: 2.41-inch prusa/prepare.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/prepare.yaml: 2.41-inch smoothie-glcd/prepare.yaml 8 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/prepare.yaml: 1.85-inch round marlin/prepare.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/prepare.yaml: 1.85-inch round printer/prepare.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/prepare.yaml: 1.85-inch round prusa/prepare.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/prepare.yaml: 1.85-inch round smoothie-glcd/prepare.yaml 8 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/prepare.yaml: 3.49-inch bar, portrait marlin/prepare.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/prepare.yaml: 3.49-inch bar, portrait printer/prepare.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/prepare.yaml: 3.49-inch bar, portrait prusa/prepare.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/prepare.yaml: 3.49-inch bar, portrait smoothie-glcd/prepare.yaml 3 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #prepare-1-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#prepare-1-1). Historic evidence; reconcile actual current revision before acting.

Give the preparation choices the space: Now fully in view — Temperature, Filament Make choosing the next preparation operation the dominant task. Reduce oversized selector surrounds so more destinations are readable before scrolling, especially the clipped Temperature row on round displays. Equalize peer action heights and let portrait actions expand into the unused space above Back and Stop. Keep the existing horizontal bar rails, compact Universal Small layouts and fixed exits. On Universal Large, compact the status rail and pair Progress (%) with its value horizontally while preserving job filename space. The proposed dimensions need rendering checks for conditional selectors, long labels, focus reveal, unpictured compact roots and the largest displays. Request companion frames to verify rail consistency across destinations and a Universal Large size-policy check against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-154a772b8b3638856dddd947
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-154a772b8b3638856dddd947). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/prepare.yaml: Preparation list hides its continuation cue: prepare.yaml → shared/machine-v1/common/prepare.yaml · synthetic-connected-idle-v1 Observed: Preparation, Reference, Move axes, Temperature and Filament are visible; a tiny clipped down cue at the very bottom suggests more content. The labels and hit targets are otherwise readable. Recommendation: Reserve a dedicated scroll affordance above the fixed footer; group navigation by prerequisite versus inspect-only actions, without inventing required steps. Component candidate: None. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-154a772b8b3638856dddd947
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-154a772b8b3638856dddd947). Historic evidence; reconcile actual current revision before acting.

Preparation list hides its continuation cue: prepare.yaml → shared/machine-v1/common/prepare.yaml · synthetic-connected-idle-v1 Observed: Preparation, Reference, Move axes, Temperature and Filament are visible; a tiny clipped down cue at the very bottom suggests more content. The labels and hit targets are otherwise readable. Recommendation: Reserve a dedicated scroll affordance above the fixed footer; group navigation by prerequisite versus inspect-only actions, without inventing required steps. Component candidate: None. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../../docs/research/screen-reviews/marlin/prepare.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/prepare.yaml: # Prepare machine ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark and synthetic connected controller. Guided preparation, its explanation, Reference axes and Move axes are fully readable. The scroll marker signals more content above the fixed Back and Stop actions. This initial view verifies placement only. No machine action was used. Capture SHA-256 `17c6b7be0207ce1312dee6d9a51cc256d2e638d187d3e9ccb42242f3cd23035f`. Round browser initial frame at 360×360 (JPEG `4981dd97f13f2a78b7d44e5aef1c0709a2d05c1a7ae2f1943873435683dadb38`). The historical heading is shortened to Prepare…. Guided preparation and the visible movement links fit. A lower scroll indicator touches the visible Move axes label. This capture predates the shared title and scroll-indicator repairs. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4c494edf2f544a63c7a324fdd988527a1f8b0ce8a5c34d231b724f2bb16ca84f` for marlin. Guided preparation, its advisory and all seven preparation destinations fit. No control was activated.

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../../docs/research/screen-reviews/printer/prepare.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/prepare.yaml: # Prepare Source is `examples/interface-sets/printer/prepare.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `528d53db4c9c0d128350a23b35799ceee3e580d333e4290afe94a527a9567e10`). Guided preparation and Reference axes fit. Move axes begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `2fe415575927f40951694e4a33ac98da6667e953ea06190f6d2a7067fd7cfb49`. Guided preparation, Reference axes and Move axes fit. Historical desktop Printer browser replay JPEG SHA-256 `618b2b6a6c08eafab0c206cdba83daebd3a6057505ccdcfbe21a25229952a3c2`. The guided card and all seven setup links fit.

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../../docs/research/screen-reviews/prusa/prepare.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/prepare.yaml: # Prepare machine ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark and synthetic connected controller. Guided preparation, its explanation, Reference axes and Move axes are fully readable. The scroll marker signals more content above the fixed Back and Stop actions. This initial view verifies placement only. No machine action was used. Capture SHA-256 `a628040048eac760665f8a2f713a8a063206b6e0cf2f0477ca447e42c2ddc21a`. Round browser initial frame at 360×360 (JPEG `daf867550e5d3539625fdca64efd6e48ff146c945ad158e6a46ef7c232c63936`). The historical heading is shortened to Prepare…. Guided preparation and the visible movement links fit. A lower scroll indicator touches the visible Move axes label. This capture predates the shared title and scroll-indicator repairs. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4c494edf2f544a63c7a324fdd988527a1f8b0ce8a5c34d231b724f2bb16ca84f` for prusa. Guided preparation, its advisory and all seven preparation destinations fit. No control was activated.

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../../docs/research/screen-reviews/smoothie-glcd/prepare.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/prepare.yaml: # Prepare machine ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark and synthetic connected controller. Guided preparation, its explanation, Reference axes and Move axes are fully readable. The scroll marker signals more content above the fixed Back and Stop actions. This initial view verifies placement only. No machine action was used. Capture SHA-256 `fa8a55396ca8c9256d82f5218da4801f72ed723121d21561c67641eec5e5e6a5`. Round browser initial frame at 360×360 (JPEG `4567bb1d032607623eb7d59c76a1eaf2d70104e8d2cdebb1a5256b460c04c1ab`). The historical heading is shortened to Prepare…. Guided preparation and the visible movement links fit. A lower scroll indicator touches the visible Move axes label. This capture predates the shared title and scroll-indicator repairs. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4c494edf2f544a63c7a324fdd988527a1f8b0ce8a5c34d231b724f2bb16ca84f` for smoothie-glcd. Guided preparation, its advisory and all seven preparation destinations fit. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R25 R25-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-portrait; staged YAML SHA-256 72f6f2e5effb5c9263a783430fee528a3a3036f7530ca979d1a3f7f85a96d858. R25-S7-F3: Prepare shows Temperature and no filament link.; R25-S7-F10: Back restores Temperature focus.. See docs/research/shift-notes.html#ref-R25-S7, exact trace and actual capture. No production change or physical qualification.
