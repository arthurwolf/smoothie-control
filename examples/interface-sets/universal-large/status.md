# Status — screen design history

**Source:** [status.yaml](status.yaml) · ID `universal-large-status` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bee78a95ebf96676d2c3d332367b9e60682f1686ce89cbf0819e705517436300` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current machine state and axis positions, with a link to detailed observations.

- Root kind: `container`.
- Component/node kinds in current source: `container` (58), `text` (56), `navigate` (14), `button` (12), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `machine_request` (3), `progress` (3), `refresh_status` (3), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Status`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Details`, `Detailed observations`, `Refresh`, `Refresh observations`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Machine observations] Status
- Universal workspace > [Job] Job > [Turning monitor] Turning monitor > [Machine observations] Status
- Universal workspace > [Job] Job > [Drawing monitor] Drawing monitor > [Machine observations] Status

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `observation-center.yaml`, `stop.yaml`.

Direct incoming source references (9, not a reachability claim): [extensions.md](extensions.md), [job.md](job.md), [move-axis.md](move-axis.md), [observe-axis.md](observe-axis.md), [run-cnc.md](run-cnc.md), [run-laser.md](run-laser.md), [run-lathe.md](run-lathe.md), [run-plotter.md](run-plotter.md), [run-printer.md](run-printer.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2143/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+60/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3752/−2166).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2443/−3745).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+114/−270).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+170/−75).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+2/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+257/−119).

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

Catalogue case 358. At 800×480 Details and Refresh dominate the panel while X/Y/Z all truncate No reading to No read… and A alone has an oversized full-width card. The circle reduces the same important fallback to No r…; lower job facts are at a legitimate scroll boundary. The 640×172 bar shows status and the top of the action row but no positions. The 256×144 fallback shows only State/File. Idle in the rail and Waiting for status elsewhere need consistent evidence handling. Proposal 1: stack · accept | n27–n43 | Place machine state and configured primary axis stacks before Details/Refresh. Use centered axis/value pairs with small gaps, reduced passive padding, equal growth and measured minima. On round test two equal columns for four visible axes, keeping primary axes together; on wide place ABC in equal remaining cells only when configured. Preserve exact signed values, reported units and confirmed frame semantics. | Uses the space currently given to one large A tile and oversized actions for complete, comparable readings. Proposal 2: label · revise | n6 / n28 / n31 / n34 / n37 / n40 / n43 | Retain centered primitive text for the axis value where precise alignment or wrapping is required. Use separate known numeric and body-sized unavailable/stale nodes under the same mapped axis caption, with a11y axis context. Apply the positive timestamp and unknown-state rules consistently to n6 and the rail without deriving job state from machine state. | label has a bindable text prop and foreground tone, but its expanded text child has no exposed text_align, wrap or max_lines props. A centered parent alone does not guarantee centered values or readable fallback wrapping. Proposal 3: key_value · accept | Job state / Progress | Use inline pairs for secondary job state and bounded valid percentage with a local No reading or Stale fallback; keep the guarded linear bar below only when the percentage is valid. | Frees vertical room without removing job context or approximating progress. Proposal 4: alert · revise | n24 | Keep n24's refresh_status action and add pending inhibition tied to its actual delivery channel. Retain recognizable Refresh wording with adjacent persistent not-sent/no-reply alerts. Acknowledgment is not a fresh sample. Treat configurable one-second observation as a runtime requirement until supported, not an authored timer loop. | The refresh event and delivery labels exist; automatic observation support is not shown. The button has no displayed pending enable guard. Proposal 5: scroll_area · accept | Details | Use one labeled continuous viewport for secondary readings and actions after the primary observation group. On constrained fallback roots place the task before optional workspace detail; keep exits visible. | Exposes positions first without losing access to observation-center or Refresh. Proposal 6: banner · additional | Stale reported axis positions | Where stale validity exists, show one small nonclosable warning banner inside the safe column, naming affected configured axes. Keep the local stale values. Add an information/help route only if the actual matching explanation and packaged assets are verified. | Makes mixed fresh and stale positions noticeable without replacing individual readings with an undifferentiated warning. Checks/uncertainties: Compare known positive, zero, negative, high-precision, stale, null and missing-unit readings across XZ, XY, XYZ, four- and six-axis profiles. Confirm actual frame semantics; never synthesize Y or convert diameter. | Check Details pushes observation-center.yaml and Refresh sends only a guarded status query. Exercise pending, refusal, partial reply, reconnect and restoration with touch and every supported focus device. | Compare 360 chords and 640×172 task-first layouts against genuinely supported large rectangles including 800×600 and 1024×600. | No populated status, observation cadence, supported stale-help destination or definitive package cutover is shown. Rotating carousel or tab proposals would hide simultaneous primary positions.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/status.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/status.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/status.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/status.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/status.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #ranked-31
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-31). Historic evidence; reconcile actual current revision before acting.

Status: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #status-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#status-3-1). Historic evidence; reconcile actual current revision before acting.

Make machine status readable in one glance: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the live state, recover the clipped job readings on the square and landscape bar, and turn the shortest display into compact inline coordinate pairs. On the narrow portrait bar, give each axis a full-width horizontal reading instead of squeezing signed values into half-width cards above a large empty area. Keep Back and Stop fixed. Compact the large interface's state and progress summaries to expose more navigation while retaining the filename's full width. Preserve the existing round geometry and wide coordinate grouping. The unpictured short roots receive state alignment only. Verify signed decimals, six-axis configurations, waiting and alarm states, focus reveal, and the unpictured large fallback before acceptance. Check whether Idle alongside paused is intentional, whether Refresh obtains fresh observations, and which coordinate frame is displayed. Request companion destination frames to check rail consistency. Universal Large also needs a separate size-policy review because the requested threshold is above 800 × 600 and the generator currently permits 600 × 400. No behavior, wording or bindings change.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Status: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — status.md
Source: [status.md](../../../docs/research/screen-reviews/universal-large/status.md). Historic evidence; reconcile actual current revision before acting.

# universal-large status ## Compact browser status and scrolling Initial 256×144 browser viewport with synthetic machine observations. The idle state and X/Y values with their units are legible. The down marker indicates more readings. Back and Stop remain visible. The scrolled, error and long-content states need separate evidence. JPEG SHA-256 `e487ee77d1845e2beb9de1c7412079ccc9a603306c5a4ee94bfb745ca691734c`. ### Historical Universal Large round initial viewport Browser replay JPEG SHA-256 `320861ed100c3473368038fba816c356b867a6ce76f6c46a23f8a21798c7a2c3` for universal-large. The historical header truncates. Idle and X/Y are readable, with Z and A values crossing the initial scroll edge above the fixed footer. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `1d7ff5de098507b9589b1ebb86e4eeecaab5a3d37526776bc5ff1da8012da03b` for universal-large. Idle, four axis readings, unknown job state, missing progress and both observation actions fit. The status sidebar is visible. No control was activated. The [current Machine status review](../inventory/machine-health-workflow.md#machine-status-and-observations) records controller state, Refresh and Details navigation verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R26 astra-357-2: isolated comparison
Only passive bound text wrapping, max-lines and measured text roles. Exact nodes, layouts, data bindings, guards, all navigation/typed events, and wording retained; no change to data validity or machine behavior. 3/3 matching static pairs. Round resolves clipped signed X and No reading Y (both now fully visible). The pre-existing cramped bottom job rows and Stop label still remain clipped; no route or safety proof. Pixel-identical bar; neither capture shows observation tiles before scrolling, and Details/Refresh row clipped. This fitting change does not solve bar layout. Wide candidate shrinks readings substantially even though original full values fit; reject wide fit, keep original. No production change or workflow approval. Baseline `bee78a95ebf96676d2c3d332367b9e60682f1686ce89cbf0819e705517436300`; draft `6131ced02116eb43992bf78be8de5541fd7e136111889af09031292b24334da2`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r26-astra-357-2).
