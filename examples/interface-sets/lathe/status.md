# Status — screen design history

**Source:** [status.yaml](status.yaml) · ID `lathe-status` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4da73c357c5772f87f0d705617165b49cb85cc375d33382502f05bcd4cfa9172` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current machine state and axis positions, with a link to detailed observations.

- Root kind: `container`.
- Component/node kinds in current source: `text` (126), `container` (119), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `progress` (7), `refresh_status` (7).
- Current visible labels from authored roots (sample, not a render): `Status`, `Waiting for status`, `Details`, `Detailed observations`, `Refresh`, `Refresh observations`, `Job state`, `Progress`, `Job progress`, `Back`, `Stop`.
- Addressable binding references (sample): `machine.job.percent.value ?? 0`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Machine observations] Status
- Lathe operating modes > [Job] Job > [Turning monitor] Turning monitor > [Machine observations] Status
- Lathe operating modes > [Move] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis > [Machine status] Status

Outgoing authored navigation targets (sample): `shared/machine-v1/information/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [job.md](job.md), [observe-axis.md](observe-axis.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1422/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5116/−889).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+40/−189).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+252/−588).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+173/−134).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+636/−295).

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

Catalogue case 169. At 800×480 Status has a prominent Waiting for status line, large Details/Refresh controls and four centered X/Y/Z/A tiles reading No reading, yet the separate Job state says Idle. That combination can falsely imply confirmed playback. The 360 two-column layout fits all six facts but uses small axis letters; 256×144 fits compact inline pairs, and 640×172 uses four narrow cells across the body. A mapped lathe should prioritize X/Z, not inherit fixture Y. These are observations; a chart needs a history, and a gauge would impose unverified limits. Proposal 1: key_value · revise | n12–n28, n33/n34 | Retain centered primitive caption/value tiles where they already give stronger hierarchy. Use inline mono key_value only where the measured result improves compact reading. Validate mapped presence, status, validity, nonnull value and reported unit; distinguish stale and missing. Use a single Progress pair adjacent to the existing bar with identical known/non-null/percent/0–100 gating and no fallback bar. | key_value uses a muted caption, start alignment when stacked, and body or mono value text. It cannot directly strengthen its individual axis-label role or retain the large centered 800 reading style. Its public props do not expose those child styles. Proposal 2: stack · accept | X, Y, Z, A, B, C | Use stretched row stacks with equal visible-child growth, zero basis and readable minima. Place configured primary axes together first; for two-axis lathe use X and Z only. Keep four per row where measured fit allows on 800/640 and two per row on 360/256, reflowing additional configured slots. Move the axis group above the utility row if extra slots would otherwise hide a primary axis. | Allocates the available width to actual hardware rather than a fixed four-slot assumption or oversized utilities. Proposal 3: label · revise | n6, n31, n9 Refresh | Retain centered n6 text and its status check. Use a clearly labeled independent Job state with Waiting or Not reported when the snapshot is unusable, applying any verified job freshness signal separately. Keep the existing Refresh captions and add a pending lock against screen.status_refresh_delivery; retain Details and manual refresh_status. Request observation support rather than inventing a timer or freshness source. | label expands to a row whose text is not explicitly centered. The supplied job state has no independent freshness field shown; an idle string alone is insufficient evidence when the enclosing snapshot lacks status. Proposal 4: scroll_area · accept | Job state and Progress | Where additional slots or translated content overflow, use a single vertically scrollable body under the stable state/title with a visible cue and fixed exits. Keep primary axes together at entry and allow passive content to be read via physical scrolling. | Preserves signed readings and secondary progress information rather than shrinking all entries on the circle and micro panel. Checks/uncertainties: Compare timestamp absent, unknown/Unknown, Run, Hold, Alarm and changing job states. Check that an acknowledged Refresh is not displayed as a confirmed observation. | Test X/Z-only, partial remap, four and six slots, missing numeric data, signed high precision, rotary units and 0/100/invalid percent. Keep all primary configured axes together on entry. | At all sizes verify safe chord, translated fit, physical scrolling to passive facts and touch/encoder restoration after the shared overview push. Back/Home/Stop stay fixed. | The source frame of axis_slots, actual profile-filter wrappers, job freshness and automatic update facilities are not supplied.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Waiting for status plus Job state Idle; X/Y/Z each truncated No rea… while A fully readable. Synthetic fixture not appropriate evidence for physical lathe axes. recommendation: Use compact unknown glyph with accessible full meaning; prioritize actual X/Z fixture and distinguish job placeholder from fresh state.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-13
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-13). Historic evidence; reconcile actual current revision before acting.

