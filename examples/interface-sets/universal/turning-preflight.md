# Turning preparation — screen design history

**Source:** [turning-preflight.yaml](turning-preflight.yaml) · ID `universal-turning-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6034c11744188e4d56bc9afa8001b65cd2ff6136f7143eba04001de2e3c5b5fd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a lathe job, covering setup, tool, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (40), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Turning preparation`, `Machine type not detected`, `Detect machine`, `Turning setup`, `Tool selection`, `Select work system`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Work system`, `Lathe prep`, `Turning prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Turning preparation
- Machine dashboard > [Tasks] Choose operation > [Turning] Turning preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Turning preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `turning.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1533/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2845/−698).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+499/−2250).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+49/−32).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+14/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+357/−31).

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

Catalogue case 509. Turning preparation already works visually as a menu in the shown ready fixture. At 800×480 all four tiles have centered stacked icons and captions. The circle uses legible inline rows with a two-line title. The 256×144 and 640×172 roots contrast centered upper tiles with left-aligned lower Work system and Choose file; this is the principal visible inconsistency. The shorter bar label Turning prep and fixed right rail fit. No screenshot establishes the not-ready or nonlathe layout. The page owns last_preparation context, so even a temporarily reduced link set is not a trivial bypass candidate. A wizard, progress_steps or checklist would imply progress not reported by the controller. Proposal 1: stack · accept | Turning setup / Tool selection / Work system / Choose file | Use two measured equal-growth row stacks on the rectangular roots. On the bar center both lower icon-caption groups as units and compare stacked versus inline common fitting; at 144p retain inline lower labels only if required for safe fit, but align them consistently. Keep four inline rows within the circle and the existing large centered grid. Redistribute visible peers when lathe is false. | Removes an unintended hierarchy between the upper and lower tasks without reducing hit areas or introducing mandatory steps. Proposal 2: alert · revise | prepare-machine-unknown / prepare-detect | Keep the existing status != ready condition and discovery.yaml push. For a verified error show a small nonclosable warning with bound short reason; use neutral wrapping status while loading or unresolved. Place the notice and Detect machine together at the beginning of the continuous body. Do not hide other valid links or create a lathe flag from detection navigation. | The supplied not-ready condition includes loading, unknown and error, not a confirmed failed detection. A small alert adds at least 36 px plus a separately necessary Detect machine target, substantial on 144p. Proposal 3: scroll_area · accept | Turning preparation | Use a single labeled vertical body when the alert and choices exceed measured height, retaining the fixed shell and ready-state grid where it fits. | Avoids losing the final file choice in a not-ready compact layout. Checks/uncertainties: Compare direct Tasks, Choose operation and All tasks/Preparation library entry, including ready lathe, hybrid, nonlathe, unknown, loading and error transitions. | Confirm the exact last_preparation expression retains lathe, session_id and connection_epoch at its existing lifecycle point. Do not overwrite state merely on redraw or infer setup completion. | Check all four pushes: turning.yaml remains lathe-gated, tools and work-offset open their original shared destinations, controller-files receives file_mode:pick. No setup command on navigation. | At 640 and 256 compare common fitting of both lower rows, including 11/22 px pins, long translations and physical hints. On round inspect the last row and bottom chord. | Exercise touch and directional/rotary traversal to initially offscreen choices and back, including profile change during focus and resize. | The lifecycle owner of the session write, full parent predicates, caller history and unsupported-state geometry are not visible in the extracts.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/turning-preflight.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/turning-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/turning-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #turning-preflight-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#turning-preflight-0-4). Historic evidence; reconcile actual current revision before acting.

Give the longest preparation step room to breathe: Work coordinate system · 125 × 53 → 150 × 53 px Turning preparation is a four-way choice with Back and Stop always available. On the 256 × 144 display, give Work coordinate system more width by borrowing from Programs, and stack the icons consistently across the four tiles. On the narrow portrait display, use smaller lettering for the truncated coordinate label while keeping its full-height target. Center the four choices on the long landscape bar without changing its action rail. On both Universal Large roots, center the state and put the progress value beside its percentage label to free vertical space for navigation. Preserve the already readable square, round and normal panel layouts. The unpictured short rectangular and small round roots lack evidence for further changes, and the small round and narrow portrait headers lack a symbol that presentation edits cannot add. Verify label fit, round edges, hidden controls and rail continuity with companion frames. Check Universal Large eligibility separately against the requested threshold above 800 × 600 rather than the current 600 × 400 generator minimum. Unpictured sizes and live states remain unverified.

### Historical comparison or proposal — astra-screen-design.html #turning-preflight-0-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#turning-preflight-0-7). Historic evidence; reconcile actual current revision before acting.

Give the longest preparation step room to breathe: Layout changes · icon stack, text align Turning preparation is a four-way choice with Back and Stop always available. On the 256 × 144 display, give Work coordinate system more width by borrowing from Programs, and stack the icons consistently across the four tiles. On the narrow portrait display, use smaller lettering for the truncated coordinate label while keeping its full-height target. Center the four choices on the long landscape bar without changing its action rail. On both Universal Large roots, center the state and put the progress value beside its percentage label to free vertical space for navigation. Preserve the already readable square, round and normal panel layouts. The unpictured short rectangular and small round roots lack evidence for further changes, and the small round and narrow portrait headers lack a symbol that presentation edits cannot add. Verify label fit, round edges, hidden controls and rail continuity with companion frames. Check Universal Large eligibility separately against the requested threshold above 800 × 600 rather than the current 600 × 400 generator minimum. Unpictured sizes and live states remain unverified.

### Historical comparison or proposal — astra-screen-design.html #turning-preflight-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#turning-preflight-0-3). Historic evidence; reconcile actual current revision before acting.

Give the longest preparation step room to breathe: Layout changes · icon stack, text role Turning preparation is a four-way choice with Back and Stop always available. On the 256 × 144 display, give Work coordinate system more width by borrowing from Programs, and stack the icons consistently across the four tiles. On the narrow portrait display, use smaller lettering for the truncated coordinate label while keeping its full-height target. Center the four choices on the long landscape bar without changing its action rail. On both Universal Large roots, center the state and put the progress value beside its percentage label to free vertical space for navigation. Preserve the already readable square, round and normal panel layouts. The unpictured short rectangular and small round roots lack evidence for further changes, and the small round and narrow portrait headers lack a symbol that presentation edits cannot add. Verify label fit, round edges, hidden controls and rail continuity with companion frames. Check Universal Large eligibility separately against the requested threshold above 800 × 600 rather than the current 600 × 400 generator minimum. Unpictured sizes and live states remain unverified.

### Historical comparison or proposal — screen-layout-trials.html #saved26
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved26). Historic evidence; reconcile actual current revision before acting.

Turning preparation: Center the four icon and label groups. Retain the single column for the longer work coordinate label.

### Existing Markdown review (recorded at earlier revision) — turning-preflight.md
Source: [turning-preflight.md](../../../docs/research/screen-reviews/universal/turning-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Turning preflight Source is `examples/interface-sets/universal/turning-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `4c24200edc9530ad1688b4ffa32afe5944f418a88d9364664f754f760bde1a60`). Setup and Chuck fit. Tool starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `35aad29832d7b1368bb931da92a3dee0da096b6107718bb5639bf14024d56ec9`. Preparation and chuck inspection cards fit above fixed footer. Historical desktop Universal browser replay JPEG SHA-256 `9cfcd6d418148be56ab5e8ea27eaf25d0e12a9667d66cdf7b8c84993b3c54d26`. Three preparation cards and four links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R17 astra-508-1: isolated comparison
Center all four bar icon-caption groups and remove the fixed 11/22 size pins for shared fitting; preserve every route and title. 3/3 matching static pairs. Intentional unchanged circle; all four choices remain visible. Centered lower groups match upper ones, but removing pins makes icons smaller. Preserve centering concept and trial larger common sizing. Intentional unchanged 2×2 current wide layout. No production change or workflow approval. Baseline `6034c11744188e4d56bc9afa8001b65cd2ff6136f7143eba04001de2e3c5b5fd`; draft `c4c093ffeeaa16aeada4ba1697b2945d3c8abff0d695f9eafaf7bcb4b22a2578`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-508-1).
