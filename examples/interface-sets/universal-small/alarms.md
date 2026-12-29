# Alarms — screen design history

**Source:** [alarms.yaml](alarms.yaml) · ID `universal-small-alarms` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `378703a2daab656ec5418361864806e13a9616afd78630e7c79d2f1007afb9fc` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the alarms the controller reports, with machine state, probe and door readings, so you can see why the machine stopped or refuses to run.

- Root kind: `container`.
- Component/node kinds in current source: `container` (66), `text` (48), `button` (30), `navigate` (12), `back` (6), `icon` (6), `machine_request` (6), `refresh_status` (6), `show_dialog` (6), `status_led` (6).
- Current visible labels from authored roots (sample, not a render): `Alarms`, `Alarm status unavailable`, `State`, `Probe`, `text(machine.probe ?? "No reading")`, `Door`, `Door open`, `text(machine.door ?? "No reading")`, `Read alarms`, `Alarm observations unavailable`, `Done`, `Refresh`, `Connection`, `Back`, `Stop`.
- Addressable binding references (sample): `text(machine.probe ?? "No reading")`, `(machine.door ?? "") == "open"`, `text(machine.door ?? "No reading")`.
- Current variant roots: 5 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Machine dashboard > [Stop] Software stop > [Inspect alarms] Alarms
- Machine dashboard > [Job] Job > [Job recovery] Job recovery > [Alarms] Alarms
- Machine dashboard > [Settings] Settings and information > [Health] Machine health > [Alarms] Alarms

Outgoing authored navigation targets (sample): `connection.yaml`, `stop.yaml`.

Direct incoming source references (6, not a reachability claim): [connection-review.md](connection-review.md), [connection.md](connection.md), [diagnostics.md](diagnostics.md), [health-center.md](health-center.md), [job-recovery.md](job-recovery.md), [stop.md](stop.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+951/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2459/−468).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+32/−567).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+73/−73).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+122/−36).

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

Catalogue case 377. The 800×480 alarm area is large but its Alarm status unavailable text is tiny. State Idle, Probe No reading and Door No reading are distinct; the Refresh button has much smaller contents than Connection. The 360 circle and 256×144 micro fit all these controls, and the bar keeps its exits on the right. No active alarms are pictured. The correct decision depends on distinguishing an absent report, a verified empty report and an alarm with unknown cause. Proposal 1: alert · accept | n7 | Use a non-closable local error alert for the active alarm summary, with a bounded concise first condition or Alarm · cause unknown when the machine state begins with alarm and no message exists. Keep the full original controller strings in the reading region; include affected location, consequence and correction only when actually reported or verified. Do not use alert dismissal as acknowledgment. | Makes an active condition immediately recognizable without truncating the authoritative details or conflating it with clearance. Proposal 2: empty_state · revise | n7 | Use a foreground-styled centered primitive title for very short roots, or title-only empty_state with measured padding on roomy roots. Preserve n7's alarm-prefixed state precedence, unknown array/timestamp/mode fallback and verified empty branch. Never convert missing evidence into a green all-clear. | empty_state's neutral title defaults to muted, and size small does not remove wide padding. On micro a new centered block could displace the observations or action row. Proposal 3: scroll_area · accept | read-alarm-messages | Use one labeled vertical viewport for full controller message text in reported order, aligned for reading and wrapping long strings. Preserve the cancelable read-alarms dialog with Done as the full-text alternative and ensure it, too, permits physical reading scroll. Keep Refresh and exits outside where practical; preserve the selected reading position across harmless refreshes. | Lets the operator read more than the first alarm without relying on a transient overlay or clipped log. Proposal 4: status_led · accept | n17_door_light | Use the documented bindable on property for machine.door == open, retaining the open/closed visibility guard and a required accessible label. Keep n17's explicit door wording. Do not draw a dark lamp for unreported door state; do not infer the probe's Boolean meaning from its free-form observation. | Restores a useful visual warning without relying on color or interpreting unknown as closed. Proposal 5: key_value · revise | n10 | Use independently bound pairs for State and Probe only when their content fits, retaining explicit text fallback for long values. Place Door text and the guarded lamp in a row stack with a fixed literal accessible label. Keep the three observations aligned across rectangles and centered as measured groups on the circle. | key_value cannot host the Door LED inside its fixed head, its value is limited to 80 characters, and inline space_between would alter the currently compact centered round pairs. Proposal 6: stack · accept | n19 | Align Refresh and Connection in a measured row with consistent button fitting, maintaining the refresh label and icon role. Add Read alarms as a separate clearly labeled action only when messages exist. Preserve n19's refresh_status request and pending/no-reply/not-sent feedback, prevent overlapping refresh requests, and use the supported observation channel if verified rather than inventing updates. | Makes refresh discoverable without letting the secondary connection route dominate or hiding the manual fallback. Checks/uncertainties: Test one, several, changing and very long alarm messages, alarm-prefixed mode with no messages, absent array and timestamp, valid empty array, unexpected Door states and probe false/zero. Inspect the literal quoted on key in the actual YAML; the supplied true key is suspicious. | Keep full controller strings in their original order outside the alert's 200-character/six-line limit. Exercise the cancelable read-alarms dialog with Done and Back, physical scrolling to the last line and return without alarm clearance or acknowledgment. | Verify Refresh issues only refresh_status, suppresses duplicate pending input and distinguishes no reply from a new report. Connection and Stop remain navigation only. | Check native and Wasm typography, touch/wheel, encoder, keyboard, joystick and two-button access on all four sizes, including the added Read alarms action. | Alarm severity, location, corrective data, authoritative freshness and physical dialog scrolling are not established. The historical console-log and transient notification patterns cannot replace a durable alarm reading.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/alarms.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/alarms.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/alarms.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/alarms.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/alarms.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../docs/research/screen-reviews/universal-small/alarms.md). Historic evidence; reconcile actual current revision before acting.

