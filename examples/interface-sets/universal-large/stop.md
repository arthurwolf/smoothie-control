# Software stop — screen design history

**Source:** [stop.yaml](stop.yaml) · ID `universal-large-stop` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ed69745f7891599bd294214ca535768023cd3cbbe9852bcf81e454790ef56d6f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The software stop confirmation screen reached from the Stop button on almost every page. It is not a physical emergency stop.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (12), `button` (9), `back` (3), `icon` (3), `machine_request` (3), `navigate` (3), `stop` (3).
- Current visible labels from authored roots (sample, not a render): `Software stop`, `Machine state unknown`, `Software stop, not an E-stop.`, `Inspect alarms`, `Back`, `Stop`, `Send stop now`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Stop] Software stop
- Universal workspace > [Job] Job > [Stop] Software stop
- Universal workspace > [Coordinates] Axis positions > [Stop] Software stop

Outgoing authored navigation targets (sample): `alarms.yaml`.

Direct incoming source references (88, not a reachability claim): [absolute-move.md](absolute-move.md), [alarms.md](alarms.md), [axis-info.md](axis-info.md), [babystep.md](babystep.md), [cancel-confirm.md](cancel-confirm.md), [connection-review.md](connection-review.md), [connection.md](connection.md), [console.md](console.md), [coordinate-center.md](coordinate-center.md), [coordinate-g59-1.md](coordinate-g59-1.md), [coordinate-g59-2.md](coordinate-g59-2.md), [coordinate-g59-3.md](coordinate-g59-3.md), [coordinate-system.md](coordinate-system.md), [coordinate-systems.md](coordinate-systems.md), [diagnostics.md](diagnostics.md), [discovery.md](discovery.md), [drawing-preflight.md](drawing-preflight.md), [extensions.md](extensions.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+955/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+36/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+24/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1438/−499).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+30/−1331).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+25/−16).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+7/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+28/−16).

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

Catalogue case 360. The 800×480 Software stop confirmation clearly separates reported Idle, unavailable capability, the non-E-stop distinction and Inspect alarms. The large alarm link dominates the disabled Send stop. On 360×360 and 256×144, Send stop is visibly cut inside its button, not merely at a scrolling boundary. At 640×172 the action fits, but the non-E-stop distinction is below the first view. This is a consequential command confirmation; the existing one authorized activation must remain direct and recognizable. Proposal 1: banner · revise | n8 | Use the small warning banner with an explicit a11y label, closable false and no actions where measured space permits. Preserve the concise non-E-stop distinction as foreground wrapped text on constrained roots if the banner cannot coexist with the command and delivery. | The limitation belongs above secondary content, but a small banner has a 28-pixel minimum plus wrapping and is not automatically safe at a circle's upper chord. Its use on micro can displace delivery or the command. Proposal 2: alert · revise | n7 | Use mutually exclusive nonclosable small alert nodes for not_sent, uncertain and unavailable, with separate pending and accepted text retaining the instruction to check motion and outputs. Preserve the actual stop_delivery branches. Use compact wrapped text instead of a 36-pixel alert where needed. | Alert tone is fixed at decode time. A single alert cannot dynamically change tone, and a missing stop capability is not necessarily a recorded denial. Proposal 3: key_value · revise | n6 | Keep a centered bound Reported state text line with the existing unknown fallback and qualified timestamp handling. Compare a foreground key_value only on wider roots where both halves remain immediately associated. | An inline key_value has a muted caption and space-between alignment; on this centered safety review it may weaken the reported-state context. Proposal 4: footer · revise | n12 | Retain the command as a labeled primitive button with the existing stop capability predicate and stop intent. Reserve a wider central chord on round, or a measured side action region on short rectangles, using explicit stacks for Back and Home. Inspect resolved shell captions and badge gutters. Do not introduce a hold, slide, icon-only command or extra modal. | footer is a horizontal minimum-height band with a nonshrinking trailing action group, not a general side column. Its defaults do not fix the clipped Send stop label. Proposal 5: scroll_area · accept | n9 | Put residual state detail and Inspect alarms in a labeled vertical overflow region, retaining the alarms push route and page-wide button fitting. Do not let this region scroll the command or exits away. | Keeps diagnostics reachable without making them visually dominant. Checks/uncertainties: Simulate unavailable, available, pending, not sent, uncertain and acknowledged outcomes, including continued motion after acceptance. Check host stop repeat policy before changing command inhibition; no automatic retry. | Check one authorized stop intent per deliberate activation, no output from Back/Home/Inspect alarms, alarm push and restored focus. Verify touch edge hits, keyboard, encoder, joystick and buttons with destructive action never inadvertently focused or fired. | Check micro and round actual text and hit rectangles, short rail, native fonts and large-family eligibility separately. | Only the disabled state is pictured. Stop delivery policy, actual controlled effects, pending repeat requirements and shell caption rewriting are unseen. The historical sheet and icon_button stop proposals would not preserve this clear, direct labeled confirmation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/stop.yaml 3 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/stop.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/stop.yaml 2 10.0 x 5.3

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../docs/research/screen-reviews/universal-large/stop.md). Historic evidence; reconcile actual current revision before acting.

# Stop request Historical round browser first frame at 360×360 with the synthetic profile (JPEG `a3a334273c8346fc685303283f9de5ebcd5fcbbfc850dc555df363c6de4b0785`). The complete software-stop safety explanation and both dimmed stop actions render. The footer action wraps onto two lines and remains legible. Inspect alarms is a distinct navigation action. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The complete direction to use the physical emergency stop when required fits. Both software Stop controls appear disabled. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `b618d1a126130a5450cfa9607f2f3aada7fb47acf38313f5ef5e4c7ef7f76d08`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `f5e3e4ccd7fdc62ca9b7f499f157bb71827c898ba57feb0a8c52ea25fab01b41` for universal-large. The physical emergency-stop warning fits. Both software stop actions are subdued, and Inspect alarms and Back remain visible. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
