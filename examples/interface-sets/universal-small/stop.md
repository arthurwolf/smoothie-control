# Software stop — screen design history

**Source:** [stop.yaml](stop.yaml) · ID `universal-small-stop` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5f2aeb3375e1878f9b184b7d00efe0cffeb6b70bc6ac8cd296790c75ed1f5795` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The software stop confirmation screen reached from the Stop button on almost every page. It is not a physical emergency stop.

- Root kind: `container`.
- Component/node kinds in current source: `container` (28), `text` (28), `button` (21), `back` (7), `machine_request` (7), `navigate` (7), `stop` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Software stop`, `Machine state unknown`, `Software stop, not an E-stop.`, `Inspect alarms`, `Back`, `Stop`, `Send stop now`, `Not an E-stop.`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 240}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Stop] Software stop
- Machine dashboard > [Tasks] Print preparation > [Stop] Software stop
- Machine dashboard > [Tasks] Milling preparation > [Stop] Software stop

Outgoing authored navigation targets (sample): `alarms.yaml`.

Direct incoming source references (80, not a reachability claim): [alarms.md](alarms.md), [axis-info.md](axis-info.md), [babystep.md](babystep.md), [cancel-confirm.md](cancel-confirm.md), [connection-review.md](connection-review.md), [connection.md](connection.md), [console.md](console.md), [coordinate-center.md](coordinate-center.md), [coordinate-g59-1.md](coordinate-g59-1.md), [coordinate-g59-2.md](coordinate-g59-2.md), [coordinate-g59-3.md](coordinate-g59-3.md), [coordinate-system.md](coordinate-system.md), [coordinate-systems.md](coordinate-systems.md), [diagnostics.md](diagnostics.md), [discovery.md](discovery.md), [drawing-preflight.md](drawing-preflight.md), [extensions.md](extensions.md), [fan.md](fan.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+531/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1340/−179).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+22/−286).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+43/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+12/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+65/−37).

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

Catalogue case 450. This is the software Stop confirmation, not another navigation menu or an emergency stop. At 800×480 a prominent Inspect alarms strip competes with a pale Send stop footer across a large empty body. The 360 circle actually truncates the command to Sen…; this is not scroll overflow. At 256×144 the text fits in the example, and 640×172 has a useful separate right rail. Reported Idle does not establish Stop availability or delivery. Retain the explicit confirmation rather than either historical icon_button or sheet substitution: the former loses the visible command name and the latter introduces another dismissal and focus model. Proposal 1: alert · revise | n7 | Use mutually exclusive, titleless, nonclosable warning/error alerts for unavailable, not_sent and uncertain on roomy roots, with the original delivery precedence. Use compact wrapping foreground text on micro where necessary. Keep pending and accepted feedback in the same visual location, including the motion/output check; never infer stopped from acknowledgment. | The persistent warning is useful, but the small alert expands to a minimum 36 px with 8 px padding and caption text. A reserved alert plus wrapped delivery can displace essential context at 144p. Proposal 2: label · revise | Software stop, not an E-stop. | Keep the centered primitive text where wrapping matters, promote its foreground and measured role, and use the short Not an E-stop limitation on constrained roots. Keep reported state and delivery separate. Retain left alignment on the short bar if it improves fit. | The label expansion is a row with a growing text child, not a centered wrapping text control. Replacing the existing centered paragraphs indiscriminately risks losing alignment and the waiting fallback. Proposal 3: stack · accept | n12 | Group the confirmation context and a clearly bordered, labeled Send stop button in the primary region where the lower chord cannot fit it; use the wider central chord at 360 and retain the stable rail on the bar. Keep one request button only, with the existing stop capability gate and host permission checks. Make Inspect alarms subordinate and retain its push action and persistent exits. | Eliminates 'Sen…' and distinguishes the consequential action from navigation; moving the round command requires consistent focus and deliberate reactivation after entry. Checks/uncertainties: Compare available, unavailable, pending, acknowledged, not_sent and uncertain views, including a changed capability during delivery. Audit duplicate activation while pending against the actual Stop delivery policy; the supplied button gate alone does not establish suppression. | Verify one deliberate activation produces only the stop intent in a non-actuating fixture. Entry, alarm inspection, Back, Home, touch release carryover and recovery must produce none. | Check full Send stop caption, disabled border, safe initial focus, round lower chord, bar rail and physical key gutters with touch, encoder, arrows, joystick and two buttons. | The source caption Stop differs from rendered Send stop; the resolved caption transformation and enabled appearance are not supplied. No delivery or hardware evidence is shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/stop.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/stop.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #stop-1-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#stop-1-0). Historic evidence; reconcile actual current revision before acting.

Make stop availability the focal point: Stop · 174 × 28 → 169 × 48 px Center the machine state, connection status and safety distinction beneath the title. Give Back and Stop more useful height while reducing the oversized alarm shortcut, especially on Universal Small and the narrow portrait display. Keep the short landscape rail and compact scrolling layouts intact. The narrow portrait and small round titles lack symbols, which requires a structural change. Verify enabled Stop, active alarms, longer status messages, unpictured compact roots and round-edge clearance with companion renders. Check rail consistency across destinations and Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum. Only the unavailable Idle state is pictured.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../docs/research/screen-reviews/universal-small/stop.md). Historic evidence; reconcile actual current revision before acting.

# Stop request Historical round browser first frame at 360×360 with the synthetic profile (JPEG `f4425224222df9cf34c3c3eca50642de70ff829586d9373e06d385fda6f5ef82`). The safety explanation, dimmed Send stop now and Inspect alarms are visible. The compact footer renders Stop now on one line. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/stop.md#browser-initial-256144-compact). SHA-256 `a1132251538d8858f5e57b6a867d38a253176b3aee377926ad04d7f192451cc7`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Browser initial 1280×720 desktop The complete software-stop advisory and physical emergency-stop instruction fit. Both software Stop actions appear disabled. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `a810c372472e74a4cb56830913aba87143e24a786d80151d91103a9a48e12439`. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
