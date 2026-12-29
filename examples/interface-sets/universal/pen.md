# Pen and media — screen design history

**Source:** [pen.yaml](pen.yaml) · ID `universal-pen` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a236dbc41f696f74d76d3e9eeaf96e84c9ca157e1667241662d62d0eb3f29d29` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Pen setup for a plotter, with tool choice, movement and origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (35), `container` (28), `navigate` (28), `text` (28), `back` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Pen and media`, `Pen assignments not reported.`, `Drawing coordinates unavailable`, `Pen lift not configured`, `Motion`, `Drawing origin`, `Tool numbers`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Drawing preparation > [Pen] Pen and media
- Machine dashboard > [Files] Files > [Review] Review job > [Pen / origin] Pen and media
- Machine dashboard > [Files] Files > [Review] Review job > [Media setup] Media setup > [Pen setup] Pen and media

Outgoing authored navigation targets (sample): `motion.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (4, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [job-review.md](job-review.md), [media.md](media.md), [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1155/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2571/−368).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+182/−2036).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−36).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+615/−173).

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

Catalogue case 494. The 800×480 view shows three status lines and only two complete navigation controls; Tool numbers is partly visible at the scroll edge. At 360 all three controls fit and the spare lower area can accommodate a populated coordinate row. At 256×144 the final route is initially hidden; the 640×172 bar shows only Motion fully. The task combines real work coordinates with two explicit limitations. Tool numbers is not evidence of pen assignments. No supplied lift mapping, output action or control-specific telemetry supports a switch, hold control or gauge. Proposal 1: panel · accept | n6–n13 | Use plain side-by-side status and action panels at 800×480 and 640×172 with measured column minima. Give Motion, Drawing origin and Tool numbers equal growing rows and consistent insets. Preserve one-column order in the circle and compact rectangle, centering the short group only when it fits. | Reveals the currently hidden tool route while keeping pen context visible; trades some status width for usable actions. Proposal 2: key_value · accept | n7 | Keep the known integral 1–9 frame conversion; under the active Work G label show individually bound X and Y with original mapping fallback, signed value and unit, or Stale, No reading or unmapped reason. Use inline pairs on wide panels and compact stacked presentation when required. Suppress coordinate values for an invalid frame. | Makes it clear which drawing coordinates can actually be used rather than conflating missing data and absent registration. Proposal 3: label · accept | n6 | Use a compact foreground Pen assignments not reported label, preserving the existing condition and placing it near Tool numbers where the layout permits. Do not imply that tool numbers equal confirmed pen assignments. | Retains the limitation without consuming a full explanatory row. Proposal 4: alert · revise | n13 | Preserve the specific limitation as short foreground text in compact roots and trial a nonclosable small warning only in a roomy status column if the condition is verified for that profile. If a mapping contract exists, distinguish unconfigured from not reported through that contract. Do not infer pen position, add a lift control or change Motion eligibility. | Pen lift not configured appears as static text, with no demonstrated mapping predicate. A permanent 36 px warning on every root would add vertical cost and could suggest an alarm rather than a configuration limitation. Proposal 5: scroll_area · accept | Pen and media | Use a single vertical viewport for overflow, visible affordance and complete focus reveal; keep Back/Home/Stop external and avoid nested scrolling in the split layout. | Preserves every destination when text expands or the panel is short. Checks/uncertainties: Test all three incoming paths and preserve motion.yaml, shared work-offset.yaml and shared tools.yaml. Keep Drawing origin distinct from the separate inspection route used in Media setup. No navigation should dispatch a tool change or motion. | Check integral frame decoding 1–9, stale/missing frame, mapped X/Y, absent unit, negative and zero values, custom axis IDs and incomplete configured maps. Verify local missing readings do not erase a valid peer. | Compare all four geometries with long labels and a populated status column. Retain full names and adequate action hits; use a single continuous scroll region where necessary. | Traverse through Tool numbers with touch, keyboard, wheel, rotary, joystick and two buttons, test return/resize and changed controller session during review. | The static pen-assignment and lift limitations have no accompanying configuration evidence. Populated coordinate layout, status-to-action split and actual last-row reachability are unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/pen.yaml 3 69.3 x 4.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/pen.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/pen.yaml 5 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/pen.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #pen-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#pen-0-4). Historic evidence; reconcile actual current revision before acting.

Three destinations, one pen-lift status: Tools · 166 × 60 → 166 × 179 px Center the icon and label together on the spacious destination buttons, with the pen-lift availability message centered beneath them. Increase equal button height limits where the round and portrait layouts strand substantial empty space, while retaining inline labels on narrow displays. Give the small square layout more separation below its title and between destinations. On the large dashboard, place the progress value beside its label and center the machine state without disturbing the job filename or navigation. Preserve the compact landscape rails, shortest display and unpictured short-height variants where additional spacing could force scrolling. The narrow portrait title lacks a symbol and needs a source-level addition. Verify configured pen-lift controls, rail continuity across destinations, unpictured roots and the requested Universal Large eligibility threshold above 800 × 600 separately. Only the unavailable state is pictured.

### Historical comparison or proposal — astra-screen-design.html #pen-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#pen-0-0). Historic evidence; reconcile actual current revision before acting.

Three destinations, one pen-lift status: Layout changes · max height, text align Center the icon and label together on the spacious destination buttons, with the pen-lift availability message centered beneath them. Increase equal button height limits where the round and portrait layouts strand substantial empty space, while retaining inline labels on narrow displays. Give the small square layout more separation below its title and between destinations. On the large dashboard, place the progress value beside its label and center the machine state without disturbing the job filename or navigation. Preserve the compact landscape rails, shortest display and unpictured short-height variants where additional spacing could force scrolling. The narrow portrait title lacks a symbol and needs a source-level addition. Verify configured pen-lift controls, rail continuity across destinations, unpictured roots and the requested Universal Large eligibility threshold above 800 × 600 separately. Only the unavailable state is pictured.

### Existing Markdown review (recorded at earlier revision) — pen.md
Source: [pen.md](../../../docs/research/screen-reviews/universal/pen.md). Historic evidence; reconcile actual current revision before acting.

# Pen Source is `examples/interface-sets/universal/pen.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `2d6af92b2cea4e34e1198a2e3735fb6eb18e11ada27c688541ad0a80996c0671`). The media and clearance guidance and both movement/navigation links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `8ccb3838072fedd3d0d339fd40bbc950575b40191ac618cbbe1d78270c8d88aa`. The clearance guidance and three links fit. The next control starts at the scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `5700e5b861993597f099b85347b010375fc1b288a8e0ffe3090254cb996f30fa`. Pen destinations, disabled action and installation caveat fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-493-3: isolated comparison
Trial compact caption role where the body role is used and remove the trailing period; exact reported-data qualification stays. No guard changes. 3/3 matching static pairs. Only punctuation visibly changes; three unavailable statuses and three actions remain. No material gain. No row saved. Tool numbers remains below fold; a layout trial is still needed. Only punctuation visibly changes in this variant; Tool numbers remains partly below fold. Keep original until compact layout is tested. No production change or workflow approval. Baseline `a236dbc41f696f74d76d3e9eeaf96e84c9ca157e1667241662d62d0eb3f29d29`; draft `960ef6bf687cd533ad8bdb97fde00981dbacc3b605f2811fca49a06351e6363e`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-493-3).
