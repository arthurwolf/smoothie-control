# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `universal-large-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b1b37dd1aa5d8ef93f09214b8e6fa12035a8277c7f9997788c32474965346563` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `container` (27), `button` (18), `text` (18), `navigate` (14), `machine_request` (9), `set_work_offset` (9), `menu_link` (8), `divider` (4), `alert` (3), `back` (3), `icon` (3), `key_value` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2
- Universal workspace > [Tasks] Laser preparation > [Focus] Focus setup > [Set G59.2 Z origin…] Zero G59.2
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `coordinate-g59-2.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-g59-2.md](coordinate-g59-2.md), [laser-focus.md](laser-focus.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1490/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+119/−63).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+326/−191).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 373. The G59.2 page at 800×480 shows the consequence, accent-colored No reading, two large gray commands and Positions, but no visible explanation for the disabled commands. On the circle XY and Z fit; Positions lies beyond the scroll edge. The 640×172 strip stops after the frame, and 256×144 shows only the workspace preamble. The target must remain G59.2 even when the live frame is different. Proposal 1: key_value · revise | n25 | Use tone foreground with the existing validated n25 value expression plus Stale and No reading branches. Retain the inline pair when readable; use a local explicitly styled text row for higher caption contrast or narrow wrapping. Keep G59.2 fixed in the title, consequence and action names independently of the active-frame report. | The current key_value cannot promote its muted caption via tone, which styles only the value. A global theme-part change is disproportionate to a single confirmation. Proposal 2: alert · accept | locked_work_offset | Extend the local warning variants to cover missing timestamp, excluded job states, Alarm, non-Idle, capability absent and Z-only active-frame mismatch. Separately display session.work_coordinate_delivery with pending, not sent, uncertain and accepted semantics. Preserve all current enable predicates and host checks. | Explains why gray actions are unavailable and prevents acknowledgment being read as verified zeroing. Proposal 3: empty_state · accept | n27 | Use a small centered G59.2-specific unavailable state only when all eligible n26–n28 actions have been filtered out. Name missing Z in the Z-only route; preserve the coordinate inspection link. | Distinguishes an unconfigured axis from a blocked but configured zero operation. Proposal 4: scroll_area · accept | n29 | Use a task-first continuous region with the active pair and consequence ahead of the guarded buttons, followed by a less dominant G59.2 Positions route. Keep Back/Home/Stop outside and give disabled buttons visible surface boundaries; on the short bar use adjacent context and commands if labels fit. | Provides access to the actual decision and inspection without shrinking the text or using pages. Checks/uncertainties: Check index 8 against 7, 9, G54, invalid and stale reports, both scopes and all three callers. Scope z must expose only mapped Z and require known active index 8; all-scope must not silently switch to the reported frame. | Exercise unavailable, loading, missing mappings, normal XY, Z-only, pure-lathe XZ and mixed profiles. Check ordered original zero_axes identifiers, a literal index 8 and no unintended combined or default-axis request. | Simulate each job exclusion, Alarm, missing timestamp, non-Idle, capability absent, host denial and work_coordinate_delivery pending/not_sent/uncertain/acknowledged. Confirm feedback cannot claim verified zeroing, and changing target/controller context requires fresh review. | Verify coordinate-g59-2.yaml inspection and restored Back position through touch, wheel, rotary, joystick and buttons. Check focused button bounds over the round chord and bar, plus actual large workspace eligibility. | The controller's ability to zero an inactive G59.2, current observation freshness, and correlation of the session-wide delivery flag are not supplied. No enabled or Z-only rendering is available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/zero-g59-2.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/zero-g59-2.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/zero-g59-2.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/zero-g59-2.yaml 10 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/zero-g59-2.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-40
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-40). Historic evidence; reconcile actual current revision before acting.

Zero G59.2: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #zero-g59-2-10-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-2-10-1). Historic evidence; reconcile actual current revision before acting.

Keep the active coordinate system in sight: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Zeroing changes G59.2 without selecting it. The most useful comparison is between that destination and the reported active system, shown as G54 in the supplied fixture. Compact the readout into one centered horizontal strip and recover space from oversized gaps on square, wide and short landscape layouts. Preserve equal axis buttons, the consequence warning, disabled states, scrolling and fixed Back and Stop controls. On narrow portrait displays, retain the stacked readout and give the action group more of the unused vertical space. Leave the well-fitting round and Universal Small square layouts alone. The 144p layout retains scrolling because shrinking its already small actions would compromise usability. The unpictured short-panel variants receive the same compact readout, while the unpictured Universal Large fallback retains a stacked readout because its fixed sidebar leaves uncertain width. Verify actual readout fit, long observation labels, focus reveal, enabled and unavailable states, observation refresh and combined-axis capabilities. Universal Large needs a separate size-policy review against the requested threshold above 800 × 600, and companion frames are needed to judge rail movement. No behavior or data changes.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Zero G59.2: Job progress stays visible in the workspace while this page is open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
