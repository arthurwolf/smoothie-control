# Machine health — screen design history

**Source:** [health-center.yaml](health-center.yaml) · ID `universal-large-health-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6a86070ea308f3a60c2bb2c7e56c7e4431670e357f3b4c85b16ec088cf5f996f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Summary of machine health with links to alarms, connection, storage, network and observations.

- Root kind: `container`.
- Component/node kinds in current source: `button` (16), `navigate` (14), `container` (12), `text` (6), `back` (2), `icon` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Machine health`, `Machine status`, `Alarm status unavailable`, `Alarms`, `Connection`, `Files`, `Network observations`, `Diagnostics`, `All observations`, `Back`, `Stop`.
- Addressable binding references (sample): `(len(machine.alarm_messages) ?? -1) > 0 || substr(lower(machine.machine_state ?? ""), 0, 5) == "alarm"`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [Health] Machine health
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Machine health] Machine health

Outgoing authored navigation targets (sample): `alarms.yaml`, `connection.yaml`, `jobs.yaml`, `live-network.yaml`, `diagnostics.yaml`, `observation-center.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [settings.md](settings.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1507/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2142/−813).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+56/−2311).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+123/−97).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+81/−25).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 309. At 800×480 the centered Idle dominates an easily missed Alarm status unavailable line. All six routes fit, though four are unnecessarily long strips. On the 360 circle the first two actions and Files fit, with Network observations crossing the scroll edge. At 640×172 only the status block fits and at 256×144 even its alarm line is below the fold. The current positive-count or Alarm-prefix predicate correctly allows reported alarms alongside Idle and does not turn missing data into a clear state. Proposal 1: alert · revise | alarm_notice | Use a nonclosable small error alert in place of alarm_notice, binding text to the reported count or Alarm · cause unknown under the original positive predicate. Keep n10 as the stable, first Alarms push immediately adjacent; omit alert.action_text to avoid duplicate targets or changing the six-route grid. | Replacing the stable Alarms button with alert.action changes focus identity, placement and possibly hit size. The actual alert template places its action below the message even at small size. Proposal 2: label · revise | n7 / n8 | Retain centered primitive text for n7 and a separate centered, wrapping body-role n8. Use mutually exclusive warning and normal styles for unavailable versus verified no alarms, retaining missing-list, timestamp and state checks. Use a short horizontal stack on the bar only when both reports fit. | label expands to a row with growing text and does not expose text_align. Centering its parent alone does not establish centered text. Proposal 3: stack · accept | n10–n15 | On roomy rectangles use equal-grow paired rows Alarms/Connection, Files/Network observations, Diagnostics/All observations. Center each icon-caption unit and apply common page fit. At narrower chords stack long labels, keeping Alarms first. | Recovers height for meaningful status and larger targets instead of four long strips. Proposal 4: scroll_area · revise | n10 | Use one labeled vertical fill scroll_area for actual overflow, with stable status when room permits and nonshrinking destinations. On a retained short root try a compact layout stack holding existing exits beside the task, without altering route semantics or shrinking Stop. | A navigation_rail represents stateful peer destinations and is not a suitable substitute for fixed Back/Home/Stop actions. Checks/uncertainties: Test positive counts with Idle, Alarm-prefixed states at zero or missing counts, timestamp absent, valid empty list and transition to clear. No implicit acknowledgment, clearance or reset. | Check all six pushes, physical focus continuity when alarms appear, touch boundary clearance, wheel/encoder and button access to All observations, resize and Back. | Compare 800×600, 1024×600 and a larger eligible workspace independently of the small previews. | Only unavailable alarm status is shown; active alarm data, real action bounds, and whether an existing shell already announces alarms are unseen.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/health-center.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/health-center.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/health-center.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/health-center.yaml 2 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../docs/research/screen-reviews/universal-large/health-center.md). Historic evidence; reconcile actual current revision before acting.

# Machine health ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The connected and Idle values and the first two links fit. The next row is partly visible where the historical scroll marker intrudes. Recheck on the rebuilt engine. The round value clipping is tracked separately in the shared cause ledger. No machine action was used. Capture SHA-256 `b4bef397a196bb7ee6132d068dd95efc40461f799758c2f95fc9f82f3c89e49e`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. Machine health truncates at “Machine…” in the old standard header. The connected and Idle values fit in this typography. Compare the shared title repair on a fresh browser build. No machine action was used. Capture SHA-256 `d559f9bc5a82d1c56ca2bf8672048e4c3bb0bbc8d68a1a28f8e013d3d22bb3e4`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. The status area, all five links and the fixed footer are visible. The desktop layout adds a left status and shortcut rail. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `623d63316d978a9c53abe696e17cfab535f16036946c42c2d5be17053327b029`. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R29 astra-308-1: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 0/6 matching static pairs. Baseline shows Alarm · cause unknown, not supplied messages; draft rejected by native schema because alert.text is both set and bound. No after, no comparison credit. Baseline shows Idle / No alarms reported. Draft rejected by native schema before render; no healthy-control pass. Baseline shows Alarm · cause unknown, not supplied messages; draft rejected by native schema because alert.text is both set and bound. No after, no comparison credit. Baseline shows Idle / No alarms reported. Draft rejected by native schema before render; no healthy-control pass. Baseline shows Alarm · cause unknown, not supplied messages; draft rejected by native schema because alert.text is both set and bound. No after, no comparison credit. Baseline shows Idle / No alarms reported. Draft rejected by native schema before render; no healthy-control pass. No production change or workflow approval. Baseline `6a86070ea308f3a60c2bb2c7e56c7e4431670e357f3b4c85b16ec088cf5f996f`; draft `5f08d770ce71f0ff325f72e406b6055474ed1f943b1d471de77347d038646e9b`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-308-1).

### 2026-12-25 R29R astra-308-1: isolated comparison
Exact rejected R29 draft, remove only conflicting literal alert.text; original binding text and visibility, error tone and nonclosable flag remain. No action or production change. 9/9 matching static pairs. Pixel-identical compact fallback. Reported alarms: 2 fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical compact fallback. Alarm · cause unknown fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical healthy control. Idle and No alarms reported shown, no active alert or Stop shown. Existing lower navigation may be below viewport. Pixel-identical compact fallback. Reported alarms: 2 fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical compact fallback. Alarm · cause unknown fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical healthy control. Idle and No alarms reported shown, no active alert or Stop shown. Existing lower navigation may be below viewport. Actual nonclosable error alert now displays Reported alarms: 2 in bold left-aligned text, with existing separate Alarms route and visible Stop. All six existing links fit, and no close or duplicate action. Good partial wide candidate. Actual nonclosable error alert now displays Alarm · cause unknown in bold left-aligned text, with existing separate Alarms route and visible Stop. All six existing links fit, and no close or duplicate action. Good partial wide candidate. Pixel-identical healthy control. Idle and No alarms reported shown, no active alert or Stop shown. Existing lower navigation may be below viewport. No production change or workflow approval. Baseline `6a86070ea308f3a60c2bb2c7e56c7e4431670e357f3b4c85b16ec088cf5f996f`; draft `7b7b6144632de7a4d62b6a5bdcce03940020ef96f588c8b0af84955ac4697a1f`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-repair-astra-308-1).
