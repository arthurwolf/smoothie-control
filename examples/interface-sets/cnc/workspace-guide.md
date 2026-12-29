# All tasks — screen design history

**Source:** [workspace-guide.yaml](workspace-guide.yaml) · ID `cnc-workspace-guide` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `aa92e754a848d448a5af2557f12de11cac86919dc42bb8a47d2f4935b513c2cd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Index of the main task areas (preparation, jobs, health, motion, observations).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (40), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `All tasks`, `Preparation library`, `Job workflow`, `Machine health`, `Motion and coordinates`, `Readings and controls`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- CNC operating modes > [Settings] Settings and information > [All tasks] All tasks
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All tasks] All tasks

Outgoing authored navigation targets (sample): `milling-preflight.yaml`, `shared/machine-v1/jobs/workflow.yaml`, `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/coordinate-center.yaml`, `shared/machine-v1/information/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1146/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1563/−550).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+75/−221).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+60/−60).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+47/−57).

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

Catalogue case 108. The 800×480 All tasks view visibly indents Job workflow and Readings and controls differently from the other destinations. The first four share an undifferentiated white surface; the fifth meets the scroll boundary above the footer. The circle shows all five in a narrow column and micro fits five very short rows. On 640×172 four are visible and the fifth requires scrolling. This is a flat task index, not a sequence or a currently selected sidebar. Proposal 1: menu_link · accept | n9–n13 | Trial normal menu_link entries on the rectangular 800 root with the existing destination icons, consistently aligned labels and activation bound to each original push. Do not mark a current section on this index. Keep ordinary labeled buttons on 256 and round if the triangle compromises Motion and coordinates or Readings and controls. Give every row a discernible themed boundary. | Clarifies that entries open task areas and corrects the inconsistent first-four grouping without changing navigation semantics. Proposal 2: panel · revise | All tasks destination body | Compare a five-row, consistent-inset normal menu_link list against explicit row stacks inside a plain panel: Preparation library/Job workflow, Machine health/Motion and coordinates, then Readings and controls. Set the paired children to equal grow, basis 0 and measured minimum width. Use a matching full final row without excessive height. Retain the plain button list on constrained chords and switch to one vertical overflow owner if needed. | The proposed two-column layout and menu_link trial are competing alternatives. panel's wrapping layout does not automatically establish equal tracks or a spanning final item, and a 48px menu_link row may constrain the bar. Proposal 3: scroll_area · accept | Readings and controls; All tasks body | Give the body one bounded vertical scrolling owner only where content exceeds the available height. Use a clear continuation affordance, reveal the complete focused row and retain fixed exits. Do not center overflowing content or scroll the surrounding host. | Guarantees access to the fifth task when a compact layout cannot fit it without shrinking controls. Checks/uncertainties: Check the five original pushes: milling-preflight.yaml, shared jobs/workflow, diagnostics/health, common/coordinate-center and information/overview. No command or implicit task completion on selection. | Measure full target counts, common label sizes and icon alignment at 800×480 and 640×172. A normal menu_link reserves a 24px icon, two 10px gaps, trailing 10px marker and horizontal padding; ensure the longest caption survives. | Check 360 round and 256×144 with translations and physical key badges, touch row boundaries, wheel and encoder/joystick/two-button focus reveal through the last entry. | Return from each destination and then Back through both Settings and More controls histories, preserving selection and scroll. | Only the initial list is shown. The fifth row's end-of-scroll reachability is not established. The five authored destinations are fixed; empty and singleton tests are viewport stress tests, not demonstrated operating states.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/workspace-guide.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/workspace-guide.yaml 7 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/workspace-guide.yaml 6 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #workspace-guide-2-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#workspace-guide-2-7). Historic evidence; reconcile actual current revision before acting.

Five destinations at a glance: Now fully in view — Machine health, Motion and coordinates, Observed machine state Make Observed machine state discoverable alongside the four guide topics. On standard squares and landscape panels it currently falls below the visible list despite generous spacing. Reclaim that space with slightly shorter rows and tighter group spacing. Give the narrow portrait and small square variants larger, more consistent touch targets instead of leaving a disproportionately tall final action and empty space. Fit the short landscape list beside its existing action rail while retaining scrolling for additional conditional entries. Keep Back and Stop fixed, preserve the successful Universal Small round layout, and place the live progress value beside its label on Universal Large. Unpictured sizes, conditional entries, round-edge clearance and focus reveal require rendering checks. The narrow portrait title lacks a symbol, which needs a structural edit. Request companion frames to verify rail consistency and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../docs/research/screen-reviews/cnc/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

# CNC Workspace guide Historical initial browser replay of `workspace-guide.yaml` with the synthetic CNC profile and default theme. The [capture matrix](browser-capture-matrix-2.md) records the original scenes at 256×144, 360×360 round and 1280×720. The initial guide and first links are readable. The old compact indicator overlaps Machine health and the round indicator touches Job lifecycle. Landscape exposes all destinations. No coordinate or machine action was activated. Other themes, native rendering and physical input remain open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R21 R21-S12 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 aa92e754a848d448a5af2557f12de11cac86919dc42bb8a47d2f4935b513c2cd. R21-S12-F4: All tasks with Preparation library.; R21-S12-F7: Back to task library.. See docs/research/shift-notes.html#ref-R21-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 aa92e754a848d448a5af2557f12de11cac86919dc42bb8a47d2f4935b513c2cd. R25-S13-F4: All tasks lists Job workflow.; R25-S13-F7: Back focus restored to Job workflow.. See docs/research/shift-notes.html#ref-R25-S13, exact trace and actual capture. No production change or physical qualification.
