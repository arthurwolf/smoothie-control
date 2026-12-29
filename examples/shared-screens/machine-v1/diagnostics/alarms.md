# Alarms — screen design history

**Source:** [alarms.yaml](alarms.yaml) · ID `machine-v1-diagnostics-alarms` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the alarms the controller reports, with machine state, probe and door readings, so you can see why the machine stopped or refuses to run.

- Root kind: `container`.
- Component/node kinds in current source: `container` (77), `text` (56), `button` (35), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `refresh_status` (7), `show_dialog` (7), `status_led` (7).
- Current visible labels from authored roots (sample, not a render): `Alarms`, `Alarm status unavailable`, `State`, `Probe`, `text(machine.probe ?? "No reading")`, `Door`, `Door open`, `text(machine.door ?? "No reading")`, `Read alarms`, `Alarm observations unavailable`, `Done`, `Refresh`, `Connection`, `Back`, `Stop`.
- Addressable binding references (sample): `text(machine.probe ?? "No reading")`, `(machine.door ?? "") == "open"`, `text(machine.door ?? "No reading")`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- CNC: CNC operating modes > [Stop] Software stop > [Inspect alarms] Alarms
- Universal: Machine dashboard > [Prepare] Connection > [Alarms] Alarms
- CNC: CNC operating modes > [Job] Job > [Job recovery] Job recovery > [Alarms] Alarms

