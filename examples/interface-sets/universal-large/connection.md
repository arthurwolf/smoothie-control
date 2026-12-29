# Connection — screen design history

**Source:** [connection.yaml](connection.yaml) · ID `universal-large-connection` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0e9fdb784f41057b3d9fb01f6e0476bdcfe0d2d45ce87273e2361752439f0b4d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the controller connection state and firmware identification, with links to set up or detect the controller. This is where to go when the panel says disconnected.

- Root kind: `container`.
- Component/node kinds in current source: `container` (30), `text` (27), `button` (21), `navigate` (20), `menu_link` (8), `machine_request` (6), `divider` (4), `back` (3), `icon` (3), `query` (3), `refresh_status` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Connection`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Controller disconnected`, `No controller selected`, `Refresh`, `Refresh status`, `Detect`, `Machine configuration`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Prepare] Connection
- Universal workspace > [Settings] Settings and information > [Connection] Connection
- Universal workspace > [Job] Job > [Job recovery] Job recovery > [Connection] Connection

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `discovery.yaml`, `connection-review.yaml`, `alarms.yaml`, `stop.yaml`.

Direct incoming source references (8, not a reachability claim): [alarms.md](alarms.md), [console.md](console.md), [diagnostics.md](diagnostics.md), [health-center.md](health-center.md), [home.md](home.md), [job-recovery.md](job-recovery.md), [live-network.md](live-network.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1135/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3314/−421).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+54/−2754).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+111/−52).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+364/−139).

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

Catalogue case 293. At 800×480 Connection already has a useful two-by-two Refresh/Detect/Overview/Alarms grid and the Settings rail selected. Connected · Idle combines two different observations; Configuration support not reported is separate. The 360 circle fits this idle example, 640×172 shows only part of the first action row and 256×144 shows rail facts instead of the task. No firmware button or identity response is visible. This is a deliberately opened diagnostic view, not the owner of reconnect behavior. Proposal 1: network_status · accept | n22, n23 | Bind network_status to the controller link with explicit label; keep readable machine mode or Waiting for status alongside it. Do not interpret a missing link report as No controller selected. Remove duplicate blank n23 in connected variants and leave recovery to the system. | Separates transport, selection and machine status without adding an unauthorized reconnect flow. Proposal 2: key_value · revise | n29, n30, n31 | Use Configuration key_value with the actual query.machine_config and profile-status branches. Retain n30's non-Pi, connected, query.firmware_identity visibility and exact query action. Only add a firmware result when the response contract is available; show explicit unavailable only on verified completed-without-result data. Render the specific supported XY/rotary capability facts separately without claiming they identify firmware. | No response or delivery binding for firmware_identity is supplied. Showing result unavailable immediately after a query would be an unsupported outcome. n31 only indicates a combination of motion capabilities. Proposal 3: scroll_area · revise | n25–n31 | Keep the useful four-button grid and stable menu_link rail on eligible roots. Use one labeled vertical diagnostic body for optional facts and queries that exceed its space, nonshrinking rows and external exits. Address unsupported compact selection at the family boundary instead of squeezing the workspace. | Universal Large is intended for a large rectangular workspace, and scroll_area does not validate family selection or own focus retention. Checks/uncertainties: Audit 800×600, 1024×600 and larger dimensions, alternative family availability and stable rail placement across Job, Motion and Settings. Preserve inherited navigation and current Settings highlight. | Test controller link unknown, changing and connected with absent machine status; network_status must use the controller link, not Wi-Fi. Do not infer absence of a chosen controller from missing data or show an empty n23 on Pi. | Test Pi and non-Pi, configuration capability null/false/true, loading/error/ready and conditional firmware query. Verify Refresh sends refresh_status only, Detect pushes discovery.yaml, Overview connection-review.yaml and Alarms alarms.yaml. | Simulate pending/denied/no reply, loss and recovery with blocked underlying controls. Check touch, physical focus, wheel, keyboard, rotary, joystick, final optional action and caller-specific Back. | No firmware identity producer, Pi view, configuration retry operation or eligible large-resolution render is evidenced.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/connection.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/connection.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/connection.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/connection.yaml 10 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/connection.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-22
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-22). Historic evidence; reconcile actual current revision before acting.

Connection: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #connection-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#connection-3-1). Historic evidence; reconcile actual current revision before acting.

Give connection status a clear center and narrow screens a vertical action deck: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the live connection state and its supporting message over the three actions, keeping the host-network note visually secondary. On the 172 × 640 portrait bar, replace three cramped tiles with full-width inline actions so Refresh has room for its physical key hint. Give round displays more breathing room between the status and controls without centering the scrolling viewport. Keep the short landscape rail and micro landscape action geometry intact. The large interface retains its separate machine overview. Only the connected idle state is pictured. Verify disconnected, firmware, controller setup and unavailable states, unpictured round and short roots, larger resolutions, focus reveal and rail movement with companion frames. Check whether Refresh obtains a fresh observation. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. Missing title symbols on narrow and round roots need a separate source change.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Connection: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — connection.md
Source: [connection.md](../../../docs/research/screen-reviews/universal-large/connection.md). Historic evidence; reconcile actual current revision before acting.

# universal-large connection ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The connected transport state, two-line connection guidance and Refresh status are legible. The down marker indicates more connection details. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `6d6bb9d7daee3b22f226531ab4a41651cb64d4ee16d055260737c9946cd5fd9a`. ### Historical Universal Large round initial viewport Browser replay JPEG SHA-256 `20a71181cacff6e87c709c0b492af0078bfad3e3b5c746ddf33ea3cf54658a78` for universal-large. Connected status, host connection guidance and Refresh status fit above Back and Stop. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `ba75b17ad7ae9907caf1d5a44ffbc942bbefe5df1ddea3a2be15af9e04ad059d` for universal-large. Connected status, host connection guidance, Refresh status and Read machine configuration fit beside the sidebar. No control was activated. The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
