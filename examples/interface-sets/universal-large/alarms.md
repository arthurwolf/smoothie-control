# Alarms — screen design history

**Source:** [alarms.yaml](alarms.yaml) · ID `universal-large-alarms` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3f81aa657c66e5419a600d2cf3bdf18edc3072299e9f61b93e9bf0f59ca072a9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows the alarms the controller reports, with machine state, probe and door readings, so you can see why the machine stopped or refuses to run.

- Root kind: `container`.
- Component/node kinds in current source: `container` (45), `text` (36), `button` (15), `navigate` (14), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `machine_request` (3), `refresh_status` (3), `show_dialog` (3), `status_led` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Alarms`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Alarm status unavailable`, `Probe`, `text(machine.probe ?? "No reading")`, `Door`, `Door open`, `text(machine.door ?? "No reading")`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `text(machine.probe ?? "No reading")`, `(machine.door ?? "") == "open"`, `text(machine.door ?? "No reading")`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Prepare] Connection > [Alarms] Alarms
- Universal workspace > [Stop] Software stop > [Inspect alarms] Alarms
- Universal workspace > [Job] Job > [Job recovery] Job recovery > [Alarms] Alarms

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `connection.yaml`, `stop.yaml`.

Direct incoming source references (6, not a reachability claim): [connection-review.md](connection-review.md), [connection.md](connection.md), [diagnostics.md](diagnostics.md), [health-center.md](health-center.md), [job-recovery.md](job-recovery.md), [stop.md](stop.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1515/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+24/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2990/−753).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+45/−2227).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+162/−112).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+133/−28).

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

Catalogue case 288. The simulated 800×480 workspace shows Alarm status unavailable alongside Idle, No reading for Probe and Door, and large Refresh/Connection actions. Idle is not a clear alarm report. The 360 circle visibly truncates both No reading values; 640×172 stops near the sensor captions and 256×144 shows secondary rail facts instead of alarm content. These small examples expose eligibility/layout issues, not supported Universal Large targets. The most important source defect is n33_door_light: bindings contains true instead of the registry's on prop. Proposal 1: alert · accept | n23 | Use nonclosable error alert for reported alarms or Alarm with unknown cause; use warning for unavailable status. Bind a bounded summary and retain read-alarm-messages for the complete joined report. Preserve message-first precedence. Show only reported location, consequence and corrective information; never infer clearance from Idle. | Separates urgent, unknown and clear conditions without making dismissal look like acknowledgment. Proposal 2: empty_state · accept | n23 | Use a small neutral No alarms reported result only for a valid empty report with known non-alarm state; leave Refresh outside and keep sensor context. | A positive empty result is easier to distinguish than a generic white message tile. Proposal 3: key_value · revise | n29, n30, n32, n33 | Correct the lamp to bindings.on with the existing open comparison, retain visibility only for open/closed, and supply a literal a11y label such as Door open indicator. Put it beside the Door key_value in a row stack. Use bound text with explicit No reading and preserve unexpected reports without claiming a stale flag that is not supplied. Use complete full-width pairs where measured. | The door lamp's supplied binding is unsupported and lacks the required a11y label. Probe and Door are scalar reports here, not demonstrated validity-bearing records. key_value has no lamp slot. Proposal 4: scroll_area · accept | n23, read-alarm-messages | Put the alarm summary first in one labeled vertical body, followed by continuous full observations and sensor/actions as needed. Keep exits outside. On short layouts displace secondary job facts, not the cause; retain full-text dialog and focus return. | Supports complete inspection without paging or nested vertical scrolling. Proposal 5: key_value · additional | n14/n15/n15-progress | In the shared workspace rail, display inline Progress with a trailing percent and retained bar only for known non-null 0–100 percent data. Preserve a specific stale or missing result and the existing validated time_remaining. | Prevents the sidebar from contradicting the main alarm context or losing the percentage unit. Checks/uncertainties: Check authentic simulated message lists, multiple long alarms, Alarm-prefixed state with no messages, missing array, empty array, absent timestamp and unknown mode. Maintain message-first precedence; never infer clearance or acknowledgment from Idle. | Use static alert tones with bounded text, keeping the actual report available through the existing cancelable Read alarms dialog. Test physical reading and Done/Back focus return. Refresh sends only refresh_status; Connection and Stop are pushes. | Audit Universal Large eligibility around 800×600 and 1024×600 and larger. Verify workspace rail position, translations, dark/light contrast, touch, wheel, keyboard, rotary, joystick and buttons without shrinking the sidebar. | No populated alarm, stale-report contract, applied LED binding, full-dialog rendering or qualifying workspace capture is available. No clearance, reset or alarm-history action is supported by this excerpt.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/alarms.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/alarms.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/alarms.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/alarms.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/alarms.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #alarms-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#alarms-2-1). Historic evidence; reconcile actual current revision before acting.

Give alarm evidence room to breathe: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Keep the alarm verdict prominent and make the supporting observations readable. The square display clips both missing readings, so use smaller sensor values while retaining the larger machine state. On round and narrow portrait displays, replace the cramped three-column strip with three compact, centered label–value rows, using space currently consumed by the empty alarm card. On Universal Large, use the same horizontal pairs in the constrained diagnostics column, including the unpictured fallback, while preserving the navigation rail. Leave the normal landscape, micro landscape, short unpictured and already legible small variants unchanged. Verify active alarms, unavailable observations, conditional Read alarms controls, round-edge clearance and companion navigation frames separately. Check Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum. Unpictured sizes and refresh behavior remain unverified.

### Existing Markdown review (recorded at earlier revision) — alarms.md
Source: [alarms.md](../../../docs/research/screen-reviews/universal-large/alarms.md). Historic evidence; reconcile actual current revision before acting.

# Alarms ## Historical compact browser review Headless 256×144 Material Dark preview with a synthetic connected controller. The Idle state and empty first-alarm value fit. The footer remains visible. Live alarm and long alarm-text states remain open. No machine action was used. Capture SHA-256 `7845d754e628b676497ad369854e5bb32bc820834599474398fe8294de92ea5e`. ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and empty first-alarm value are legible. The down marker indicates more sensor content. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `7845d754e628b676497ad369854e5bb32bc820834599474398fe8294de92ea5e`. ## Browser initial 1280×720 desktop Idle, the missing alarm/sensor readings, disabled reset, and the complete recovery advisory fit beside the sidebar. This is a historical browser frame. No action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `429cdbcbae0250236f6c4a04fcfe3aa8f8dd720549fd0c3d4a70580968a0f085`. ## Historical round alarm and axis review 360×360 engine viewport, historical browser preview, synthetic fixture. The title truncates after “Alarms and”. The starting viewport shows Idle and the unset alarm and probe readings, with a visible scroll cue. [Shared title and scroll findings](../shared-causes.md). No control was activated. JPEG SHA-256 `25b99a95f06c658b0de651be0f382875932a025c63b3ad38c3cbf48706257595`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R29 astra-287-1: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 3/3 matching static pairs. Original bold two-line alarm is much clearer; draft shrinks it unnecessarily. Probe/door and Stop labels remain clipped. Original strong alarm message preferable; draft unnecessarily smaller. Probe/door readings remain below scroll. Original bold message much clearer; new small message wastes room. Reject. No production change or workflow approval. Baseline `3f81aa657c66e5419a600d2cf3bdf18edc3072299e9f61b93e9bf0f59ca072a9`; draft `fbf6746729f0d2e2c5648ea4bb67950c5897588a97a02d95aff1f663d4b5f8e8`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-287-1).
