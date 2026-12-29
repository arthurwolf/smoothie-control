# Prepare machine — screen design history

**Source:** [prepare.yaml](prepare.yaml) · ID `universal-large-prepare` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b0083ec38d71e2689108a69b5b0e1ca5f7b8ea89ac7e6bb2d2f918e456acfab4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu before a job (homing, movement, temperature, filament, calibration, origin, tool).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (34), `button` (32), `container` (26), `text` (10), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Prepare machine`, `Machine type not detected`, `Detect machine`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Preparation`, `Reference`, `Move axes`, `Tool selection`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine

Outgoing authored navigation targets (sample): `discovery.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `preflight-center.yaml`, `homing.yaml`, `tools.yaml`, `temperature.yaml`, `filament.yaml`, `leveling.yaml`, `work-offset.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [extensions.md](extensions.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1487/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4970/−428).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+91/−4808).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+87/−57).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+22/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+113/−9).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-09 · Agent report (not independent verification), Claude 959b3cc0-6075-4b02-8bfc-a0dfb63d9a3e item 3cc1ff91-fdaf-447e-8561-138f934ba367: - **Failure 2:** "Universal Large Move axes at 172 × 640" passes at HEAD and fails now. The "Move axes" button on `universal-large/prepare.yaml` is laid out at x=298 with width 0 in a 172-wide viewport, so focusing it does nothing. I haven't found the cause. It could come from the frame migration, my earlier tasks, or how the narrow variant is chosen. It's recorded in plan section 5 as an open item to re-check during Tasks 15 and 18.
- 2026-12-09 · Session input (authorship unverified), Claude 959b3cc0-6075-4b02-8bfc-a0dfb63d9a3e item 80620bf5-4398-44e1-b02c-867fbfbec66a: - (b) "Universal Large Move axes at 172 × 640 (rect) ... X identifier linear" is a regression. The Prepare "Move axes" button is laid out at x=298, width 0, in a 172-wide viewport, so focus is ignored. HEAD passes. Cause unisolated (frame migration vs earlier simplification tasks vs narrow-variant selection of `universal-large/prepare.yaml`). It is recorded as an item for the Task 15/18 re-trace.
- 2026-12-09 · Session input (authorship unverified), Claude 959b3cc0-6075-4b02-8bfc-a0dfb63d9a3e item a758e5bd-b4be-43fc-b4c4-d176fd30d81e: - Open (test 214): (a) "Reference axes / Z identifier" is pre-existing at HEAD. (b) "Universal Large Move axes at 172 × 640 (rect) ... X identifier linear" is a regression: the Prepare "Move axes" button is laid out at x=298, width 0 in a 172-wide viewport, so focus is ignored. HEAD passes. Cause unisolated (frame migration vs. earlier simplification tasks vs. narrow-variant selection of `universal-large/prepare.yaml`). Recorded as an open item for the Task 15/18 re-trace.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 347. Prepare machine shows seven complete aligned destinations at 800×480, including a generic Preparation entry, Reference, Move axes, Temperature, Filament, Bed / calibration and Work origin. At 360 Temperature reaches the scroll edge; at 640×172 only Preparation fits, and the micro viewport starts with status. Source lists several identically titled direct preparation links and an unconditional library link, but the screenshot does not establish that they ever coexist. Tool selection is conditional and absent from the example. The next action is navigation, not automatic preparation. Proposal 1: panel · revise | n23 / n26 / n29 / n32 / n35 / n38 / n40–n46 | Resolve conditional parent and actual target per root. Name the direct print/milling/laser/drawing/turning preflight links by process, and preflight-center.yaml Preparation library. Keep Reference or Reference axes consistent with homing.yaml. Preserve control order, the tool-or-spindle guard, the extruder-or-bed thermal guard, extruder-only Filament and printer-only calibration. Trial measured wrapping peers on short roots, keeping the readable wide list if it wins. | Renaming Reference to Homing would diverge from the supplied Reference axes destination. Identical node captions do not prove duplicate rendered actions, and the compact node IDs refer to different roles across roots. Proposal 2: alert · accept | prepare-machine-unknown / prepare-detect | Use a nonclosable local alert with short bound waiting/error copy and Detect machine action pushing discovery.yaml under the original non-ready guard. Do not infer a transport failure or hide independent safe links. | Pairs detection failure with its correction instead of an unexplained absence of operation links. Proposal 3: scroll_area · accept | Work origin | Keep filtered preparation content in one vertical viewport with an overflow affordance and fixed exits. On constrained fallback layouts show the first task before ancillary workspace facts. | Enables complete traversal to Work origin while retaining readable rows. Checks/uncertainties: Compare all selected variants for single-role, mixed, missing, error and changing profiles; ensure no duplicated Preparation action and no residual gaps after filtering. Check tool capability and spindle evidence independently. | Check Detect machine only pushes discovery.yaml. Inspect exact routes for Reference, Move axes, Tool selection, Temperature, Filament, Bed/calibration and Work origin, preserving all guards and absence of direct requests. | Verify compact 16/23 pins against longest revised captions, working wide clearance, round chord and final link reveal by touch, wheel, keys, rotary, joystick and buttons; restore position on Back and resize. | Evaluate existing safe one-destination shortcuts through preparation library without removing this multi-task menu. Audit 800×600, 1024×600 and larger rectangular eligibility. | The provided facts omit parent selectors and the populated tool variant. Historical multiselect and dropdown homing proposals would hide existing navigation or imply unsupported combined actions; neither belongs here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/prepare.yaml 14 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/prepare.yaml 14 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/prepare.yaml 14 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/prepare.yaml 18 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/prepare.yaml 18 52.9 x 5.4

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-18
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-18). Historic evidence; reconcile actual current revision before acting.

