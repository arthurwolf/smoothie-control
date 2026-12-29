# All tasks — screen design history

**Source:** [workspace-guide.yaml](workspace-guide.yaml) · ID `machine-v1-common-workspace-guide` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `953da2f774ff8a1af2cbb1b862c6ef06b65c5158ac259e16dcf0e4ce60b4406e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Index of the main task areas (preparation, jobs, health, motion, observations).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (40), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `All tasks`, `Preparation library`, `Job workflow`, `Machine health`, `Motion and coordinates`, `Readings and controls`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Marlin: Info screen > [Settings] Settings and information > [All tasks] All tasks
- Prusa: Home > [More controls] More controls > [All tasks] All tasks

Outgoing authored navigation targets (sample): `print-preflight.yaml`, `shared/machine-v1/jobs/workflow.yaml`, `shared/machine-v1/diagnostics/health.yaml`, `coordinate-center.yaml`, `shared/machine-v1/information/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (4, not a reachability claim): [settings.md](../../../interface-sets/marlin/settings.md), [settings.md](../../../interface-sets/printer/settings.md), [settings.md](../../../interface-sets/prusa/settings.md), [settings.md](../../../interface-sets/smoothie-glcd/settings.md).

Shared body for 4 explicit aliases: [marlin/workspace-guide.yaml](../../../interface-sets/marlin/workspace-guide.md), [printer/workspace-guide.yaml](../../../interface-sets/printer/workspace-guide.md), [prusa/workspace-guide.yaml](../../../interface-sets/prusa/workspace-guide.md), [smoothie-glcd/workspace-guide.yaml](../../../interface-sets/smoothie-glcd/workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2019/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+60/−60).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+47/−57).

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

Catalogue case 210. The 800×480 All tasks view shows four links on one surface, Job workflow indented differently, then a separate Readings and controls row intersecting the scroll boundary. All five fit the 360 list and the very shallow 256×144 list. The 640×172 bar exposes only four. These are five independent pushes, not progress stages or selectable workspace state. Proposal 1: menu_link · revise | n9–n13 | Trial normal menu_link only on measured wide cells with the required marker clearance and a themed visible surface. Preserve events.activate and exact push targets. Use ordinary fitted buttons for long labels or short roots, including the bar if needed. Rename the local preflight route only after checking each caller; align Job workflow with all peers. | menu_link has fixed 48 px height, a 24 px icon, 10 px triangle, generous insets and nonwrapping ellipsis. Five such links will not fit a single bar column, and the longest label can lose distinguishing words in narrow grid cells. Proposal 2: panel · revise | n9–n13 | Compare one stretch column of five equal-height directly growing buttons at 800 against a measured two-column 2+2+1 grid. On the bar prefer explicit paired rows at peer height and an equal-height final link. Fit Motion and coordinates in full, preserve order and avoid a disproportionately large final action. | Two columns are not the only solution at 800; the roughly 330 px usable body can accommodate five proportionate rows. A panel wrap with zero bases alone cannot guarantee two columns. Proposal 3: scroll_area · accept | All tasks | Retain or establish one fill viewport for overflow, with the title and exits outside, a trailing visual cue, and no per-button internal scrolling. Use measured target minima rather than compressing the 144p rows to force all five to fit. | Allows larger text and useful touch targets where five complete rows cannot coexist. Checks/uncertainties: Verify package-relative print-preflight.yaml and coordinate-center.yaml separately on Marlin, printer, Prusa and GLCD; preserve shared workflow, health and information overview routes. | Check complete targets, hit regions, keyboard hints and logical order at 800, 640, 360 and 256 plus selector boundaries. | Test both caller histories, offscreen focus by physical inputs, wheel and swipe scrolling, activation, Back and resize. Keep shell fixed and ensure no command on navigation. | Actual body heights and translated text widths are not supplied. Tabs and navigation_rail would introduce screen-local selection unrelated to history; carousel and pagination would unnecessarily conceal independent tasks.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/workspace-guide.yaml: 3.49-inch bar, landscape marlin/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/workspace-guide.yaml: 3.49-inch bar, landscape printer/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/workspace-guide.yaml: 3.49-inch bar, landscape prusa/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/workspace-guide.yaml: 3.49-inch bar, landscape smoothie-glcd/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/workspace-guide.yaml: 2.41-inch marlin/workspace-guide.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/workspace-guide.yaml: 2.41-inch printer/workspace-guide.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/workspace-guide.yaml: 2.41-inch prusa/workspace-guide.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/workspace-guide.yaml: 2.41-inch smoothie-glcd/workspace-guide.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/workspace-guide.yaml: 1.85-inch round marlin/workspace-guide.yaml 7 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/workspace-guide.yaml: 1.85-inch round printer/workspace-guide.yaml 7 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/workspace-guide.yaml: 1.85-inch round prusa/workspace-guide.yaml 7 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/workspace-guide.yaml: 1.85-inch round smoothie-glcd/workspace-guide.yaml 7 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/workspace-guide.yaml: 3.49-inch bar, portrait marlin/workspace-guide.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/workspace-guide.yaml: 3.49-inch bar, portrait printer/workspace-guide.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/workspace-guide.yaml: 3.49-inch bar, portrait prusa/workspace-guide.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/workspace-guide.yaml: 3.49-inch bar, portrait smoothie-glcd/workspace-guide.yaml 6 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #workspace-guide-1-7
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#workspace-guide-1-7). Historic evidence; reconcile actual current revision before acting.

