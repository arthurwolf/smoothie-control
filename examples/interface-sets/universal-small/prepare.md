# Prepare machine — screen design history

**Source:** [prepare.yaml](prepare.yaml) · ID `universal-small-prepare` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bd14c0f0e73cafd50032aa1fa4eb3212a755cc5d32a4b5a7effbc89c493e3687` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu before a job (homing, movement, temperature, filament, calibration, origin, tool).

- Root kind: `container`.
- Component/node kinds in current source: `button` (112), `navigate` (105), `container` (70), `text` (14), `back` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Prepare machine`, `Machine type not detected`, `Detect machine`, `Preparation`, `Reference`, `Move axes`, `Tool selection`, `Temperature`, `Filament`, `Bed / calibration`, `Work origin`, `Back`, `Stop`, `Prepare`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine

Outgoing authored navigation targets (sample): `discovery.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `preflight-center.yaml`, `homing.yaml`, `motion.yaml`, `tools.yaml`, `temperature.yaml`, `filament.yaml`, `leveling.yaml`, `work-offset.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [extensions.md](extensions.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+930/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4361/−293).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+259/−1129).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+33/−33).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+85/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+273/−14).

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

Catalogue case 437. The rendered printer-oriented example shows only one generic Preparation entry above Reference, Move axes, Temperature, Filament, Bed / calibration and Work origin. At 800×480 seven complete full-width links are visible; the 360 version also fits them, with a taller initial row. The 256×144 and 640×172 roots show four complete rows and a partial following row, consistent with a scrolling list. Source facts reveal six different possible Preparation targets with identical text, not evidence that all six appear together. The most useful repair is identifying the actual destination. A static accordion or list of configurable entries would compromise conditional visibility or introduce an extra interaction. Proposal 1: panel · accept | Preparation / Reference / Move axes / n26–n30 | Use a plain wrapping panel with stretched equal peers, small inset and gaps. Try two columns at 640×172 and 800×480; retain a measured single column on round and micro unless two labels fit. Base layout on final visible children. Resolve per-root Preparation actions to Print preparation, Milling preparation, Laser preparation, Drawing preparation, Turning preparation or Preparation library as appropriate, using specific symbols. Recheck pinned 11/14 sizing against page-wide peers. | Improves first-view access and distinguishes the library from a direct task without eliminating guarded alternatives. Proposal 2: scroll_area · revise | Prepare machine | Keep the current vertical viewport if it fully reveals focused items. Otherwise use one labeled fill scroll_area with nonshrinking natural-height row stacks or explicitly measured non-scrolling content, not a nested growing clip panel. Reserve exit geometry and ensure the continuation affordance does not obscure Work origin. | A filling panel inside scroll_area can inherit zero basis and clip its own content; a wrapping row with overflow:scroll would scroll in the wrong direction. The existing views already show scroll cues. Proposal 3: alert · revise | prepare-machine-unknown / prepare-detect | Use a small nonclosable alert with concise status-specific text under the exact nonready predicate. Attach events.action with the existing discovery.yaml push only if the resulting Detect machine control fits; otherwise retain the separate sized button beside the message. Do not hide unrelated routes or alter role filtering. | The small alert's action is placed below the message and lacks a guaranteed touch height. Undetected, loading and error must follow verified profile status values. Checks/uncertainties: Trace conditional parents for n7/n10/n13/n16/n19 and n22 or compact n21 before relabeling; cross-check targets and IDs independently on each root. Verify library versus direct preparation, printer-only, machining, hybrid, unknown and residual profile flags. | Check tool capability OR spindle, temperature extruder OR heated bed, filament extruder and bed/calibration printer. All links remain navigation only, including Reference and Work origin. | Compare wide two-column access versus the existing complete list, compact 11/14 overrides, translated labels and 360 chords. Traverse offscreen entries by swipe, wheel, encoder, keyboard, joystick and buttons, return and resize with retained focus. | The enclosing conditions selecting a single preparation destination, actual nonready presentation and complete scroll geometry are not supplied. Do not infer a missing capability from this fixture or remove the library route solely by caption.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/prepare.yaml 12 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/prepare.yaml 14 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/prepare.yaml 14 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/prepare.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/prepare.yaml 14 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — prepare.md
Source: [prepare.md](../../../docs/research/screen-reviews/universal-small/prepare.md). Historic evidence; reconcile actual current revision before acting.

# Prepare machine ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark and synthetic connected controller. Guided preparation, its explanation, Reference axes and Move axes are fully readable. The scroll marker signals more content above the fixed Back and Stop actions. This initial view verifies placement only. No machine action was used. Capture SHA-256 `44257f55f7cde485e6dda4d7bab53dcdf814aa371b4514b97f7e2e924e0a97a5`. Round browser initial frame at 360×360 (JPEG `558185ae0990871ab74985260f10629ad60489cc0f53966e2abb73164988d55e`). The heading fits with compact typography. Guided preparation and the visible movement links fit; Back and Stop are visible. This capture predates the shared title and scroll-indicator repairs. ## Browser initial 1280×720 desktop The compact typography remains active in this historical desktop display. All eight preparation links and both footer controls fit, with substantial unused width around the centered menu. Verify the size profile in a current render before changing density. Interaction was outside this visual pass. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `1bf3dc6367f3bf133f4f87f42bd3225377c294ebcbf7050c59b6aa8777b9fdf4`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
