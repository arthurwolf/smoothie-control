# Status — screen design history

**Source:** [status.yaml](status.yaml) · ID `universal-small-status` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `1a7321db6bd2f7bd5154a4cfb8c2c1884b6deb4108eb6abac8ac1fe5775260da` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current machine state and axis positions, with a link to detailed observations.

- Root kind: `container`.
- Component/node kinds in current source: `text` (108), `container` (103), `button` (24), `navigate` (12), `back` (6), `icon` (6), `machine_request` (6), `progress` (6), `refresh_status` (6).
- Current visible labels from authored roots (sample, not a render): `Status`, `Waiting for status`, `Details`, `Detailed observations`, `Refresh`, `Refresh observations`, `Job state`, `Progress`, `Job progress`, `Back`, `Stop`.
- Addressable binding references (sample): `machine.job.percent.value ?? 0`.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Machine observations] Status
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Status] Status
- Machine dashboard > [Job] Job > [Turning monitor] Turning monitor > [Machine observations] Status

Outgoing authored navigation targets (sample): `observation-center.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [extensions.md](extensions.md), [job.md](job.md), [observe-axis.md](observe-axis.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1422/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5116/−905).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+190/−1082).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+216/−504).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+129/−107).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+4/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+541/−251).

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

Catalogue case 448. The supplied Status screens show Waiting for status, four configured-looking X/Y/Z/A tiles with No reading, and an apparently definite Job state Idle. The latter may have independent provenance but should not be assumed current. At 800×480 the small readings occupy big tiles with A spanning a whole row; Details and Refresh are more prominent than the observations. At 360 the two-by-two axes and paired job facts fit, as do compact inline pairs at 256×144. The 640×172 variant uses four columns and a right-hand rail. Preserve all primary axes together and keep Details as navigation rather than adding a carousel, selector, chart or simulated live value. Proposal 1: panel · accept | n12–n28 axis readings | Use one passive plain or lightly filled panel with equal growing, visible-only axis cells. On 800 try four equal columns for the shown configuration, or two balanced rows for larger sets while retaining configured primary axes together. Keep the round 2×2 and compact inline layout where it improves fit. Place the positions before oversized utility actions and preserve n6 above them; visually separate actionable surfaces with themed edges. | Makes axis positions the primary content and avoids a disproportionately large solitary A display. Proposal 2: stack · accept | X/Y/Z/A/B/C letter and value pairs | Use centered compact column stacks on roomy and round panels, row stacks on micro. Increase letter and value roles to the largest measured safe size, reserve sign and unit width and avoid ellipsis on numbers. Retain timestamp, validity, non-null and unit checks; distinguish stale from No reading and name the verified coordinate frame once. | Improves readability without rounding through a fixed-precision statistic or inventing extra axes. Proposal 3: key_value · revise | n30–n34 and n34-progress | Use one guarded percentage expression for text and the existing progress graphic: known, non-null, unit percent and 0–100. Show Stale or No reading otherwise. Use inline pairs where they fit, retaining compact text rows elsewhere. Qualify job state as last reported or unconfirmed without sufficient freshness evidence; never infer idle from a missing timestamp or a successful refresh. Add a pending repeat guard only with verified delivery ownership. Keep the original Details push and refresh_status request. | The percentage text currently tests less than its bar, and neither supplied expression checks the percent unit. The job-state binding has no shown independent freshness field. key_value inline heads can also crowd values on micro. Refresh has no shown duplicate-inhibition predicate. Checks/uncertainties: Test zero through six mapped axes, pure lathe X/Z without fabricated Y, configured-but-unobserved slots, aliases, signed extremes, zero, stale and missing units. Confirm the actual displayed coordinate frame before naming it. | Compare unknown machine status with known and unknown independent job reports, Run/Hold, all requested transitions, 0%, fractional, 100%, invalid and stale progress. Do not infer completion from the bar. | Check 800 axis growth and 360/256 compact labels with actual native fonts, theme contrast and key hints. Verify keyboard, touch, rotary, joystick and two-button access, one permitted refresh_status, delivery states, Details→observation-center.yaml, Back and recovery. | All position data is missing in the fixture. Verified frame, job-state freshness, automatic refresh support, actual mapping filters and duplicate request handling remain unresolved.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/status.yaml 2 34.2 x 4.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/status.yaml 4 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/status.yaml 2 53.6 x 3.8

### Historical comparison or proposal — panel-changes.html #ranked-32
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-32). Historic evidence; reconcile actual current revision before acting.

Status: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — panel-random-check.html #s7
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s7). Historic evidence; reconcile actual current revision before acting.

Status: Identical · 0 pixels changed (0.00%) The axes and paused job still share the same two-column readout.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal small · Status: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../docs/research/screen-reviews/universal-small/status.md). Historic evidence; reconcile actual current revision before acting.

# universal-small status ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and X/Y values with their units are legible. The down marker indicates more readings. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `db9337cb91de25c0de7b4cd5157bda3af5105a7f44c145b9a4f62fca2ebd052d`. ### Historical Universal Small round initial viewport Browser replay JPEG SHA-256 `7b7a82591dbc550402842ec6a675e91b5db6e41a687f683ee9a139bc2a26dad8` for universal-small. The header truncates. Idle, X/Y/Z, the A readout, unknown job and unset progress fit. The A suffix cuts off after “configured”. Detailed observations appears just above the scroll edge. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `75c18336d4468a934faa80ff2818f53eb054b50588d34b4d4fe8aae4a790342c` for universal-small. Idle, four axis readings, unknown job state, missing progress and both observation actions fit. The body uses the full width. No control was activated. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R26 astra-447-2: isolated comparison
Only passive bound text wrapping, max-lines and measured text roles. Exact nodes, layouts, data bindings, guards, all navigation/typed events, and wording retained; no change to data validity or machine behavior. 3/3 matching static pairs. Pixel-identical round; mixed reading and state values already fit. Pixel-identical bar; existing X, Y No reading, rotary A and job fields already visible. Wide values grow from caption to body role and remain legible in spacious cards, modest improvement; still much unused space. No production change or workflow approval. Baseline `1a7321db6bd2f7bd5154a4cfb8c2c1884b6deb4108eb6abac8ac1fe5775260da`; draft `422831b085695a7b911fba5e3574a07534b61dec985a0de2c13c6fbe259d22cb`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r26-astra-447-2).