Outgoing authored navigation targets (sample): `connection.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (7, not a reachability claim): [connection-alt.md](../common/connection-alt.md), [connection.md](../common/connection.md), [stop.md](../common/stop.md), [review.md](../connection/review.md), [health.md](health.md), [overview.md](overview.md), [recovery.md](../jobs/recovery.md).

Shared body for 9 explicit aliases: [cnc/alarms.yaml](../../../interface-sets/cnc/alarms.md), [laser/alarms.yaml](../../../interface-sets/laser/alarms.md), [lathe/alarms.yaml](../../../interface-sets/lathe/alarms.md), [marlin/alarms.yaml](../../../interface-sets/marlin/alarms.md), [plotter/alarms.yaml](../../../interface-sets/plotter/alarms.md), [printer/alarms.yaml](../../../interface-sets/printer/alarms.md), [prusa/alarms.yaml](../../../interface-sets/prusa/alarms.md), [smoothie-glcd/alarms.yaml](../../../interface-sets/smoothie-glcd/alarms.md), [universal/alarms.yaml](../../../interface-sets/universal/alarms.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2954/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+45/−187).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+77/−77).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+5/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+142/−42).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/diagnostics/alarms.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type": "error", "family": "universal-small", "operation": "manifest", "error": "required_content omits machine task dependencies", "missing": ["connection.yaml", "shared/icons/alert-triangle.png", "shared/icons/arrow-left.png", "shared/icons/player-stop.png", "shared/icons/plug-connected.png", "shared/icons/refresh.png", "shared/icons/search.png", "shared/machine-v1/common/stop.yaml", "shared/machine-v1/connection/discovery.yaml", "shared/machine-v1/diagnostics/alarms.yaml"]}

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 46. The fixture shows Alarm status unavailable alongside Idle, not a verified alarm-free controller. At 800×480 the overview is spacious and the three readings are legible. On the circle condensed inline readings fit; the 256×144 and 640×172 layouts leave little space for a populated alarm or Read alarms. The source already distinguishes nonempty messages, an Alarm-prefixed state with no cause, unavailable reports and verified-empty reports. Preserve those distinctions and the full-text dialog. Proposal 1: alert · revise | n7 | Use a concise nondismissible alert for the reported alarm condition or unknown cause, with the first actual bounded message when suitable. Keep the full joined message text in a wrapping readable region and preserve Read alarms. Retain the existing precedence and ordinary foreground unavailable/empty states. Do not imply an acknowledgement, reset or machine clearance. | A separate generic alert above every message adds height and may push the first actual fault off the short screen. Alert is limited to 200 characters and six lines, and neither controller severity nor safe recovery instructions are supplied. Proposal 2: scroll_area · accept | n7 | Use one labeled vertical viewport for overflowing wrapped alarm text; align long messages for scanning and center short standalone results. Keep Read alarms and the existing full-text dialog, stable Refresh and shell exits outside where practical. On micro layouts let the readings share the same continuous body if required. | Provides initial fault context and complete reading without pagination or shrinking long lines. Proposal 3: key_value · revise | n14 | Retain large existing reading tiles where they work. Trial individual compact key_value pairs only if their values fit, with literal State, Probe and Door labels and directly bound text. Use a small named status_led beside known Door text with bindings.on set to the known-open expression, after confirming the decoded YAML key. Hide the lamp for unknown/unrecognized reports; retain the explicit text. | The existing value hierarchy at 800 is stronger than key_value's fixed caption/body roles. Its stacked layout is start-aligned and does not guarantee sufficient width for Waiting for status. The supplied LED binding is named true rather than the documented on. Checks/uncertainties: Test null and empty message arrays, zero timestamp, absent and unknown machine states, Alarm-prefixed states, one and several realistic synthetic messages and transitions to clear. | Check the cancelable read-alarms dialog shows the full messages joined with blank lines, with Done and Back returning to the correct focus and scroll without clearing anything. | Verify manual refresh_status only on deliberate activation, pending Checking…, uncertain No reply and not_sent Not sent, avoiding duplicate outstanding refreshes. Preserve connection.yaml push and shared Stop navigation. | Inspect all nine callers, both themes, long unbroken controller text, circle edges and physical reading traversal. | No reported-alarm or door-open fixture, alarm freshness signal, automatic observation channel or dialog reading behavior is demonstrated.

### Historical comparison or proposal — component-adoption-gallery.html #door-alarm
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#door-alarm). Historic evidence; reconcile actual current revision before acting.

Check the door independently of alarms: An open door can be reported while the alarm list is empty. The amber mark draws attention to that separate observation. The paired renders preserve the original command targets. Alarm test 206 checks open, closed and unknown states. The lamp reports an input and has no interlock function.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/alarms.yaml: 3.49-inch bar, landscape cnc/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/alarms.yaml: 3.49-inch bar, landscape laser/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/alarms.yaml: 3.49-inch bar, landscape lathe/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/alarms.yaml: 3.49-inch bar, landscape marlin/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/alarms.yaml: 3.49-inch bar, landscape plotter/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/alarms.yaml: 3.49-inch bar, landscape printer/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/alarms.yaml: 3.49-inch bar, landscape prusa/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/alarms.yaml: 3.49-inch bar, landscape smoothie-glcd/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/alarms.yaml: 3.49-inch bar, landscape universal/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/alarms.yaml: 2.41-inch cnc/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/alarms.yaml: 2.41-inch laser/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/alarms.yaml: 2.41-inch lathe/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/alarms.yaml: 2.41-inch marlin/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/alarms.yaml: 2.41-inch plotter/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/alarms.yaml: 2.41-inch printer/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/alarms.yaml: 2.41-inch prusa/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/alarms.yaml: 2.41-inch smoothie-glcd/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/alarms.yaml: 2.41-inch universal/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/alarms.yaml: 1.85-inch round cnc/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/alarms.yaml: 1.85-inch round laser/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/alarms.yaml: 1.85-inch round lathe/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/alarms.yaml: 1.85-inch round marlin/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/alarms.yaml: 1.85-inch round plotter/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/alarms.yaml: 1.85-inch round printer/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/alarms.yaml: 1.85-inch round prusa/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/alarms.yaml: 1.85-inch round smoothie-glcd/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/alarms.yaml: 1.85-inch round universal/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/alarms.yaml: 3.49-inch bar, portrait cnc/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/alarms.yaml: 3.49-inch bar, portrait laser/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/alarms.yaml: 3.49-inch bar, portrait lathe/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/alarms.yaml: 3.49-inch bar, portrait marlin/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/alarms.yaml: 3.49-inch bar, portrait plotter/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/alarms.yaml: 3.49-inch bar, portrait printer/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/alarms.yaml: 3.49-inch bar, portrait prusa/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/alarms.yaml: 3.49-inch bar, portrait smoothie-glcd/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/alarms.yaml: 3.49-inch bar, portrait universal/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-1
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-1). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/alarms.yaml: Alarms: Alarms can list multiple reported messages and label retained observations after a lost connection. The compact screen keeps reading and reconnection actions in view. Session transcript line 1219. Bundled alarm screens show all reported messages and identify when displayed observations are from a lost connection. Before route examples/interface-sets/cnc/alarms.yaml · source SHA-256 2d6a79d5f260b12cfb06546c7597f785a882ac67cc1b603ea914365e97953df3 After route examples/interface-sets/cnc/alarms.yaml · source SHA-256 92b62935503a31ce0db24a00fd235950033ba7082263b0cce3601c25a54cf3ff Selected rendered-source diff

### Historical comparison or proposal — astra-screen-design.html #alarms-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#alarms-0-2). Historic evidence; reconcile actual current revision before acting.

Give alarm evidence room to breathe: Layout changes · align, basis, direction, gap, grow, justify, min height, padding Keep the alarm verdict prominent and make the supporting observations readable. The square display clips both missing readings, so use smaller sensor values while retaining the larger machine state. On round and narrow portrait displays, replace the cramped three-column strip with three compact, centered label–value rows, using space currently consumed by the empty alarm card. On Universal Large, use the same horizontal pairs in the constrained diagnostics column, including the unpictured fallback, while preserving the navigation rail. Leave the normal landscape, micro landscape, short unpictured and already legible small variants unchanged. Verify active alarms, unavailable observations, conditional Read alarms controls, round-edge clearance and companion navigation frames separately. Check Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum. Unpictured sizes and refresh behavior remain unverified.

### Historical comparison or proposal — astra-screen-design.html #alarms-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#alarms-0-3). Historic evidence; reconcile actual current revision before acting.

Give alarm evidence room to breathe: Layout changes · align, basis, direction, gap, grow, justify, min height, padding Keep the alarm verdict prominent and make the supporting observations readable. The square display clips both missing readings, so use smaller sensor values while retaining the larger machine state. On round and narrow portrait displays, replace the cramped three-column strip with three compact, centered label–value rows, using space currently consumed by the empty alarm card. On Universal Large, use the same horizontal pairs in the constrained diagnostics column, including the unpictured fallback, while preserving the navigation rail. Leave the normal landscape, micro landscape, short unpictured and already legible small variants unchanged. Verify active alarms, unavailable observations, conditional Read alarms controls, round-edge clearance and companion navigation frames separately. Check Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum. Unpictured sizes and refresh behavior remain unverified.

### Historical comparison or proposal — astra-screen-design.html #alarms-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#alarms-0-0). Historic evidence; reconcile actual current revision before acting.

Give alarm evidence room to breathe: Layout changes · text role Keep the alarm verdict prominent and make the supporting observations readable. The square display clips both missing readings, so use smaller sensor values while retaining the larger machine state. On round and narrow portrait displays, replace the cramped three-column strip with three compact, centered label–value rows, using space currently consumed by the empty alarm card. On Universal Large, use the same horizontal pairs in the constrained diagnostics column, including the unpictured fallback, while preserving the navigation rail. Leave the normal landscape, micro landscape, short unpictured and already legible small variants unchanged. Verify active alarms, unavailable observations, conditional Read alarms controls, round-edge clearance and companion navigation frames separately. Check Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum. Unpictured sizes and refresh behavior remain unverified.

### Historical comparison or proposal — iris-ui-proposal-comparisons-2026-12-24.html #laser-alarm-context
Source: [iris-ui-proposal-comparisons-2026-12-24.html](../../../../docs/research/iris-ui-proposal-comparisons-2026-12-24.html#laser-alarm-context). Historic evidence; reconcile actual current revision before acting.

1. Unverified laser readiness: laser · 360×360 · shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 The real alert now explains that Idle describes motion, not alarm or door readiness. Refresh, Connection and footer remain visibly present, though action tiles shrink. Next validation: Strong visual candidate at 360 square; verify smaller geometries and actual readiness logic before adoption. Baseline SHA256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925 Draft SHA256 bc4015a1df459b7a20abe114ccab35ea61bdb1d4bdf4f7e5c04b0dfbeb4a621a Renderer SHA256 018c1d37a5eba95830d3eaf54481733c696dd77022a9b0d3978e664d14bfdabf

### Historical comparison or proposal — shift-notes.html #iris-screen-031ac65df118e9df7247f83c
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-screen-031ac65df118e9df7247f83c). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/alarms.yaml: Alarm unavailable is visible but its relationship to Idle is ambiguous: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 · cyberpunk-dark Observed: 360 square alarm screen: “Alarm status unavailable” is prominent, state Idle, Probe/Door No reading, Refresh and Connection visible. This is good unknown-state wording, but passive cards do not tell operator that Idle is not a readiness confirmation. Recommendation: Use persistent alert with plain distinction between job-motion state and unavailable alarm/door data; keep refresh and connection routes. No assertion of interlock or safe state. Same unknown-state cluster as laser home. Component: alert · draft render requested. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-screen-031ac65df118e9df7247f83c
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-screen-031ac65df118e9df7247f83c). Historic evidence; reconcile actual current revision before acting.

Alarm unavailable is visible but its relationship to Idle is ambiguous: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 · cyberpunk-dark Observed: 360 square alarm screen: “Alarm status unavailable” is prominent, state Idle, Probe/Door No reading, Refresh and Connection visible. This is good unknown-state wording, but passive cards do not tell operator that Idle is not a readiness confirmation. Recommendation: Use persistent alert with plain distinction between job-motion state and unavailable alarm/door data; keep refresh and connection routes. No assertion of interlock or safe state. Same unknown-state cluster as laser home. Component: alert · draft render requested. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-031ac65df118e9df7247f83c
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-031ac65df118e9df7247f83c). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/alarms.yaml: Alarm ambiguity reproduced on the same round-square fixture: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 Observed: The same laser alarm screen shows Idle beside unavailable alarm, probe and door readings; baseline comparison recaptured. Recommendation: The proposed alert failed to render; repair draft syntax, no UI improvement verified. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-031ac65df118e9df7247f83c
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-031ac65df118e9df7247f83c). Historic evidence; reconcile actual current revision before acting.

Alarm ambiguity reproduced on the same round-square fixture: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 Observed: The same laser alarm screen shows Idle beside unavailable alarm, probe and door readings; baseline comparison recaptured. Recommendation: The proposed alert failed to render; repair draft syntax, no UI improvement verified. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

laser-alarm-context-draft — comparison unavailable: Native renderer rejected draft YAML. The original screen is retained above; no draft image or successful improvement exists.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-1fd6e038cd875fb657372bd1
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-1fd6e038cd875fb657372bd1). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/alarms.yaml: Wide alarm screen repeats R4 readiness ambiguity with spare space: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 Observed: 800×480 puts Alarm status unavailable prominently above Idle, Probe and Door no reading. All actions fit, ample space for local explanation. Recommendation: Use persistent short non-actionable explanation that Idle is not evidence of alarm/door readiness. Do not equate missing values with fault or unsafe state. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-1fd6e038cd875fb657372bd1
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r5-screen-1fd6e038cd875fb657372bd1). Historic evidence; reconcile actual current revision before acting.

Wide alarm screen repeats R4 readiness ambiguity with spare space: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 Observed: 800×480 puts Alarm status unavailable prominently above Idle, Probe and Door no reading. All actions fit, ample space for local explanation. Recommendation: Use persistent short non-actionable explanation that Idle is not evidence of alarm/door readiness. Do not equate missing values with fault or unsafe state. Component: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-031ac65df118e9df7247f83c
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-031ac65df118e9df7247f83c). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/alarms.yaml: Laser alarm baseline reproduced: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 Observed: Exact R5 PNG: Idle remains next to unavailable alarm status and no probe/door reading. Recommendation: Repair candidate alert ID and re-render before judging usability. Never treat Idle as proof of readiness. Component candidate: alert. Proposal, not validated.

### Historical comparison or proposal — shift-notes.html #iris-r6-screen-031ac65df118e9df7247f83c
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r6-screen-031ac65df118e9df7247f83c). Historic evidence; reconcile actual current revision before acting.

Laser alarm baseline reproduced: alarms.yaml → shared/machine-v1/diagnostics/alarms.yaml · synthetic-connected-idle-v1 Observed: Exact R5 PNG: Idle remains next to unavailable alarm status and no probe/door reading. Recommendation: Repair candidate alert ID and re-render before judging usability. Never treat Idle as proof of readiness. Component candidate: alert. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../../docs/research/screen-reviews/cnc/alarms.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/alarms.yaml: # CNC Alarms Browser default-theme start frame at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Reviewed the compact frame at target dimensions from the harness JPEG and the round and landscape frames in scaled contact sheets. Exact scene hashes and capture reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). The round title truncates to “Alarms an…”. On compact the Probe row is partly visible above the footer. Landscape shows the larger state list and separated footer. See [shared findings](../shared-causes.md) for round titles and the scroll marker. Scrolled, focused, alternate theme and native states remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../../docs/research/screen-reviews/laser/alarms.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/alarms.yaml: # Laser alarms ## Browser initial 256×144 Machine state and first alarm fit. An active alarm fixture remains open. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `94e5cb933f391047a941785df47c291007ab5a33cf5d8ffa284bb0dc356ce994`. No controller action was exercised. ## Browser initial 360×360 round The heading renders as “Alarms and…”. The frame predates the [shared two-line title repair](../shared-causes.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `c1105a1a75a3e6f03f78f5a31abcb20028c2598c20807a3a0ba571458bb5969a`. ## Browser initial 1280×720 desktop The full title, idle readouts and both alarm actions fit. Clearing an alarm was left inactive. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `a595c8b43eeb38eeef8384b94593c70a952f14b01d1f0909845e7e545d0e3b4f`.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../../docs/research/screen-reviews/lathe/alarms.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/alarms.yaml: # Lathe alarms ## Browser initial 256×144 Machine state and first alarm fit. An active alarm fixture remains open. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `06b5caf9112cc396d5ebbc4f5b700bbfb63155d5cc5b97b320635826d85a1f6f`. No controller action was exercised. ## Browser initial 360×360 round The heading renders as “Alarms and…”. The frame predates the [shared two-line title repair](../shared-causes.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `c4bbef54865e2ae1256c857ab9e1bfbe2bebf38a723bed8f93b9e51c51845980`. ## Browser initial 1280×720 desktop The full title, idle readouts and both alarm actions fit. Clearing an alarm was left inactive. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `3cfb45f3a17e9963529b4e2af02baebba92f0307b7f0f26a065264c44e5ca5fd`.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../../docs/research/screen-reviews/marlin/alarms.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/alarms.yaml: # Marlin alarms ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/alarms.md). SHA-256 `a595c8b43eeb38eeef8384b94593c70a952f14b01d1f0909845e7e545d0e3b4f`. Alternate states and interactions need separate evidence. ## Historical compact browser review Headless 256×144 Material Dark preview with a synthetic connected controller. The Idle state and empty first-alarm value fit. The footer remains visible. Live alarm and long alarm-text states remain open. No machine action was used. Capture SHA-256 `2771e8fc09438d7dc2740da5a37c683173a33d912a41c9aed5eb274c2d0cdc0e`. ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and empty first-alarm value are legible. The down marker indicates more sensor content. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `2771e8fc09438d7dc2740da5a37c683173a33d912a41c9aed5eb274c2d0cdc0e`. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The header truncates at “Alarms and…”. The Idle, First alarm and Probe cards are visible, with further content indicated by the scroll cue. See the [shared round title work](../host/round-header-fit.md). No control was activated. JPEG SHA-256 `8be949acde883fa0396e2a4f3be7ecdaa53d4890ff7637b75625f77f2a0aafbc`.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../../docs/research/screen-reviews/plotter/alarms.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/alarms.yaml: # Plotter alarms ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/alarms.md). SHA-256 `a595c8b43eeb38eeef8384b94593c70a952f14b01d1f0909845e7e545d0e3b4f`. Alternate states and interactions need separate evidence. ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and empty first-alarm value are legible. The down marker indicates more sensor content. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `9e4575d9a5c8838156e222561b233c8fa57d1d0f1073676a4be75f73fbde7d34`. ## Historical round fixture overview 360×360 engine viewport, scaled preview, synthetic fixture. The heading truncates at “Alarms and…”. The Idle state and empty First alarm and Probe values fit. See the [shared round title work](../host/round-header-fit.md). No control was activated. JPEG SHA-256 `755fc2624c0d32dce863aee988706aa9922e0996b975203c9a5e21d6b301e0e2`.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../../docs/research/screen-reviews/printer/alarms.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/alarms.yaml: # Printer alarms ## Browser initial 256×144 Machine state and first alarm fit. The next card starts at the scroll edge. An actual alarm remains a separate fixture. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `8d3cd615134c7f1e1a3364afdbdc555cfe28e83b533c74a9b52e7e69d16f383e`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay Machine state and first alarm cards fit. Only part of the Probe card is visible. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `eeb81d06dbaa4ab489def285056ddd3c3e18e01e4494f68968e7f138bc728390`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 The four readouts, Refresh and the disabled reset action fit. An alarm state remains open. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `963c4cf68d3d88424d5b65cf7e67e84ff61cd82d908200508765d494b870fab4`. Viewed in the desktop overview. No active controller.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../../docs/research/screen-reviews/prusa/alarms.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/alarms.yaml: # Prusa alarms ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/alarms.md). SHA-256 `a595c8b43eeb38eeef8384b94593c70a952f14b01d1f0909845e7e545d0e3b4f`. Alternate states and interactions need separate evidence. ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and empty first-alarm value are legible. The down marker indicates more sensor content. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `5146f89b36d24d9378918aa57c1dfdbeae03cbc496f783648a20099c3ed6af6a`. ## Historical round alarm and axis review 360×360 engine viewport, historical browser preview, synthetic fixture. The title truncates after “Alarms and”. Idle, unset First alarm and unset Probe fit above the initial scroll cue. [Shared title and scroll findings](../shared-causes.md). No control was activated. JPEG SHA-256 `68e10e544c67254f379dffb1f101eb4b28018fbca6b87f10e2e209559ae36ed5`.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../../docs/research/screen-reviews/smoothie-glcd/alarms.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/alarms.yaml: # Smoothie Glcd alarms ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/alarms.md). SHA-256 `a595c8b43eeb38eeef8384b94593c70a952f14b01d1f0909845e7e545d0e3b4f`. Alternate states and interactions need separate evidence. ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and empty first-alarm value are legible. The down marker indicates more sensor content. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `0256154c7fbac557cadfd996c7119d365b70af2965f8d180fd6200108e85a87a`. ## Historical round alarm and axis review 360×360 engine viewport, historical browser preview, synthetic fixture. The title truncates after “Alarms and”. Idle and the unset alarm and probe readings fit. Further rows are reached by scrolling. [Shared title and scroll findings](../shared-causes.md). No control was activated. JPEG SHA-256 `4e327d6f169efc30f8ff70bd3a53c92fd0c9db2bbafbb5e8e725a4f3d76e609a`.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../../docs/research/screen-reviews/universal/alarms.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/alarms.yaml: # Universal alarms ## Browser initial 256×144 Machine state and first alarm fit. The next card starts at the scroll edge. An actual alarm remains a separate fixture. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `f0e94f55a7a68f1ced8d16793b8870e8eb155a98696acf5d687ac47a85fdc619`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay Machine state and first alarm cards fit. Only part of the Probe card is visible. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `09eff9826049778b592cb71332aa712361a080707ee93d5834f1fa360fd368c7`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 The four readouts, Refresh and the disabled reset action fit. An alarm state remains open. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `963c4cf68d3d88424d5b65cf7e67e84ff61cd82d908200508765d494b870fab4`. Viewed in the desktop overview. No active controller.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-24 · Iris R10 paired navigation evidence

Candidate only, not implemented. The warning is clear and all four visible navigation actions remain. The action tiles are shorter. Connection opens and Back returns. Do not infer readiness from Idle; the test did not operate a laser. Actual same-fixture before/after screen and paired raw browser recordings: [comparison report](../../../../docs/research/iris-ui-proposal-comparisons-2026-12-24.html#laser-alarm-context). One geometry, additional sizes and eligibility cases pending. NI-Build receipt 237b581121484fcca12c7028c1214b64.

### 2026-12-25 · R14 R14-S7 actual operator navigation
Read-only synthetic laser, long-bar-portrait; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R14-S7-F4: Alarms states No alarms reported, State Idle and Door No reading; Refresh was not invoked.. See docs/research/shift-notes.html#ref-R14-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S3 actual operator navigation
Read-only synthetic lathe, panel-landscape; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R15-S3-F4: Alarms page shows Idle, door No reading, Refresh and Connection.; R15-S3-F5: Refresh remains visible before clicking.; R15-S3-F6: Click changes label to Not sent.; R15-S3-F7: Negative-control endpoint unchanged.. See docs/research/shift-notes.html#ref-R15-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S6 actual operator navigation
Read-only synthetic laser, small-panel; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R15-S6-F4: Alarm observation offers Refresh separate from Connection.; R15-S6-F5: Before click, Refresh is visible.; R15-S6-F6: Click changes it to Not sent.; R15-S6-F7: Same endpoint, no clear or reset requested.. See docs/research/shift-notes.html#ref-R15-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S16 actual operator navigation
Read-only synthetic lathe, panel-landscape; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R15-S16-F4: Alarm page shows Idle and no door reading.; R15-S16-F5: Refresh before actual click.; R15-S16-F6: Refresh after verified readback; alarm state unchanged.. See docs/research/shift-notes.html#ref-R15-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S19 actual operator navigation
Read-only synthetic laser, small-panel; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R15-S19-F4: Alarms has Idle, Door No reading and Refresh.; R15-S19-F5: Refresh before click.; R15-S19-F6: Readback verified; Refresh returns, alarms unchanged.. See docs/research/shift-notes.html#ref-R15-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S8 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R20-S8-F8: Alarms: No alarms reported, Idle.; R20-S8-F9: Read-only alarm inspection verified.. See docs/research/shift-notes.html#ref-R20-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S5 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R24-S5-F4: Alarm view reached: No alarms reported, State Idle, Door No reading; Probe appropriately absent.; R24-S5-F5: Same screen at blocked assertion; source conditional confirms absence expected.. See docs/research/shift-notes.html#ref-R24-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S6 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R24-S6-F4: Alarms shows No alarms reported, actual state, Door No reading, no configured Probe card.; R24-S6-F5: Alarms shows No alarms reported, actual state, Door No reading, no configured Probe card. Verified.. See docs/research/shift-notes.html#ref-R24-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S12 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R24-S12-F4: Alarms shows No alarms reported, actual state, Door No reading, no configured Probe card. Large blank alarm message panel.; R24-S12-F5: Alarms shows No alarms reported, actual state, Door No reading, no configured Probe card. Verified.. See docs/research/shift-notes.html#ref-R24-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925. R24-S13-F4: Alarms shows No alarms reported, actual state, Door No reading, no configured Probe card. Stop text clipped.; R24-S13-F5: Alarms shows No alarms reported, actual state, Door No reading, no configured Probe card. Verified.. See docs/research/shift-notes.html#ref-R24-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R29 astra-45-1: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 3/3 matching static pairs. Near-identical visible unknown alarm cause; only subtle geometry/pixel changes, no useful new evidence at this size. Supplemental. Near-identical unknown-cause text; no meaningful improvement. Supplemental. The full unknown-cause message remains visible, but larger original is clearer; reject downsizing. No production change or workflow approval. Baseline `9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925`; draft `ff1a45ed4ccd747419274c0f628ff499fa47b362fd03f0c1d12685476d1e10af`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-45-1).
