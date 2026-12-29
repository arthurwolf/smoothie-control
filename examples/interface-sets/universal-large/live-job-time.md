# Job timing — screen design history

**Source:** [live-job-time.yaml](live-job-time.yaml) · ID `universal-large-live-job-time` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e4c781ed87fe253cdda15513e8651fdffcfd7a7f3621b5e5a8661762c2ce4369` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Elapsed, remaining and processed amounts for the running job.

- Root kind: `container`.
- Component/node kinds in current source: `container` (44), `text` (35), `navigate` (11), `button` (9), `menu_link` (8), `card` (4), `divider` (4), `back` (3), `icon` (3), `machine_request` (3), `refresh_status` (3), `time_remaining` (3), `progress` (2).
- Current visible labels from authored roots (sample, not a render): `Job timing`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Elapsed`, `Est. left`, `Processed`, `Total`, `Refresh`, `Refresh observations`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Detailed timing] Job timing

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1763/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+8/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3204/−850).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+242/−2729).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+178/−103).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+199/−62).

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

Catalogue case 325. At 800×480 unusually prominent left-aligned card titles compete with the smaller centered No reading values. The 360 circle makes the difference clearer: Elapsed and Est. left truncate No readi… while the byte placeholders fit. At 640×172 both time placeholders appear but the amount row and Refresh are below the fold; at 256×144 only general metadata is visible. The strict running countdown already exists, alongside fallback cards whose current unit checks are weaker. The idle fixture is not evidence of an active job or valid completion fraction. Proposal 1: time_remaining · accept | job_countdown | Bind remaining and elapsed to the respective validated job values explicitly, use clock format for long jobs and retain the running predicate. Keep n23/n26 as complementary independent fallbacks; add seconds/unit and nonnegative checks there too. Validate byte units before n32/n35 scaling and retain Stale versus No reading. | One trustworthy running summary without a fabricated ticking estimate; partial reports still expose the usable time. Proposal 2: stack · accept | n23–n35 | Use two equal-width peer rows, small internal gaps and centered value blocks. On round panels give fallback text the same safe measured role as the byte placeholders or wrap it; reduce passive padding before type. Keep the main countdown above the byte row. | Makes the comparison readable without the extra labels and area of a chart. Proposal 3: scroll_area · revise | n36 | Retain the fitting non-scrolling comparison group and visible Refresh on roomy roots. For overflow use one labeled vertical fill scroll_area with nonshrinking time and byte groups, Refresh last or fixed beside them where practical, and shell exits outside. Preserve the refresh_status action and delivery text; prevent duplicate refresh during a verified pending state. | A single permanently scrolling body would unnecessarily change the usable wide grid. The existing Refresh button changes its caption but does not itself demonstrate pending exclusion. Checks/uncertainties: Check running with both valid second observations, running with only one valid time, idle, selected, paused, resumed and completed. Show no more than one main time summary. time_remaining reads both default sources and must not silently reintroduce stale elapsed data. | Test 0, 59, 60, 308, 3599 and 3600 seconds, long durations and negatives. Use zero-padded subordinate fields, including 5m 08s, without counting panel uptime. | Verify actual byte-unit contract before scaling, 0/999/1000/999999/1000000 and rounding carry, stale versus unavailable, and preserve underlying exact counts. | Inspect all four fallback images against a larger rectangular candidate, translated captions, touch/wheel/physical reading and Refresh reveal, Back and resize. | The byte unit identifier, live populated countdown and all size-specific parent guards are not shown. Historical pie, donut, bar and timeline charts require categorical breakdowns or event history, neither demonstrated by elapsed, remaining and processed totals.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/live-job-time.yaml 3 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/live-job-time.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/live-job-time.yaml 7 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/live-job-time.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-04
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-04). Historic evidence; reconcile actual current revision before acting.

Job timing: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #live-job-time-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#live-job-time-2-1). Historic evidence; reconcile actual current revision before acting.

Give the clock the foreground: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Make elapsed and remaining time the visual priority over processed and total counts. On the narrow portrait display, stack the four readings into full-width cards to use the empty vertical space and accommodate longer values. On round displays, give the clock row more room while keeping the controls inside the circular boundary. On larger panels, let the timing rows absorb spare height and keep Refresh compact. Preserve the existing short landscape rails and 144p layout. The unpictured short rectangular variants retain inline controls, with a shorter shared header to reduce scrolling. Verify actual long readings, round-edge clearance, unpictured roots and refresh capability after rendering. Review the missing portrait title symbol, raw duration formatting, percentage placement, rail continuity between destinations and Universal Large eligibility above 800 × 600 separately. No behavior or data changes.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Job timing: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../docs/research/screen-reviews/universal-large/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

# Job timing Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c7ad5619ae593d53bdbe87d14ff1664963fe1effe9e0aa6ac3f5ac5a5f6cc653`). The full heading and the readout warning fit. Elapsed and Remaining show Unknown rather than inferred values. The byte totals require scrolling or the denser layout. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `c58d3953baa24a32edaf83b362c707190bbb499276321adff7611d021c113d31` for universal-large. Elapsed and Remaining show Unknown, and both byte counters show a missing-value dash. The historical title appears twice. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `fc9575acbdf531daca82240ab4cc74c87a61bcb6f334399648b7621f153f8efd` for universal-large. The historical title repeats in the lead card. The unknown-value explanation fits. Elapsed and Remaining start at the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R26 astra-324-2: isolated comparison
Only passive bound text wrapping, max-lines and measured text roles. Exact nodes, layouts, data bindings, guards, all navigation/typed events, and wording retained; no change to data validity or machine behavior. 3/3 matching static pairs. Round resolves previously ellipsized No reading; true elapsed, bytes and Stale remain distinct. Smaller values are a tradeoff; pre-existing clipped Stop label remains. Bar values smaller without improving existing visible elapsed/estimate fit. Lower readings still below fold; keep original role for shown case. Wide candidate shrinks previously readable values; surrounding rail file wrapping also changes with layout recomputation. Original is clearer. No production change or workflow approval. Baseline `e4c781ed87fe253cdda15513e8651fdffcfd7a7f3621b5e5a8661762c2ce4369`; draft `43fb1de0261422aa73b0aed1f1929ef5494e385e1ed9a8b11a5c2b793362beb8`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r26-astra-324-2).
