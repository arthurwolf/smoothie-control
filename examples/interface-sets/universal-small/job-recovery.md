# Job recovery — screen design history

**Source:** [job-recovery.yaml](job-recovery.yaml) · ID `universal-small-job-recovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4b189f47d68d03dce89df66376e982db471e147b3e880c30a149f2e8fbe0d163` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shows what is known about an interrupted or failed job and links to connection, alarms and the active job.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (42), `navigate` (28), `text` (21), `back` (14), `machine_request` (7), `refresh_status` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Job recovery`, `Job state unavailable`, `Job path unavailable`, `Connection`, `Refresh`, `Refresh status`, `Alarms`, `Job`, `parameters.return_to == "job" ? "Return to job" : "Job"`, `Back`, `Stop`, `Recovery`, `Connect`, `Recovery instructions and last reported job`.
- Addressable binding references (sample): `(machine.job.path ?? "") == "" ? "Job path unavailable" : concat("Last reported: ", machine.job.path)`, `parameters.return_to == "job" ? "Return to job" : "Job"`.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 27}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 29}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Job recovery] Job recovery
- Machine dashboard > [Job] Job > [Turning monitor] Turning monitor > [Job recovery] Job recovery
- Machine dashboard > [Job] Job > [Drawing monitor] Drawing monitor > [Job recovery] Job recovery

Outgoing authored navigation targets (sample): `connection.yaml`, `alarms.yaml`, `job.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [job-center.md](job-center.md), [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+642/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1965/−271).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+51/−437).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+165/−60).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+148/−51).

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

Catalogue case 404. Recovery is an evidence-and-navigation task, not a restart command. The 800×480 layout relegates No active job and Job path unavailable to two small lines above four very large tiles. All four tiles fit on 360. The 256×144 layout has little spare height and a noticeably left-aligned Job control; 640×172 has a rotated title, two rows of actions and ample horizontal reading width. The state expression currently replaces the controller observation with refresh delivery. The alternate Recovery title can also disappear during refresh. A timeline would require actual event history, and a single empty_state would wrongly conceal recovery options. Proposal 1: heading · accept | Job recovery / Recovery | Keep a permanent Job recovery heading and recovery symbol across job states. Retain a compact static Recovery title only where the longer one genuinely fails measured fit; keep rotated bar text unchanged. | Maintains orientation during a failed refresh instead of showing Not sent as the task title. Proposal 2: card · accept | n6 / n7 | Use one small-padding tonal summary surface with the reported job state first, the path below as wrapped secondary text and available corrective information nearby. Do not use the short card subtitle for long filenames. Allocate more height to this summary on 800×480 by reducing oversized tile height. | Prioritizes evidence needed for recovery while retaining the four direct routes. Proposal 3: label · revise | n6 | Use bindings.text on a foreground label for short reported states, retaining wrapping text for longer translations. Keep a distinct last-reported path in mono, handle selected without identity, requested transitions and failed explicitly, and qualify freshness only from verified observations. Never derive resumability from these facts. | A label has a 120-character bindable text prop but no documented wrapping or freshness prop. The supplied state and path do not establish recency by themselves. Proposal 4: alert · revise | Refresh | Use a titleless small alert with closable:false and concise refresh-specific bindings.text for not_sent or uncertain where it fits; otherwise an in-flow warning line. Keep the existing pending lock, dynamic button and refresh_status activation. Do not replace the last report or offer automatic retry. | A second full warning plus duplicate button feedback could crowd out job identity on 144p. Refresh is a query, not confirmation of the displayed state. Proposal 5: stack · accept | Connection / Refresh / Alarms / Job | Use equal-width stretched peers and consistent centered icon/caption alignment on 256×144 and 640×172. Preserve the four choices on 360 and distinguish the query surface from navigation. Fit the longer Return to job label across peers. | Eliminates the odd left-aligned Job while keeping the same spatial map across return paths. Proposal 6: scroll_area · revise | Job path unavailable | Use a single labeled reading viewport for wrap:char mono path text, with no ellipsis or restrictive line cap. Keep Refresh and exits outside when practical; on micro use one scrolling body if the remaining reading window would be unusable. Do not nest vertical viewports. | Scrolling the whole task body can bury the corrective query below a long path. Checks/uncertainties: Compare dashboard and job callers, including Return to job: job invokes Back once, dashboard pushes job.yaml. Connection and Alarms must push their original paths. | Exercise pending, not_sent, uncertain, acknowledgment without fresh data, late observations, session changes and missing/long paths. Refresh sends only one refresh_status when eligible. | Check final filename characters, touch scrolling, physical reading and focus reveal, resize and return at all four sizes; avoid hiding Stop. | No interrupted, failed, populated-path or return_to job render is supplied. The host freshness and delivery contracts beyond the shown bindings need confirmation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/job-recovery.yaml 4 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/job-recovery.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/job-recovery.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/job-recovery.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/job-recovery.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #job-recovery-1-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#job-recovery-1-0). Historic evidence; reconcile actual current revision before acting.

Make recovery actions a coherent four-tile cluster: Stop · 174 × 28 → 174 × 36 px The paused state and last reported file establish what needs recovery. Centering and stacking the lower pair matches the upper pair on roomy displays, making Alarms and Active job easier to find. On the narrow portrait bar, four full-width actions replace cramped half-width tiles while retaining the fixed Back and Stop row. Compact landscape and round layouts keep inline labels where height or edge clearance is limited. The smallest round and short unpictured variants need rendered checks for wrapping, key hints and focus reveal. The portrait title lacks a symbol, which cannot be restored through presentation fields. Verify observation refresh, populated alarms, unavailable states and rail continuity separately. Universal Large needs a size-policy review against the requested threshold above 800 × 600, distinct from the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — job-recovery.md
Source: [job-recovery.md](../../../docs/research/screen-reviews/universal-small/job-recovery.md). Historic evidence; reconcile actual current revision before acting.

# universal-small job recovery ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning and first inspection instruction fit. The initial down marker indicates additional content. Later cards still require a scroll check. No machine action was exercised. JPEG SHA-256 `d54308631c529f0a3b40b423cc7cbe875453f55ceca4caa238649db123e56b62`. ## Round browser consequence copy 360×360 round viewport. The heading is truncated to “After an…”. The complete warning and inspection instructions remain legible. The final link fits in the compact layout. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `1d0c3c29fe4501dea50978f28e57f592c66ff0c3182c91b1c653e52139c5c99e`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning, inspection instruction and Open relevant controls are visible simultaneously. No machine action was exercised. JPEG SHA-256 `4085e3648f8179308799be445099a3350439ab63e28f99fab1372762dc61217c`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R30 astra-403-3: isolated comparison
Passive path reading only: character wrapping with 3–4 line allowance and existing themed filename role, retaining ellipsis on overflow. Exact original path expressions including reported vs captured distinctions, all guards, labels, title, typed events, node IDs and authored layout retained. No new actions or source provenance semantics; no navigation/production change. 3/3 matching static pairs. Both versions already show full Last reported path with same line count and buttons. Different character breaks but no substantive gain. Supplemental. Full Last reported path fits two lines instead of three, giving Connection/Refresh/Alarms/Job more vertical space, Stop remains visible. Good compact candidate. Pixel-identical, long Last reported path already fits. Supplemental. No production change or workflow approval. Baseline `4b189f47d68d03dce89df66376e982db471e147b3e880c30a149f2e8fbe0d163`; draft `bd27fcdcde7267c0ef81e9f60eb60c1019a3e0101f190ef450106e57af44ea3f`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r30-astra-403-3).