# Alarms ## Historical compact browser review Headless 256×144 Material Dark preview with a synthetic connected controller. The Idle state and empty first-alarm value fit. The footer remains visible. Live alarm and long alarm-text states remain open. No machine action was used. Capture SHA-256 `ff1ca1df1402455f9370df38380123d901edac34aba950b5af378dd5961976ff`. ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and empty first-alarm value are legible. The down marker indicates more sensor content. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `ff1ca1df1402455f9370df38380123d901edac34aba950b5af378dd5961976ff`. ## Browser initial 1280×720 desktop The compact readings and disabled reset stay distinguishable. The long recovery advisory fits across the full width. This is a historical browser frame. No action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `7dc03cb1ece2189167fcd3c77118d00497026caecf9667f4bb52c0f19f38e74d`. ## Historical round alarm and axis review 360×360 engine viewport, historical browser preview, synthetic fixture. The title truncates even with denser typography. Idle, unset alarm, probe and door readings, and Refresh observations fit before the footer. [Shared title and scroll findings](../shared-causes.md). No control was activated. JPEG SHA-256 `7afca7a465d6c1c7ab6edddb83be330e864fbec7a99f9afceabdfcf74d3734f3`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R15 R15-S9 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 378703a2daab656ec5418361864806e13a9616afd78630e7c79d2f1007afb9fc. R15-S9-F4: Alarms page fits No alarms, State, Door and Refresh.; R15-S9-F5: Before click Refresh.; R15-S9-F6: After click Not sent.; R15-S9-F7: Same endpoint preserved.. See docs/research/shift-notes.html#ref-R15-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S22 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 378703a2daab656ec5418361864806e13a9616afd78630e7c79d2f1007afb9fc. R15-S22-F4: Local Alarms screen fits readbacks and Refresh.; R15-S22-F5: Before Refresh.; R15-S22-F6: Verified readback, same alarm state.. See docs/research/shift-notes.html#ref-R15-S22, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R29 astra-376-1: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 3/3 matching static pairs. Near-identical unknown-cause message, no substantive visual improvement. Supplemental. Near-identical unknown-cause message. Supplemental. Larger draft message improves signal in a huge existing panel, but layout still unnecessarily large and does not make it an error alert. No production change or workflow approval. Baseline `378703a2daab656ec5418361864806e13a9616afd78630e7c79d2f1007afb9fc`; draft `17205a692752a95081b229973ef8b9d64028dc7a2ff2659f84b53ec6b0f813b6`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-376-1).
