# Tool — screen design history

**Source:** [tool-detail.yaml](tool-detail.yaml) · ID `universal-large-tool-detail` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `654b4c1c662558a98f89aebf7eec646863ea889d226ab04f3dbcabc9fec2672f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Request a tool change to the chosen tool (parameter) and see which tool is reported.

- Root kind: `container`.
- Component/node kinds in current source: `container` (16), `text` (16), `button` (14), `machine_request` (8), `navigate` (8), `set_tool` (8), `menu_link` (4), `alert` (2), `back` (2), `divider` (2), `icon` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Tool`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Reported tool`, `No reading`, `Selection may move the machine.`, `Tool change not permitted`, `Request tool 0`, `Request tool 1`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Turning preparation > [Tool selection] Tool selection > [T0 details] Tool

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `coordinate-systems.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tools.md](tools.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+1602/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3215/−417).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+85/−3445).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+58/−29).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+113/−94).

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

Catalogue case 363. Tool 0 and Reported tool No reading are distinguishable on 800×480 and 360, but the small movement warning and disabled Request tool 0 lack an immediately visible reason. Work coordinate systems is as prominent as the command at 800. The 640×172 bar reaches only the report and warning; the 256×144 fallback starts with the shell. The supplied target branches are specifically 0–3, not a general tool picker. Invalid parameters currently fall through to a misleading Tool 3 title. Proposal 1: key_value · accept | n24 | Combine n24/n25 as a foreground Reported tool pair with the existing known nonnegative test; distinguish stale from No reading. Keep requested T0–T3 in the title and command, validate the parameter explicitly, and show an invalid-target reason instead of falling through to Tool 3. | Makes requested versus observed identity scannable without confusing acceptance with completed change. Proposal 2: alert · accept | n26 | Retain a non-closable movement warning at readable body contrast. Add compact mutually exclusive reasons for waiting on status, active job, non-Idle, unsupported capability, pending and already reported target; preserve n5 delivery independently. Do not infer permission from capability alone. | Explains disabled actions without sacrificing the movement warning or imposing new unverified machine rules. Proposal 3: slide_to_confirm · revise | n27 | Use a deliberate target-specific review and explicit Cancel/Confirm accessible by touch and physical activation. Only trial slide_to_confirm with a verified adjustment path, short literal labels and adequate track width; otherwise use ordinary separate review actions. Preserve each literal set_tool number, complete original enable predicate, and the same-tool prohibition. Recheck validated tool membership, session, epoch and command readiness at confirmation. Invalidate any outstanding review and arming on context change or exit; no command on review entry. | Changing direct set_tool buttons to a slide is a safety/workflow change, not a drop-in replacement. Disabled slides retain arming, timeout emits neither cancel nor confirm, and physical adjustment is not guaranteed for every input. A valid parameter alone does not prove a mapped tool exists. Proposal 4: scroll_area · accept | n31 | Place report, warning, request and a smaller Work coordinate systems link in that order in one task viewport. Keep the workspace rail separate on wide roots and below the task on narrow ones; retain fixed exits. | Makes review actionable before secondary navigation while keeping coordinates accessible. Proposal 5: label · additional | n5 tool_selection_delivery | Keep pending, accepted, not sent and delivery not confirmed independently visible near the request, using concise foreground text. Qualify it as a tool-specific result only when the service correlates the request to this target. | A session-wide acknowledgment may belong to another tool and cannot establish the reported tool. Checks/uncertainties: Simulate all four tools, invalid arguments, absent or sparse inventory, same/different reported tool, stale/null observation, timestamp loss, Alarm, non-Idle, all job exclusions, capability and host denial. | Check one matching literal request only after the intended activation, no duplicate while pending, no automatic replay after reconnect or renewed eligibility. Verify Work coordinate systems pushes coordinate-systems.yaml without a request. | Check 360 and bar review fit, micro eligibility, physical button and joystick traversal, touch cancellation, focus restoration and valid context through resize. | Actual confirmation service, mapping contract and enabled-state renders are absent. The historical listbox and textarea tool-detail proposals do not match a parameter-specific consequential request or any supplied editable note.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/tool-detail.yaml 5 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/tool-detail.yaml 9 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/tool-detail.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-45
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-45). Historic evidence; reconcile actual current revision before acting.

Tool: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-large/tool-detail.yaml cyberpunk-dark · 600 px 9.20 9.51 +0.311

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-large/tool-detail.yaml · cyberpunk-dark · 600 × 450 8.52 8.29 +2.7%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-large/tool-detail.yaml · cyberpunk-dark · 600 7.84 7.22 +7.9% 38

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Tool: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../docs/research/screen-reviews/universal-large/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

# Tool detail Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ef5187183693ae31f1594ce129936dfc484db40f5e3b5645ac37914650fe190d`). Parameter 3, both warnings, and the disabled action fit. Lower navigation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e21674b871d2395a718591c5be1dcbf3be29f1e97bb0d4c42411948b7e7c3fd0` for universal-large. The physical setup warnings, muted Tool 3 request, unset reported tool reading and both related links fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `21e5d7f41e816cbac15274a86cf50a2f4daaa3c3a4ec93425ad066d751b0e888` for universal-large. Both tool-change warnings fit above the subdued request. The reported tool card starts above the fixed footer. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