Prepare machine: The Universal Prepare menu offers tool selection from the controller capability, even when the profile has no spindle. Session transcript line 32262. Prepare on Universal interfaces offers Tool selection when the controller supports tool changes, including machines without a spindle. Before route examples/interface-sets/universal-large/prepare.yaml · source SHA-256 6327b07980354c21748287dd672e08231e1f6c651c9cb32df5977da63a34a07a After route examples/interface-sets/universal-large/prepare.yaml · source SHA-256 e5a8d0ec4e61388f794832e90e0a927eceaa977c1681f81cc53cadd4e7315a6f

### Historical comparison or proposal — astra-screen-design.html #prepare-7-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#prepare-7-0). Historic evidence; reconcile actual current revision before acting.

Give the preparation choices the space: Now fully in view — Settings, Settings, Work origin · Fixed workspace rail Make choosing the next preparation operation the dominant task. Reduce oversized selector surrounds so more destinations are readable before scrolling, especially the clipped Temperature row on round displays. Equalize peer action heights and let portrait actions expand into the unused space above Back and Stop. Keep the existing horizontal bar rails, compact Universal Small layouts and fixed exits. On Universal Large, compact the status rail and pair Progress (%) with its value horizontally while preserving job filename space. The proposed dimensions need rendering checks for conditional selectors, long labels, focus reveal, unpictured compact roots and the largest displays. Request companion frames to verify rail consistency across destinations and a Universal Large size-policy check against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../docs/research/screen-reviews/universal-large/prepare.md). Historic evidence; reconcile actual current revision before acting.

# Prepare machine ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark and synthetic connected controller. Guided preparation, its explanation, Reference axes and Move axes are fully readable. The scroll marker signals more content above the fixed Back and Stop actions. This initial view verifies placement only. No machine action was used. Capture SHA-256 `08df145f7dd3f5eaff2ff468746ba8f1bd6d4074b86d747cf738509e878ea97e`. Round browser initial frame at 360×360 (JPEG `d4534faee8f15e6bfdbf24bef0aa58b7083288bd8332f68dc33e48ddbd2de3d2`). The historical heading is shortened to Prepare…. Guided preparation and the visible movement links fit. A lower scroll indicator touches the visible Move axes label. This capture predates the shared title and scroll-indicator repairs. ## Browser initial 1280×720 desktop The sidebar and guided preparation body are visually distinct. All seven destinations below Guided preparation fit, and the fixed footer stays clear. Interaction was outside this visual pass. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `30cb0562d050b74dd6c2a3b79977455fadbd06cd602db5f1f0275ba437240f75`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
