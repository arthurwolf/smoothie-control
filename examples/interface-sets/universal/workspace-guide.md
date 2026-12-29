# All tasks — screen design history

**Source:** [workspace-guide.yaml](workspace-guide.yaml) · ID `universal-workspace-guide` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c70fb08b26f7c9a371f7506bb59cabe8a7c7519da5873acb4e1f755ccd9256ba` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Index of the main task areas (preparation, jobs, health, motion, observations).

- Root kind: `container`.
- Component/node kinds in current source: `button` (96), `navigate` (88), `container` (40), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `All tasks`, `Preparation library`, `Job workflow`, `Machine health`, `Motion and coordinates`, `Readings and controls`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All tasks] All tasks

Outgoing authored navigation targets (sample): `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `preflight-center.yaml`, `shared/machine-v1/jobs/workflow.yaml`, `shared/machine-v1/diagnostics/health.yaml`, `coordinate-center.yaml`, `shared/machine-v1/information/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1149/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3079/−531).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+106/−332).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+90/−90).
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

Catalogue case 511. At 800×480 the first four routes occupy one white surface, Job workflow is unusually indented, and Readings and controls sits on a separate surface at the scroll boundary. On the 360 circle and 256×144 all five names are visible; at 640×172 only four are initially visible. The fifth being below a scroll cue is not necessarily clipping. Six preparation nodes represent one conditional destination, not six menu choices. There is room to improve the wide layout without introducing stateful tabs, a drawer or an artificial five-step sequence. Proposal 1: menu_link · revise | n9–n18 | Trial normal menu_link only where measured widths accommodate each complete literal title and admitted icon; give each a themed root surface and events.activate with the original push. Keep each preparation predicate unchanged and assign the verified destination label independently to its node; retain the fallback preflight-center label. Prefer the original buttons for long, wrapped, round or micro entries. Use one consistent inset and typography for Job workflow and its peers. | menu_link expands to a 48 px nonshrinking row with 24 px icon, fixed insets, triangle and nonwrapping ellipsized literal text. A two-column conversion may lose long names, and normal links do not supply required action boundaries by themselves. Proposal 2: stack · accept | Job workflow / Machine health / Motion and coordinates / Readings and controls | Use equal-growth row stacks on 800 with the first four logical choices in two aligned rows and the final route on a measured full row. Remove Job workflow's unmatched inset. Keep one aligned column on round and 144p. Try paired rows on the bar only after measuring the two longest titles. | Makes the fifth task fully discoverable while retaining readable names and the current logical route ordering. Proposal 3: scroll_area · accept | All tasks | Use a labeled, continuous vertical fill viewport when rows overflow, with an obvious trailing cue and no internal button scrolling. Keep Back/Home/Stop separate and restore the originating route's position. | Allows access to Readings even if the two-column trial cannot fit a translation. Checks/uncertainties: Resolve printer-only, CNC-only, laser-only, plotter-only and lathe-only ready profiles, hybrid, no-role, loading and unknown. Exactly one of n9–n14 must appear, with the original target and no double navigation. | Compare the two-row wide trial with five evenly sized sequential links; reject a wider final row if it makes Readings appear unusually important or obscures a label. | At 640 measure the two longest captions before pairing. Keep fixed rail and round lower chord clear. Test 256×144 translations and all offscreen peers in the page fit. | Open the final information overview from both callers using touch, wheel, keyboard, encoder, joystick and buttons. Return and resize with restored focus/scroll; changing profile must not invoke a newly visible route. | Current root selectors, branch-specific destination titles and accessible focus on the final entry are unverified. The forced 25/35 px examples need comparison against the actual selected root.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/workspace-guide.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/workspace-guide.yaml 11 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/workspace-guide.yaml 10 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-32
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-32). Historic evidence; reconcile actual current revision before acting.

Workspace guide: Workspace guide moves Preparation library to the first actionable position on compact round hardware. Session transcript line 132262. Compact round Workspace guide puts Preparation library first, and disconnected Machine health keeps Connection near the top. Output Reference distinguishes mapping discovery and connection problems from a controller that reports no mappings. Before route examples/interface-sets/universal/workspace-guide.yaml · source SHA-256 805f269c155d3024e1d12f6613349f8e9de3a4309dee18216666cfbe04f437ab After route examples/interface-sets/universal/workspace-guide.yaml · source SHA-256 cedef29a6fbe6ccc65c3bc75045379b97ae17ae4820b5fb5ac61c9aff1656482

### Historical comparison or proposal — astra-screen-design.html #workspace-guide-0-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#workspace-guide-0-7). Historic evidence; reconcile actual current revision before acting.

Five destinations at a glance: Now fully in view — Machine health, Motion and coordinates, Observed machine state Make Observed machine state discoverable alongside the four guide topics. On standard squares and landscape panels it currently falls below the visible list despite generous spacing. Reclaim that space with slightly shorter rows and tighter group spacing. Give the narrow portrait and small square variants larger, more consistent touch targets instead of leaving a disproportionately tall final action and empty space. Fit the short landscape list beside its existing action rail while retaining scrolling for additional conditional entries. Keep Back and Stop fixed, preserve the successful Universal Small round layout, and place the live progress value beside its label on Universal Large. Unpictured sizes, conditional entries, round-edge clearance and focus reveal require rendering checks. The narrow portrait title lacks a symbol, which needs a structural edit. Request companion frames to verify rail consistency and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../docs/research/screen-reviews/universal/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

# Workspace guide Source is `examples/interface-sets/universal/workspace-guide.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `186fcf859ffbeeb21b0e38b9f1c9ba7a2c1730a3c0d6c7dd7d6a2860efee7602`). The operating sequence and Preparation library fit. Job lifecycle starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `f6da8d234b6c1c27c86c4308ff2d3722305f6fcfb22b99079df2e303b0738b2c`. Intro and two guide links fit above fixed footer. Historical desktop Universal browser replay JPEG SHA-256 `f9f4ad59b298e112f7fc8af19b5cf25927c539fcf28e2926c3720f07df887615`. Guide sections fit through Plot Reference, with more below the scroll edge.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
