# Job timing — screen design history

**Source:** [live-job-time.yaml](live-job-time.yaml) · ID `universal-small-live-job-time` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6266d2e826f631115b7d8d1897cec92b4331074aa84c5ff1aa0026a3efb616e8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Elapsed, remaining and processed amounts for the running job.

- Root kind: `container`.
- Component/node kinds in current source: `container` (72), `text` (54), `button` (18), `back` (6), `machine_request` (6), `navigate` (6), `refresh_status` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Job timing`, `Elapsed`, `Est. left`, `Processed`, `Total`, `Refresh`, `Refresh observations`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Detailed timing] Job timing

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1137/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+6/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2563/−618).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+20/−551).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+132/−105).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+5/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+261/−108).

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

Catalogue case 415. The existing view already distinguishes elapsed from estimated remaining and processed from total. On 800×480 the two timing values have stronger hierarchy than the byte facts, while Refresh consumes a large band. On 360 the paired cells are relatively narrow; on 256×144 compact dashes fit beside captions; the 640×172 layout has two rows of paired facts and a distinct Refresh row. All four samples lack readings. The useful improvement is consistent duration and byte interpretation, not extra charts on an unknown job. There is no phase history for a timeline, durations by category for pie/donut charts, or a sampled comparison for bar_chart. Proposal 1: time_remaining · revise | n11–n12 | Keep separately guarded time text and improve long durations to h:mm:ss or an equivalent padded human format. On larger roots a combined time_remaining in clock format may replace both facts only when both second-unit observations are valid and nonnegative, never alongside a duplicate elapsed cell. Keep explicit independent stale/no-reading fallbacks. | time_remaining implicitly reads elapsed_s.value even when omitted, so it would duplicate the separate Elapsed tile and could print stale elapsed data. Its words format does not zero-pad subordinate fields. Proposal 2: key_value · revise | Processed and Total compact pairs | Trial short inline key_value pairs only if measured width accommodates the complete value; otherwise retain the existing compact primitives or full-width rows. Validate nonnegative known byte counts and their unit contract, preserve decimal B/kB/MB formatting and stale status. Do not truncate significant digits or move Refresh offscreen unnecessarily. | key_value's head does not shrink and stacked mode aligns to start. A half-width 256 cell cannot be assumed to fit Processed plus No reading, and current expressions do not exclude negative counters. Proposal 3: label · revise | n16 and n19 | Prefer independently validated machine.job.percent when supported for the same job. If the controller contract instead guarantees coherent byte counters, label their fraction Bytes processed, computing from raw counts only with positive total and 0 ≤ processed ≤ total. Use a row with separate start caption and trailing text; prevent rounding an incomplete result to 100%. | A byte fraction is not necessarily authoritative job completion, and the excerpts do not prove synchronized counters. A separate label has no trailing-value alignment prop. Checks/uncertainties: Test independent validity and units, 0, 59, 60, 308, 3599, 3600 seconds and multi-hour durations, boundary byte rounding, very large counts and zero total. | Check all sizes with real populated simulation, paused and replaced jobs, missing or stale values. Verify only refresh_status is requested, delivery labels do not establish freshness, and all input methods reach Refresh and the fixed exits. | No populated values, synchronized sample identity, exact byte-unit contract or automatic observation channel is shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/live-job-time.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/live-job-time.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/live-job-time.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #live-job-time-1-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#live-job-time-1-0). Historic evidence; reconcile actual current revision before acting.

Give the clock the foreground: Stop · 174 × 28 → 174 × 36 px Make elapsed and remaining time the visual priority over processed and total counts. On the narrow portrait display, stack the four readings into full-width cards to use the empty vertical space and accommodate longer values. On round displays, give the clock row more room while keeping the controls inside the circular boundary. On larger panels, let the timing rows absorb spare height and keep Refresh compact. Preserve the existing short landscape rails and 144p layout. The unpictured short rectangular variants retain inline controls, with a shorter shared header to reduce scrolling. Verify actual long readings, round-edge clearance, unpictured roots and refresh capability after rendering. Review the missing portrait title symbol, raw duration formatting, percentage placement, rail continuity between destinations and Universal Large eligibility above 800 × 600 separately. No behavior or data changes.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../docs/research/screen-reviews/universal-small/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

# Job timing Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ca46c467833ba289e1bb738f0b38798feb5d235e091bfc8a4b402214a5f1856c`). Both unknown time values, both missing byte values and Refresh observations fit below the caution. Refresh was not invoked. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e5e528fe42f39b929a3e2329e18d9ec24cd7aea30404e657b059c09c6839a13a` for universal-small. Elapsed and Remaining show Unknown, and both byte counters show a missing-value dash. The historical title appears twice. The body takes the full width. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `5cf14e410ec7c68b6bb29d5806628aa5a2f1db5d8df3f48e2cfc5e0c62fd96dc` for universal-small. The historical title repeats in the lead card. The unknown-value explanation fits. Elapsed and Remaining start at the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