Machine status: Machine status follows the configured axis identifiers. The hybrid lathe fixture now exposes Y, A, B and C readouts alongside X and Z. Session transcript line 27972. Reference axes, machine status, dashboards, job monitors, probing and calibration use configured axis identifiers. Homing sends the selected configured axis, and position readings show their reported units. Before route examples/interface-sets/lathe/status.yaml · source SHA-256 f19f34305e7236a6d0df538ae6edd45a1f49b18e82f8fa67ad5687c2789c03b8 After route examples/interface-sets/lathe/status.yaml · source SHA-256 b1ec487324e543580f014afc6ee206b3600a3ecbbd3a89865d2303c20426acc6 Selected rendered-source diff

### Historical comparison or proposal — panel-changes.html #ranked-30
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-30). Historic evidence; reconcile actual current revision before acting.

Status: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — astra-screen-design.html #status-1-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#status-1-5). Historic evidence; reconcile actual current revision before acting.

Make machine status readable in one glance: Now fully in view — 30 mm, 40 degree, Job state, paused Center the live state, recover the clipped job readings on the square and landscape bar, and turn the shortest display into compact inline coordinate pairs. On the narrow portrait bar, give each axis a full-width horizontal reading instead of squeezing signed values into half-width cards above a large empty area. Keep Back and Stop fixed. Compact the large interface's state and progress summaries to expose more navigation while retaining the filename's full width. Preserve the existing round geometry and wide coordinate grouping. The unpictured short roots receive state alignment only. Verify signed decimals, six-axis configurations, waiting and alarm states, focus reveal, and the unpictured large fallback before acceptance. Check whether Idle alongside paused is intentional, whether Refresh obtains fresh observations, and which coordinate frame is displayed. Request companion destination frames to check rail consistency. Universal Large also needs a separate size-policy review because the requested threshold is above 800 × 600 and the generator currently permits 600 × 400. No behavior, wording or bindings change.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-a92c06fd3a6a08e640302862
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-a92c06fd3a6a08e640302862). Historic evidence; reconcile actual current revision before acting.

lathe/status.yaml: status.yaml · synthetic-connected-idle-v1 Observed: Waiting for status plus Job state Idle; X/Y/Z each truncated No rea… while A fully readable. Synthetic fixture not appropriate evidence for physical lathe axes. Recommendation: Use compact unknown glyph with accessible full meaning; prioritize actual X/Z fixture and distinguish job placeholder from fresh state.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Lathe · Status: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../docs/research/screen-reviews/lathe/status.md). Historic evidence; reconcile actual current revision before acting.

# Status Source is `examples/interface-sets/lathe/status.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `82027682c5e5bdb81258b6f880a82b7789bbd9dc0891c2e06928aba3ff393d3b`). The historical title truncates. Idle and the X/Z readings fit. The job state and progress values reach the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `aa9f87c30a7b704861bbdf321e3738cdd714f0976511903ec2ffaa7ea26a4a5c`. Idle and the X and Z values fit above the footer. Historical desktop Lathe browser replay JPEG SHA-256 `d6805af8330ddab8c31431196f3be5e9321fde804c8bed006453b2cee8a98434`. Idle, X and Z readings and both observation actions fit. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification. ## Current compact and round browser capture disposition The retained 256×144 and 360×360 round Chromium images and the authored source match the current connected-idle catalogue. Keep the measured positions and prominent Details and Refresh actions in both initial views. The fixture shows “Waiting for status” alongside position readings. Verify the distinction between an unknown controller mode and available position telemetry before changing that wording.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
