# Choose operation — screen design history

**Source:** [operation-center.yaml](operation-center.yaml) · ID `universal-operation-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f6013172d3dc649150d7bde5cb776dcb7cb22b704a92a5653263a30b6cb27d60` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose which kind of work to prepare (printing, milling, laser, plotting, turning), filtered by detected machine.

- Root kind: `container`.
- Component/node kinds in current source: `button` (64), `navigate` (56), `container` (32), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Choose operation`, `Waiting for the machine profile.`, `Available tools`, `Printing`, `Milling / routing`, `Laser`, `Plotting`, `Turning`, `Back`, `Stop`, `Operation`, `Reading machine profile.`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 359, "priority": 40, "shape": "round", "min_height": 160, "max_height": 359}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+717/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2283/−203).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+74/−228).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+22/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+56/−25).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+7/−14).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: for f in ('examples/shared-screens/machine-v1/common/z-offset.yaml','examples/interface-sets/cnc/probe.yaml','examples/interface-sets/universal/milling-preflight.yaml','examples/interface-sets/universal/operation-center.yaml'):
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ## examples/interface-sets/universal/operation-center.yaml [('smoothie:button-fit', 'page')]

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 490. The five choices are visible in all supplied examples. Their identical clipboard symbols make printing, milling, laser, plotting and turning less distinguishable than the text. The 800×480 list and 360 rows already read well; 256×144 has extremely shallow choices and 640×172 has ample width with small type. This is a guarded navigation chooser, not a persistent mode setting. A radio group, menu, tabs or stateful bottom navigation would indicate a choice independent of the actual route. The ready-empty fallback is intentionally different from a single supported operation. Proposal 1: panel · revise | n8–n12 | Retain the readable 800 and round list. Trial measured row stacks within a plain panel at 640, with a deliberate final item and full Milling / routing label. Fit distinct verified destination icons and common type, keeping each ready/type predicate. At stable entry only, route a sole safe choice directly if caller history and destination lifecycle are preserved. Never redirect during live profile change. | A wrapping panel does not guarantee balanced two-column rows or a suitably sized odd final item. Singleton bypass must be considered at the actual caller, which may already branch directly, not installed as an unconditional redirect on this screen. Proposal 2: empty_state · accept | n6 / n7 | For ready and no eligible operation, center a small empty_state titled No operations reported with action_text Available tools. Its action performs the original extensions.yaml push. Keep this explanatory fallback out of the singleton bypass. | Explains why no preparation is offered and keeps the fallback discoverable. Proposal 3: alert · accept | n6 | Show a compact nonclosable error only for profile status error, using Profile read failed on the smallest root. Do not expose unverified operation links or a fabricated retry. | Distinguishes a failed detection from a valid empty profile. Proposal 4: label · revise | n6 | Use centered foreground wrapping text or a measured centered label for the non-ready/non-error branch. Prefer Waiting for machine profile when the source does not prove loading. Keep ready-empty and error branches mutually exclusive and preserve their meaningful exits. | The label template has no centered-text property and unknown status does not necessarily mean a read operation is currently running. Proposal 5: scroll_area · accept | Choose operation | Use one vertical body viewport with a trailing affordance for overflowing actions; keep the shell outside and avoid a second vertical scroller. | Accommodates readable translated targets without artificial pages. Checks/uncertainties: Test ready with all flags absent, each singleton, all five, partial hybrids, loading, error and changing profiles. Verify one intended preflight push and no automatic machine command or duplicate history. | Check the existing Available tools route to shared/machine-v1/extensions.yaml, including its return through All preparation without automatic recursion. | Measure actual 144p touch targets and allow continuous overflow if necessary. Check keyboard, rotary, joystick, two-button and touch navigation to initially offscreen Turning and restore focus after return/resize. | Check small empty_state action height and safe circle placement, translated labels, dark theme and changed capability while focused. | The all-role example does not establish profile stability, singleton caller behavior or physical fit. Destination-specific icon availability needs confirmation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/operation-center.yaml 5 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/operation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/operation-center.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/operation-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #operation-center-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#operation-center-0-0). Historic evidence; reconcile actual current revision before acting.

Make Turning a first-glance choice: Now fully in view — Turning The immediate decision is which configured operation to open, with Back and Stop always available. Tighter row spacing brings Turning fully into view on the 360-pixel square and both 800 × 480 layouts without shrinking their touch targets. Higher equal-growth limits reclaim the large empty strip on the narrow portrait bar and reduce wasted space on taller panels. The large interface also puts Progress and its value on one line to recover space for navigation, and centers the state heading and value together. The shortest landscape and round layouts already show all five choices, so their geometry stays unchanged. Preserve scrolling for additional tools and profile states. The unpictured compact rectangular, compact round and large fallback layouts need render verification, as do the tallest displays, waiting state and conditional tools. The narrow portrait and compact round titles lack symbols, which presentation edits cannot add. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and obtain companion frames to verify action-rail placement across destinations.

### Historical comparison or proposal — astra-screen-design.html #operation-center-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#operation-center-0-1). Historic evidence; reconcile actual current revision before acting.

Make Turning a first-glance choice: Now fully in view — Turning The immediate decision is which configured operation to open, with Back and Stop always available. Tighter row spacing brings Turning fully into view on the 360-pixel square and both 800 × 480 layouts without shrinking their touch targets. Higher equal-growth limits reclaim the large empty strip on the narrow portrait bar and reduce wasted space on taller panels. The large interface also puts Progress and its value on one line to recover space for navigation, and centers the state heading and value together. The shortest landscape and round layouts already show all five choices, so their geometry stays unchanged. Preserve scrolling for additional tools and profile states. The unpictured compact rectangular, compact round and large fallback layouts need render verification, as do the tallest displays, waiting state and conditional tools. The narrow portrait and compact round titles lack symbols, which presentation edits cannot add. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and obtain companion frames to verify action-rail placement across destinations.

### Historical comparison or proposal — astra-screen-design.html #operation-center-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#operation-center-0-3). Historic evidence; reconcile actual current revision before acting.

Make Turning a first-glance choice: Turning · 166 × 60 → 166 × 113 px The immediate decision is which configured operation to open, with Back and Stop always available. Tighter row spacing brings Turning fully into view on the 360-pixel square and both 800 × 480 layouts without shrinking their touch targets. Higher equal-growth limits reclaim the large empty strip on the narrow portrait bar and reduce wasted space on taller panels. The large interface also puts Progress and its value on one line to recover space for navigation, and centers the state heading and value together. The shortest landscape and round layouts already show all five choices, so their geometry stays unchanged. Preserve scrolling for additional tools and profile states. The unpictured compact rectangular, compact round and large fallback layouts need render verification, as do the tallest displays, waiting state and conditional tools. The narrow portrait and compact round titles lack symbols, which presentation edits cannot add. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and obtain companion frames to verify action-rail placement across destinations.

### Existing Markdown review (recorded at earlier revision) — operation-center.md
Source: [operation-center.md](../../../docs/research/screen-reviews/universal/operation-center.md). Historic evidence; reconcile actual current revision before acting.

# Operation center Source is `examples/interface-sets/universal/operation-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6b6d12d3877ac2ba1c0b8a4abe89ea32fe5331cf9ddbde065373801c8c73339f`). Printing, Milling / routing and Laser fit. Other content requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `f402e5a5fc638787a2cd847dcac2133ce695c0b4229eb01f46df5b8eb20b9617`. Four operation choices fit. Turning starts at the scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `f3c64173f0bda32e9d5f574f86c24d01a27152252f2dd032e0431716fa9e27ba`. Five operation links and discovery caveat fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
