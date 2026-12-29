# All tasks — screen design history

**Source:** [workspace-guide.yaml](workspace-guide.yaml) · ID `universal-small-workspace-guide` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3eb2630991054b58864646a3837281c339c3d17e622103c0d27f6366ec8c0c2f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Index of the main task areas (preparation, jobs, health, motion, observations).

- Root kind: `container`.
- Component/node kinds in current source: `button` (96), `navigate` (88), `container` (39), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `All tasks`, `Preparation library`, `Job workflow`, `Machine health`, `Motion and coordinates`, `Readings and controls`, `Back`, `Stop`, `Motion`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "round", "min_width": 320, "min_height": 320, "max_width": 479, "max_height": 479, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All tasks] All tasks

Outgoing authored navigation targets (sample): `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `preflight-center.yaml`, `job-center.yaml`, `health-center.yaml`, `coordinate-center.yaml`, `observation-center.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [extensions.md](extensions.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1149/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3597/−557).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+98/−761).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+50/−50).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+41/−53).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 459. This is five visible navigation choices, not ten: six preparation branches occupy one logical position. At 800×480 the first four look like floating lines on one surface while Readings and controls is a separate oversized strip, with unused space below. At 256×144 and 640×172 the first four are compressed and shared-surface; the 360 list already has five distinct, comparable buttons and a useful Motion abbreviation. A stateful navigation_rail or bottom_nav would imply a persistent selected workspace, unlike these ordinary push routes. Proposal 1: menu_link · revise | n9 | On 800 trial normal menu_link nodes with the original visibility expressions and events.activate pushes, explicitly override root layout height/basis and growth consistently and provide a themed surface or separators. Retain a single preparation position and use destination-matched task labels only for verified single-process routes. Keep the existing buttons where the marker or text would not fit, especially 360 and 256. Do not set current on a transient choice. | menu_link does provide a chevron and one whole-row hit, but expands to a transparent fixed 48 px row with nonwrapping ellipsized text and a 24 px icon. Simply inserting five links will neither use the 800 body evenly nor distinguish their surfaces. Proposal 2: panel · accept | n18 | Put all five visible links in one plain filling column at 800 with equal grow, usable minimum heights and small insets. Remove the anomalous large separate Readings and controls row. Preserve the 360 distinct rows, compact title and 640 rail; refit equivalent captions page-wide. | Reclaims unused height and equalizes touch priority without changing the operator's route map. Proposal 3: divider · accept | n16 | On compact shared-surface variants use small horizontal dividers between actual visible destination rows only, with normal themed contrast and no label. Do not insert separators between mutually exclusive preparation alternatives or alongside already distinct round tiles. | Separates adjacent taps without adding headings or heavy card padding. Checks/uncertainties: Compare each exclusive ready printer, CNC, laser, plotter and lathe case with hybrid, absent, loading and error profiles. Exactly one preparation action should push the correct preflight or preflight-center.yaml. | Verify Job workflow, Machine health, Motion and coordinates and Readings and controls retain their original center routes. Check Back from each and both incoming settings/More-controls histories. | Check 800 equal hit heights including Readings, compact separator contrast and no separator focus, 360 chord and 640 rail. Use swipe, wheel, physical traversal and resize to verify offscreen choices if minimum heights force scrolling. | Check profile changes during focus do not substitute a different destination on release; no navigation sends a machine request. | Only one resolved preparation branch is rendered. Actual row hit rectangles, the authored shared-surface parent and the availability of task-specific icons are not shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/workspace-guide.yaml 9 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/workspace-guide.yaml 10 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/workspace-guide.yaml 11 12.4 x 4.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/workspace-guide.yaml 10 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/workspace-guide.yaml 10 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #workspace-guide-6-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#workspace-guide-6-0). Historic evidence; reconcile actual current revision before acting.

Five destinations at a glance: Preparation library · 338 × 28 → 342 × 46 px Make Observed machine state discoverable alongside the four guide topics. On standard squares and landscape panels it currently falls below the visible list despite generous spacing. Reclaim that space with slightly shorter rows and tighter group spacing. Give the narrow portrait and small square variants larger, more consistent touch targets instead of leaving a disproportionately tall final action and empty space. Fit the short landscape list beside its existing action rail while retaining scrolling for additional conditional entries. Keep Back and Stop fixed, preserve the successful Universal Small round layout, and place the live progress value beside its label on Universal Large. Unpictured sizes, conditional entries, round-edge clearance and focus reveal require rendering checks. The narrow portrait title lacks a symbol, which needs a structural edit. Request companion frames to verify rail consistency and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../docs/research/screen-reviews/universal-small/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

# Workspace guide Historical round browser first frame at 360×360 with the synthetic profile (JPEG `fe9f228c0d7688328c2b49422c68cabe9f457eb6d8147f373953a7bf3dbd6558`). The full heading, introduction and five destinations fit through Care and inspection. Later destinations remain below the marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `cd59ba532ac75a3d95afc6d980a09e6e0577aea4866a1c2a14141cef1c9d583e` for universal-small. All eleven links fit in the full-width body. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `809ba4b2f1d86573e8a272e23d885e4f373c1674d3830f0483fc2dbf12579689` for universal-small. Opening guidance, Preparation library and Job lifecycle are visible above the scroll cue and footer. No control was activated. ### Current medium round disposition Improved and verified at 320–479 px round. Task destinations now precede the explanatory reading. The narrower Motion label retains the full accessible name. See the [render, navigation and pack evidence](../inventory/catalogue-capture-recovery.md#universal-small-medium-round-guides).

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
