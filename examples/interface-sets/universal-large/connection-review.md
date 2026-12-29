# Connection review — screen design history

**Source:** [connection-review.yaml](connection-review.yaml) · ID `universal-large-connection-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `15dd22c33d7c28ca7994732dd979585e7f97fdaa8a4275c60830dd2dfb075226` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows whether the controller is connected and links to connection and alarm details.

- Root kind: `container`.
- Component/node kinds in current source: `text` (33), `container` (27), `navigate` (14), `button` (12), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `machine_request` (3), `refresh_status` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Connection review`, `Connection overview`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `No response yet`, `Controller disconnected`, `Alarms`, `Refresh`, `Configuration`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Prepare] Connection > [Overview] Connection review

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `alarms.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [connection.md](connection.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1103/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2623/−411).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+49/−2221).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+120/−55).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+414/−113).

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

Catalogue case 292. The 800×480 Connection overview shows Connected · Idle while No response yet occupies a narrow isolated column between the rail and main pane. That is a presentation problem even if both reports are true. Configuration support not reported, Job · Idle and Work system unavailable already represent separate facts. The circle only partly shows Job at the scroll edge; at 640×172 the first actions are outside the initial view, and 256×144 foregrounds rail metadata. Small preview availability is not Universal Large eligibility. Proposal 1: network_status · accept | n22, n30 | Use labeled Controller network_status bound to machine.connection_state, without an invented address. Keep machine mode or Waiting for status separately. Remove redundant blank/connection-changing n30 copy; do not add reconnect controls. | Separates transport from machine readiness and avoids false disconnected defaults. Proposal 2: stack · revise | connection-last-response, n20, n22 | Move connection-last-response into the main transport group, eliminating the narrow independent column. Preserve equal Alarms/Refresh targets. Show No response yet without a valid positive sample; calculate age only with established, comparable, non-future timestamps and supported refresh/redraw behavior, otherwise show age unavailable. | The response-age expression assumes time.ms and machine.timestamp share an epoch and that the view redraws. A future sample currently looks recent. stack alone cannot provide clock compatibility. Proposal 3: key_value · accept | n27, n28, n29 | Use Configuration, Job and Work system pairs with independent bound values; stack on narrow chords. Preserve unsupported versus unreported, loading/error/ready and verified integer 1–9 formatting. Do not imply Refresh retries configuration unless confirmed. | Improves scanning without a parallel state array. Proposal 4: scroll_area · revise | n25–n29 | Audit both dimensions of family eligibility. On eligible layouts keep the existing rail width, divider and menu_link positions; use one labeled continuous diagnostic viewport with link, age and actions before lower facts. Keep Back/Home/Stop external and use a non-obscuring cue. | The compact examples should not lead to shrinking or relocating a shared wide-workspace sidebar on supported screens. Checks/uncertainties: Test dedicated diagnostics with unknown, connecting, closing, error, disconnected and connected links. network_status reads link, not machine mode; unknown must not default to disconnected. Remove duplicate/blank n30 without adding recovery controls. | Check timestamps zero, before/after 1500 ms, long response ages and clock resets. Verify unknown machine state independently from connection and no fabricated address or wireless quality. | Check query.machine_config absent/false, loading/error/ready, every job state and work offsets 1–9, fractions and stale reports. Refresh must send only refresh_status with separate delivery; Alarms pushes alarms.yaml. | Compare 800×600, 1024×600 and larger selection and rail stability, both themes and translated labels. Test touch, wheel, physical reading, rotary, joystick, buttons, Alarms return, resize and system recovery. | No qualifying workspace capture, timestamp domain, repaint schedule, transport-transition fixture or live configuration response is shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/connection-review.yaml 5 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/connection-review.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/connection-review.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/connection-review.yaml 9 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/connection-review.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-35
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-35). Historic evidence; reconcile actual current revision before acting.

Connection review: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #connection-review-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#connection-review-2-1). Historic evidence; reconcile actual current revision before acting.

Make connection status the focal point: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the live connection state and its supporting message around the action group. Give Connection extra width where its label competes with the physical key hint, especially on the large interface where the final letter currently wraps. On the narrow portrait display, use three full-width actions to prevent truncation and make better use of vertical space. Increase useful action height on the shortest landscape displays while retaining inline icons and the existing exit rail. Keep the compact round layouts’ separate secondary actions. The large interface’s unpictured fallback remains uncertain because its fixed sidebar can leave very little working width. Verify the requested Universal Large threshold above 800 × 600 against the current 600 × 400 generator minimum, including compact assignments. Check disconnected and active-alarm fixtures, refresh behavior, and companion destinations for rail consistency. Missing title symbols on portrait and round variants require changes outside the permitted fields. Unpictured roots and larger resolutions remain visually unverified.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Connection review: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — connection-review.md
Source: [connection-review.md](../../../docs/research/screen-reviews/universal-large/connection-review.md). Historic evidence; reconcile actual current revision before acting.

# Universal Large connection review ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../lathe/connection-review.md). SHA-256 `1c0cf681a26f89b3d3034bf4c6d829529756d6d3024a014566a156a1942aa9ea`. Alternate states and interactions need separate evidence. ## Historical compact browser review Headless 256×144 Material Dark preview with a synthetic connected controller. The machine-readiness advisory and host connection instructions fit. The footer stays visible. Disconnected and connection-error states remain open. No machine action was used. Capture SHA-256 `7fc21bb7b9ef644f374924e2db31226146691feea9cadc4eade7f16e7c5d3232`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e6239d52c7b213e71cbdc606a76929c38a8ee6d96189abee7bac350d32272e92` for universal-large. The historical title repeats. The readiness caution, inspection and Open relevant controls fit. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R27 astra-291-3: isolated comparison
Passive facts only: contrast/surface separation for connection facts, measured wrapping and mono IP, stacked/inline existing key_value layout. Original complete binding expressions, visibility guards, node IDs, controls and actions retained; no change to data validity or machine behavior. 3/3 matching static pairs. Three facts including G59 now fit above exits, where original G59 was below scroll. Heading still clipped and the long-bar problem remains. Pixel-identical entry; target facts and action buttons below visible scroll region. No fit improvement at this size. All facts already visible; draft reduces their readable size. Keep original wide. No production change or workflow approval. Baseline `15dd22c33d7c28ca7994732dd979585e7f97fdaa8a4275c60830dd2dfb075226`; draft `2b98c4afb097e3918aa2e25bf6f358ff0d6aff65807a859532769635af241059`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r27-astra-291-3).