Five destinations at a glance: Now fully in view — Machine health, Motion and coordinates, Observed machine state Make Observed machine state discoverable alongside the four guide topics. On standard squares and landscape panels it currently falls below the visible list despite generous spacing. Reclaim that space with slightly shorter rows and tighter group spacing. Give the narrow portrait and small square variants larger, more consistent touch targets instead of leaving a disproportionately tall final action and empty space. Fit the short landscape list beside its existing action rail while retaining scrolling for additional conditional entries. Keep Back and Stop fixed, preserve the successful Universal Small round layout, and place the live progress value beside its label on Universal Large. Unpictured sizes, conditional entries, round-edge clearance and focus reveal require rendering checks. The narrow portrait title lacks a symbol, which needs a structural edit. Request companion frames to verify rail consistency and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../../docs/research/screen-reviews/marlin/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/workspace-guide.yaml: # Workspace guide Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d6daa6dc664a3b0af78112eabb31ca2eb3488c8057e307c68f43af5c0e749822`). Preparation library and Job lifecycle fit below the readable introduction. The historical title ends after Workspace and further destinations continue beyond the scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `fdbda04bda63f0fae1e71cc7edc6ec7896bb4734ff036c72cfca269dffd9ec1c` for marlin. The operating sequence guidance and all seven destinations fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `f162418b837de5c896c6c64473a4a7db870bbceaa167af81a7ac116b4896c51d` for marlin. Opening guidance, Preparation library and Job lifecycle are visible above the scroll cue and footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../../docs/research/screen-reviews/printer/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/workspace-guide.yaml: # Workspace guide Source is `examples/interface-sets/printer/workspace-guide.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `d9c41a79bd97fe84a1e74365ab0557f9537ebf844e340cd5d07250ffacc0d27f`). The operating sequence and Preparation library fit. Job lifecycle begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `f6da8d234b6c1c27c86c4308ff2d3722305f6fcfb22b99079df2e303b0738b2c`. Guide copy and two destinations fit above the footer. Historical desktop Printer browser replay JPEG SHA-256 `64e8d8e202173fe7f3e4efb627c5fc919b91b080957863426b9b909c93319799`. The guide and seven links fit.

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../../docs/research/screen-reviews/prusa/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/workspace-guide.yaml: # Workspace guide Historical round browser first frame at 360×360 with the synthetic profile (JPEG `bcf29d8f7d391c01173c7aeb88daa78577b77a17dd777965fd2be9546eec2db4`). Preparation library and Job lifecycle fit below the readable introduction. The historical title ends after Workspace and further destinations continue beyond the scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `fdbda04bda63f0fae1e71cc7edc6ec7896bb4734ff036c72cfca269dffd9ec1c` for prusa. The operating sequence guidance and all seven destinations fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `916a7adf1332ed85e49548a67ed3ccd8c2c374be4553ab298e60b3840c421cbc` for prusa. Opening guidance, Preparation library and Job lifecycle are visible above the scroll cue and footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../../docs/research/screen-reviews/smoothie-glcd/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/workspace-guide.yaml: # Workspace guide Historical round browser first frame at 360×360 with the synthetic profile (JPEG `455696c7387185cd3f7f5c8daad82424d1404ead4b6bbd81e4e1c6f73f7511eb`). Preparation library and Job lifecycle fit below the readable introduction. The historical title ends after Workspace and further destinations continue beyond the scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `fdbda04bda63f0fae1e71cc7edc6ec7896bb4734ff036c72cfca269dffd9ec1c` for smoothie-glcd. The operating sequence guidance and all seven destinations fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e5b91e5917fc1e0860263700dd77a89cebdd0f51c0f3b69f7c6b927e27606904` for smoothie-glcd. Opening guidance, Preparation library and Job lifecycle are visible above the scroll cue and footer. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
