# Status — screen design history

**Source:** [status.yaml](status.yaml) · ID `machine-v1-common-status` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a74d8c1f80e286712f282b6e91589e8adcf72a2256959cc9cbfd4bd9fe98cdb1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current machine state and axis positions, with a link to detailed observations.

- Root kind: `container`.
- Component/node kinds in current source: `text` (126), `container` (119), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `progress` (7), `refresh_status` (7).
- Current visible labels from authored roots (sample, not a render): `Status`, `Waiting for status`, `Details`, `Detailed observations`, `Refresh`, `Refresh observations`, `Job state`, `Progress`, `Job progress`, `Back`, `Stop`.
- Addressable binding references (sample): `machine.job.percent.value ?? 0`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Machine observations] Status
- Prusa: Home > [Job] Job > [Machine observations] Status
- Prusa: Home > [More controls] More controls > [Status] Status

Outgoing authored navigation targets (sample): `shared/machine-v1/information/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (7, not a reachability claim): [job.md](../../../interface-sets/cnc/job.md), [job.md](../../../interface-sets/laser/job.md), [job.md](../../../interface-sets/plotter/job.md), [job.md](../../../interface-sets/printer/job.md), [job.md](../../../interface-sets/universal/job.md), [job.md](job.md), [observe-axis.md](../information/observe-axis.md).

Shared body for 8 explicit aliases: [cnc/status.yaml](../../../interface-sets/cnc/status.md), [laser/status.yaml](../../../interface-sets/laser/status.md), [marlin/status.yaml](../../../interface-sets/marlin/status.md), [plotter/status.yaml](../../../interface-sets/plotter/status.md), [printer/status.yaml](../../../interface-sets/printer/status.md), [prusa/status.yaml](../../../interface-sets/prusa/status.md), [smoothie-glcd/status.yaml](../../../interface-sets/smoothie-glcd/status.md), [universal/status.yaml](../../../interface-sets/universal/status.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+5520/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+252/−588).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+173/−134).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+635/−294).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n42 'Machine observations' [heigh=48 grow=1 basis=180] ['shared/machine-v1/common/status.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/status.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 99. At 800×480 the four centered X/Y/Z/A tiles and two job tiles are readable, but the large Details and Refresh row precedes the actual observations. The round view has a compact 2×2 axis layout; micro uses tight inline pairs and the bar four small cells. Waiting for status alongside Job state Idle is potentially misleading: n31 maps the job state without establishing report freshness. The screenshots do not show valid coordinates or progress. Keep the rounded visual grouping; do not transplant an alternative Live inputs design. Proposal 1: stack · accept | n12–n28; n8; n9 | Group only configured slots into equal-grown rows, primary axes first beneath n6, followed by Details and Refresh where measured fit permits. Use 2×2 on round/micro and a single wide row when possible. Give peer cells basis 0 with adequate sign/unit minima and center label/value as a block. Retain the fixed navigation and bar rail. | Accelerates coordinate comparison without introducing a table or hiding an axis. Proposal 2: label · revise | n6; n12–n28 | Retain centered primitive text for measured values and captions where necessary; use foreground axis letters and the largest safe role per root. Preserve the timestamp, known, non-null and unit guards and add a separate stale path. Name the frame only with a verified source. Keep refresh_status and prevent duplicate pending activation without fabricating a periodic update. | label expands to a row with a growing text child, has no text alignment or wrapping prop, and cannot guarantee the centered metric appearance. A metric role on every compact cell can lose a sign or unit. Proposal 3: key_value · revise | n30–n34; n34-progress | Use inline Job state and Progress pairs only where measured type and width improve comparison. Retain dedicated centered text on roomy tiles if stronger. Place the exact percentage trailing the caption and bar below, sharing known/non-null/percent/0–100 conditions; show stale and missing locally. Use independently verified job observation validity, otherwise distinguish unreported from Idle. | key_value uses a muted caption and body/mono value, not the existing large centered metric. Its inline head does not shrink. A positive machine timestamp alone cannot validate an independent job report. Proposal 4: scroll_area · accept | Secondary axis and job detail region | When all configured slots or long status text cannot fit, retain the primary positions and fixed exits and use one continuous vertical viewport for remaining facts/actions with a clear overflow affordance. Do not introduce scroll on fitting fixtures solely to use the component. | Provides access to B/C and long job details without shrinking the primary readings. Proposal 5: alert · additional | Stale position condition | Where an axis explicitly reports stale, trial a concise nonclosable warning callout naming the affected axis while retaining its local Stale value. Use the existing Details push only if it leads to relevant information; do not invent a help route. | Makes stale motion context conspicuous without substituting zero or suggesting a command. Checks/uncertainties: Across eight aliases test configured X/Z, XYZ, XYZ+A, six axes and none; compare signed values, rotary units, missing units and remapping. | Check waiting versus independently reported job states, 0/100 and invalid progress, refresh denial/uncertainty and recovery. | At each size test full physical reading access, focus reveal, touch scrolling, Details→overview.yaml, Back and fixed Stop navigation. | No independent job-freshness field, observation cadence or populated alternate-host views are established. A table or stat would require additional data handling or fixed precision.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/status.yaml: 3.49-inch bar, landscape cnc/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/status.yaml: 3.49-inch bar, landscape laser/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/status.yaml: 3.49-inch bar, landscape marlin/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/status.yaml: 3.49-inch bar, landscape plotter/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/status.yaml: 3.49-inch bar, landscape printer/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/status.yaml: 3.49-inch bar, landscape prusa/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/status.yaml: 3.49-inch bar, landscape smoothie-glcd/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/status.yaml: 3.49-inch bar, landscape universal/status.yaml 2 34.2 x 4.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/status.yaml: 2.41-inch cnc/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/status.yaml: 2.41-inch laser/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/status.yaml: 2.41-inch marlin/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/status.yaml: 2.41-inch plotter/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/status.yaml: 2.41-inch printer/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/status.yaml: 2.41-inch prusa/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/status.yaml: 2.41-inch smoothie-glcd/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/status.yaml: 2.41-inch universal/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/status.yaml: 1.85-inch round cnc/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/status.yaml: 1.85-inch round laser/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/status.yaml: 1.85-inch round marlin/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/status.yaml: 1.85-inch round plotter/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/status.yaml: 1.85-inch round printer/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/status.yaml: 1.85-inch round prusa/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/status.yaml: 1.85-inch round smoothie-glcd/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/status.yaml: 1.85-inch round universal/status.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/status.yaml: 3.49-inch bar, portrait cnc/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/status.yaml: 3.49-inch bar, portrait laser/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/status.yaml: 3.49-inch bar, portrait marlin/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/status.yaml: 3.49-inch bar, portrait plotter/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/status.yaml: 3.49-inch bar, portrait printer/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/status.yaml: 3.49-inch bar, portrait prusa/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/status.yaml: 3.49-inch bar, portrait smoothie-glcd/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/status.yaml: 3.49-inch bar, portrait universal/status.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-15
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-15). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/status.yaml: Machine status: The status screen puts Details and Refresh beside controller state before the measurement list. Session transcript line 49067. Machine status puts Details and Refresh beside the controller state before the measurement list. Before route examples/interface-sets/cnc/status.yaml · source SHA-256 403e50a5593a7eebe6d05be21bbc9159efd71cfecf44932d90f8b008e9e6e06e After route examples/interface-sets/cnc/status.yaml · source SHA-256 65bc63e800e89d54e915f0e4b91f756a182b37f1453c70b017cb18546335259f Selected rendered-source diff

### Historical comparison or proposal — panel-changes.html #ranked-33
Source: [panel-changes.html](../../../../docs/panel-changes.html#ranked-33). Historic evidence; reconcile actual current revision before acting.

Status: A bar beside the percentage shows how much of the job is complete.

### Historical comparison or proposal — astra-screen-design.html #status-0-5
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#status-0-5). Historic evidence; reconcile actual current revision before acting.

Make machine status readable in one glance: Now fully in view — 30 mm, 40 degree, Job state, paused Center the live state, recover the clipped job readings on the square and landscape bar, and turn the shortest display into compact inline coordinate pairs. On the narrow portrait bar, give each axis a full-width horizontal reading instead of squeezing signed values into half-width cards above a large empty area. Keep Back and Stop fixed. Compact the large interface's state and progress summaries to expose more navigation while retaining the filename's full width. Preserve the existing round geometry and wide coordinate grouping. The unpictured short roots receive state alignment only. Verify signed decimals, six-axis configurations, waiting and alarm states, focus reveal, and the unpictured large fallback before acceptance. Check whether Idle alongside paused is intentional, whether Refresh obtains fresh observations, and which coordinate frame is displayed. Request companion destination frames to check rail consistency. Universal Large also needs a separate size-policy review because the requested threshold is above 800 × 600 and the generator currently permits 600 × 400. No behavior, wording or bindings change.

### Historical comparison or proposal — astra-screen-design.html #status-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#status-0-0). Historic evidence; reconcile actual current revision before acting.

Make machine status readable in one glance: Now fully in view — 10 mm, 20 mm, 30 mm, 40 degree Center the live state, recover the clipped job readings on the square and landscape bar, and turn the shortest display into compact inline coordinate pairs. On the narrow portrait bar, give each axis a full-width horizontal reading instead of squeezing signed values into half-width cards above a large empty area. Keep Back and Stop fixed. Compact the large interface's state and progress summaries to expose more navigation while retaining the filename's full width. Preserve the existing round geometry and wide coordinate grouping. The unpictured short roots receive state alignment only. Verify signed decimals, six-axis configurations, waiting and alarm states, focus reveal, and the unpictured large fallback before acceptance. Check whether Idle alongside paused is intentional, whether Refresh obtains fresh observations, and which coordinate frame is displayed. Request companion destination frames to check rail consistency. Universal Large also needs a separate size-policy review because the requested threshold is above 800 × 600 and the generator currently permits 600 × 400. No behavior, wording or bindings change.

### Historical comparison or proposal — astra-screen-design.html #status-0-4
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#status-0-4). Historic evidence; reconcile actual current revision before acting.

Make machine status readable in one glance: Stop · 80 × 28 → 80 × 40 px Center the live state, recover the clipped job readings on the square and landscape bar, and turn the shortest display into compact inline coordinate pairs. On the narrow portrait bar, give each axis a full-width horizontal reading instead of squeezing signed values into half-width cards above a large empty area. Keep Back and Stop fixed. Compact the large interface's state and progress summaries to expose more navigation while retaining the filename's full width. Preserve the existing round geometry and wide coordinate grouping. The unpictured short roots receive state alignment only. Verify signed decimals, six-axis configurations, waiting and alarm states, focus reveal, and the unpictured large fallback before acceptance. Check whether Idle alongside paused is intentional, whether Refresh obtains fresh observations, and which coordinate frame is displayed. Request companion destination frames to check rail consistency. Universal Large also needs a separate size-policy review because the requested threshold is above 800 × 600 and the generator currently permits 600 × 400. No behavior, wording or bindings change.

### Historical comparison or proposal — screen-layout-trials.html #saved18
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved18). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/status.yaml: Machine status: The fourth axis stretched across the panel with its value stuck to one side. Center the readings and their labels consistently.

### Historical comparison or proposal — screen-layout-trials.html #saved18
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved18). Historic evidence; reconcile actual current revision before acting.

Machine status: The fourth axis stretched across the panel with its value stuck to one side. Center the readings and their labels consistently.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Shared · common · Status: A bar beside the percentage shows how much of the job is complete.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../../docs/research/screen-reviews/cnc/status.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/status.yaml: # Live machine status Historical initial browser replay of `status.yaml` through the synthetic CNC profile. The [capture matrix](browser-capture-matrix-2.md) identifies the original default-theme scenes at 256×144, 360×360 round and 1280×720. The synthetic Idle state and X/Y positions fit. Compact scrolls before the Z/A values, while round has all four values but truncates the title and places the old indicator next to A. Capture disconnected, alarm and missing-position states. Other themes, native rendering and physical input remain open. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../../docs/research/screen-reviews/laser/status.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/status.yaml: # Status Source is `examples/interface-sets/laser/status.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `72b2d3a1cf8abe5a4bb1a8dab5b286c482eadd48abaa7d306a25a67e34b7994f`). The historical title truncates. Idle and X/Y fit. Z/A values reach the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `cce9b22fbb57d2800364a440225d03af71e76d7994e2543e6483c19787c8e6a7` for laser. The initial viewport is byte-identical to the frame documented in the [marlin status review](../marlin/status.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `d0a623ded981b452b8c60d0e084343faab7d125a7dc68794e01c8750f618bbec`. Idle and both axis values fit. Additional readings begin below the scroll cue. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../../docs/research/screen-reviews/marlin/status.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/status.yaml: # marlin status ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and X/Y values with their units are legible. The down marker indicates more readings. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `db9337cb91de25c0de7b4cd5157bda3af5105a7f44c145b9a4f62fca2ebd052d`. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/status.md#historical-round-browser-overview). No control was activated. JPEG SHA-256 `bd4a56f16a293c2447aeeb95d6b7713738b12c89a84fa1ff022fc86fceb0937e`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Idle, simulated X/Y/Z/A values, unknown job state and unset progress fit. Detailed observations and Refresh observations are visible. No control was activated. JPEG SHA-256 `cce9b22fbb57d2800364a440225d03af71e76d7994e2543e6483c19787c8e6a7`. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../../docs/research/screen-reviews/plotter/status.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/status.yaml: # plotter status ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and X/Y values with their units are legible. The down marker indicates more readings. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `20f8654c038f2d98e87d387785a23c38ac6ee8ec91f5b2cdb0489b34c1158000`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/status.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `cce9b22fbb57d2800364a440225d03af71e76d7994e2543e6483c19787c8e6a7`. ### Historical Plotter round initial view 360×360 browser viewport, scaled overview. The title truncates. Idle and X/Y fit, and Z/A values sit at the scroll edge. Exact JPEG SHA-256 `b349f83c24c223a79dd1676e5da50a07b9bc70fa960044e1cf08c4bad14f0795` for plotter. No control was activated. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../../docs/research/screen-reviews/printer/status.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/status.yaml: # Status Source is `examples/interface-sets/printer/status.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `d5b5275b7441695792ecb636391a0b41b2342d7881fba12e6deaf058718ebd44`). Idle and the X and Y readings fit. Z and A begin at the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `35f91cdc9ce4a59866d469b9bd34ca4c6d0bd06190542d5ebc060af9dc251cf7`. Idle and the X and Y readings fit. Historical desktop Printer browser replay JPEG SHA-256 `bc91086379f19b524933d6cc2ee6f5a049414eefa08e40e1f8c7e021e1e6f279`. Idle, all four positions, job state and observation controls fit. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../../docs/research/screen-reviews/prusa/status.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/status.yaml: # prusa status ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and X/Y values with their units are legible. The down marker indicates more readings. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `3363a3408641d0dcbd518540ebe84617c8d7c4a1a54ba7c814896e9d77f3dc7b`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/status.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `cce9b22fbb57d2800364a440225d03af71e76d7994e2543e6483c19787c8e6a7`. ### Historical Prusa round initial viewport follow-up 360×360 browser viewport. The historical header truncates, the Idle and X/Y readings fit, and the lower readings meet the scroll boundary. Exact JPEG SHA-256 `43a23e2ae87c31cd901f8ee74911746b24d16bf3ed96b965451a27922d1be095` for prusa. No control was activated. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../../docs/research/screen-reviews/smoothie-glcd/status.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/status.yaml: # smoothie-glcd status ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and X/Y values with their units are legible. The down marker indicates more readings. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `9651ff1d788496463544a740529d5f4a653bc6e890ce7228f13a82b522f5cf18`. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The header truncates at “Live machi…”. The Idle badge and X and Y values fit, while Z and A reach the lower body clip. See the [shared round title work](../host/round-header-fit.md). No control was activated. JPEG SHA-256 `bd4a56f16a293c2447aeeb95d6b7713738b12c89a84fa1ff022fc86fceb0937e`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/status.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `cce9b22fbb57d2800364a440225d03af71e76d7994e2543e6483c19787c8e6a7`. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../../docs/research/screen-reviews/universal/status.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/status.yaml: # Status Source is `examples/interface-sets/universal/status.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `7e7d9c84c99c741a05862357684372a62b42d2027c2a91a342d3fb1f4eb24fa3`). Idle and the X/Y values fit. Z and A reach the scroll boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `a9533f99c337edd69bfef3bd434cac1f23c79b3998c4a7a925d73ae947458bbb`. Idle and X/Y cards fit; remaining status below the fold. Historical desktop Universal browser replay JPEG SHA-256 `bc91086379f19b524933d6cc2ee6f5a049414eefa08e40e1f8c7e021e1e6f279`. Four axis values, job status and both observation controls fit. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
