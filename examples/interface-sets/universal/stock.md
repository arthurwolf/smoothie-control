# Stock and workholding — screen design history

**Source:** [stock.yaml](stock.yaml) · ID `universal-stock` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f89fad0f345982e8cfc29c616d36214c43735d36b28e68378f4650b923bb0683` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of stock and workholding setup for a milling job.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (43), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Stock and workholding`, `Homing`, `Tools`, `Work origin`, `Probe`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Stock setup`, `Stock`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- No route found: no on-screen link in the current interface leads here.

Outgoing authored navigation targets (sample): `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1158/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3266/−352).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+489/−2389).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−39).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+61/−15).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+32/−18).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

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

Catalogue case 506. The Stock and workholding preview is navigational and has no documented inbound on-screen route. At 800×480 Homing, Tools, Work origin and Probe form a balanced 2×2 grid, but the full-width Choose file row is left-aligned unlike its peers. The 360 round list fits all five names and icons comfortably. The 256×144 grid and 640×172 three-plus-two layout also expose all five with fixed exits; the latter uses space efficiently. These are independent setup routes, not evidence of a mandatory order, stock dimensions or workholding measurements. Historical textarea and wizard ideas have no corresponding data or workflow here. Proposal 1: stack · revise | Homing / Tools / Work origin / Probe / Choose file | Leave the route unpublished until the actual Universal milling-preparation, saved shortcut and direct-entry consumers are reconciled. If retained, center the folder and Choose file together on the 800 row. Preserve the measured circle, micro grid and three-plus-two bar. Use stretch stacks only where filtering Probe otherwise leaves a hole, with grow:1, basis:0 and measured minima for visible peers. Preserve all original push targets and the probe predicate. | The isolated page cannot establish a new milling-preparation link or demonstrate that it adds a unique decision. An equal-growth rewrite across every root would disturb already successful layouts. Proposal 2: scroll_area · accept | Stock and workholding | Provide a vertical fill body for overflowing variants only, with all setup rows in logical order, no nested vertical controls and fixed exits. Keep the ordinary five-choice layout fully visible when it fits. | Preserves current efficient layouts while avoiding unusably compressed or ellipsized translated buttons. Checks/uncertainties: Compare the five routes with milling-preflight and existing Universal setup destinations, including returned stack depth, scope and any caller-owned state; do not silently remove a saved destination. | Check Probe on/off and changing profiles at 800×480, 360 round, 256×144 and 640×172. Refit the pinned 18/26, 16/23 and 12/14 variants against translations and hint gutters. | Verify Homing, Tools, Work origin and Probe only navigate; Choose file passes file_mode:pick and never starts a job. Confirm Stop still pushes the established stop route. | Exercise touch, wheel, encoder, buttons, joystick and keyboard traversal, including any genuine overflow, return and resize. | Actual reachability beyond direct entry, machine filtering at callers, and translated or no-Probe renders are unknown. No evidence supports adding a new route merely to expose this file.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/stock.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/stock.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/stock.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #stock-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#stock-0-0). Historic evidence; reconcile actual current revision before acting.

Five setup choices in one glance: Now fully in view — Programs Make Programs fully visible alongside the other four stock setup destinations on the 360 × 360 square and 800 × 480 large panel. Tighten list spacing before reducing touch heights. On tall portrait displays, let the five choices share the unused space above Back and Stop. Center icon-label pairs on broad landscape tiles so Programs reads as a deliberate full-width destination. Keep the compact square, round, 144p and landscape rail layouts unchanged. The unpictured short rectangular variants retain scrolling, with smaller minimum rows on the standard versions to accommodate the 180-pixel lower bound. The unpictured small round and large fallback layouts remain unverified. Check large-interface eligibility separately against the requested threshold above 800 × 600, particularly the compact 600 × 450 and 640 × 480 consumers. Companion destination frames are needed to verify rail consistency. The large panel's job status and progress bindings remain untouched.

### Historical comparison or proposal — astra-screen-design.html #stock-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#stock-0-4). Historic evidence; reconcile actual current revision before acting.

Five setup choices in one glance: Work origin · 166 × 60 → 166 × 112 px Make Programs fully visible alongside the other four stock setup destinations on the 360 × 360 square and 800 × 480 large panel. Tighten list spacing before reducing touch heights. On tall portrait displays, let the five choices share the unused space above Back and Stop. Center icon-label pairs on broad landscape tiles so Programs reads as a deliberate full-width destination. Keep the compact square, round, 144p and landscape rail layouts unchanged. The unpictured short rectangular variants retain scrolling, with smaller minimum rows on the standard versions to accommodate the 180-pixel lower bound. The unpictured small round and large fallback layouts remain unverified. Check large-interface eligibility separately against the requested threshold above 800 × 600, particularly the compact 600 × 450 and 640 × 480 consumers. Companion destination frames are needed to verify rail consistency. The large panel's job status and progress bindings remain untouched.

### Historical comparison or proposal — astra-screen-design.html #stock-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#stock-0-2). Historic evidence; reconcile actual current revision before acting.

Five setup choices in one glance: Layout changes · text align Make Programs fully visible alongside the other four stock setup destinations on the 360 × 360 square and 800 × 480 large panel. Tighten list spacing before reducing touch heights. On tall portrait displays, let the five choices share the unused space above Back and Stop. Center icon-label pairs on broad landscape tiles so Programs reads as a deliberate full-width destination. Keep the compact square, round, 144p and landscape rail layouts unchanged. The unpictured short rectangular variants retain scrolling, with smaller minimum rows on the standard versions to accommodate the 180-pixel lower bound. The unpictured small round and large fallback layouts remain unverified. Check large-interface eligibility separately against the requested threshold above 800 × 600, particularly the compact 600 × 450 and 640 × 480 consumers. Companion destination frames are needed to verify rail consistency. The large panel's job status and progress bindings remain untouched.

### Existing Markdown review (recorded at earlier revision) — stock.md
Source: [stock.md](../../../docs/research/screen-reviews/universal/stock.md). Historic evidence; reconcile actual current revision before acting.

# Stock Source is `examples/interface-sets/universal/stock.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `4857510db732e15d4fc79cecf2c096b52b7d9eb30a49f4334fa21f4869c71444`). Reference machine, Choose tool and Set work origin fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `0666ad287b9edcb79d14fe5a6635dd652c3066c573f31ce61fb61f8f831a9a29`. Five setup links fit above the fixed footer. Historical desktop Universal browser replay JPEG SHA-256 `be07ec6e31fd711db0d091c4c7ba3e85f42eb60f89dd60d6209fb0fe4cdbe3e5`. All five stock and workholding destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
