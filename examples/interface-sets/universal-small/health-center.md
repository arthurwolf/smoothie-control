# Machine health — screen design history

**Source:** [health-center.yaml](health-center.yaml) · ID `universal-small-health-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b531a403720e952dfd411b9e8db4ee1e2160c2981bd4c29b875922544399e07e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Summary of machine health with links to alarms, connection, storage, network and observations.

- Root kind: `container`.
- Component/node kinds in current source: `button` (64), `navigate` (56), `container` (46), `text` (24), `back` (8), `icon` (7), `tag` (3), `toolbar` (2).
- Current visible labels from authored roots (sample, not a render): `Machine health`, `Machine status`, `Alarm status unavailable`, `Alarms`, `Connection`, `Files`, `Network observations`, `Diagnostics`, `All observations`, `Back`, `Stop`, `Health`, `Link`, `Health checks`.
- Addressable binding references (sample): `(len(machine.alarm_messages) ?? -1) > 0 || substr(lower(machine.machine_state ?? ""), 0, 5) == "alarm"`.
- Current variant roots: 7 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "round", "min_width": 320, "min_height": 320, "max_width": 479, "max_height": 479, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Health] Machine health
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Machine health] Machine health

Outgoing authored navigation targets (sample): `alarms.yaml`, `connection.yaml`, `jobs.yaml`, `live-network.yaml`, `diagnostics.yaml`, `observation-center.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [settings.md](settings.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+945/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2354/−458).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+59/−505).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+423/−318).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+355/−110).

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

Catalogue case 398. The 800×480 Machine health hub shows small centered Idle and a left-aligned Alarm status unavailable, then six destinations with excessive horizontal scan distance in the lower rows. The circle's Alarms/Link/Files toolbar and three lower destinations already fit well. On micro and the short bar Network observations sits near the scroll boundary, leaving later routes offscreen. The simulated Idle state must not imply an alarm-free machine. Proposal 1: alert · revise | alarm_notice | On roomy roots compare a small nonclosable error alert with a bounded reported condition and count or Alarm · cause unknown. Keep n10's existing navigation as the single Alarms action unless an equivalent accessible replacement is proven. Retain compact tag/text where space is limited, with exact complementary conditions for n8 and no automatic acknowledgment. | The active tag is already a useful compact status. alert.text is limited to 200 characters and six lines; moving the Alarms route into an alert risks changing focus order or duplicating its existing prominent button. Proposal 2: label · revise | n7 / n8 | Use centered foreground primitive state text or a measured centered label group. Qualify missing or invalid status evidence without replacing actual reported mode. Preserve the independent alarm-message count, alarm-prefix, timestamp and unknown-state logic, with normal or warning text for unavailable evidence and a stronger treatment only for active conditions. | label has no exposed text alignment property. Making every unavailable reading a warning could overshadow a real alarm and the supplied state expression does not check timestamp. Proposal 3: stack · accept | Files / Network observations / Diagnostics / All observations | On wide roots try three equal two-column rows: Alarms/Connection, Files/Network observations and Diagnostics/All observations. Stretch peers with equal growth, retain label/icon gaps, and remeasure the longest caption. Keep the successful round toolbar and single-column lower links. | Uses width for comparable targets instead of long strips and should expose more routes on the bar. Proposal 4: scroll_area · accept | All observations | Provide one vertical fill viewport for overflow below the fixed status group and above navigation. Include a visible continuation cue and preserve route-specific scroll position. | Keeps alarms visible while allowing access to the final diagnostics on short panels. Checks/uncertainties: Test absent, verified empty, one, many and stale message reports; an Alarm-prefixed state without cause must not appear clear. Check active alarm persistence while scrolling and returning from Alarms. | Trace six pushes to alarms.yaml, connection.yaml, jobs.yaml, live-network.yaml, diagnostics.yaml and observation-center.yaml. No reset, acknowledgment, restart or file execution from hub navigation. | Compare 800 and bar paired rows with the longest translated Network observations and All observations labels. Inspect the 360 toolbar's scrolling tools slot and fixed exit chord, micro focus reveal, keyboard, joystick, rotary, buttons and swipe return. | No active alarm fixture, severity contract or host alert announcement behavior is demonstrated. The historical CNC health-center alert proposal is plausible here, but measured benefit over the existing count tag remains open.

### Historical comparison or proposal — component-adoption-gallery.html #health-count
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#health-count). Historic evidence; reconcile actual current revision before acting.

See outstanding alarms during a hold: The outlined count is centered under Hold, directly above the Alarms link. No cause is inferred from the machine state. Core test 206 checks both entry paths, the alarm overlay and return to normal reports. The round Stop caption remains truncated in both views.

### Historical comparison or proposal — component-adoption-gallery.html #health-tools
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#health-tools). Historic evidence; reconcile actual current revision before acting.

Open All observations from Health: Putting Files beside Alarms and Link brings All observations into view without scrolling. Simulated focus navigation reached and opened All observations at 320 and 360 pixels.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/health-center.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/health-center.yaml 7 12.4 x 4.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/health-center.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../docs/research/screen-reviews/universal-small/health-center.md). Historic evidence; reconcile actual current revision before acting.

# Machine health ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The connected and Idle values and the first two links fit. The next row is partly visible where the historical scroll marker intrudes. Recheck on the rebuilt engine. The round value clipping is tracked separately in the shared cause ledger. No machine action was used. Capture SHA-256 `2a5f42d76e6319f31eec25c7932f620279cb51f47057a079dfa13ef75ae27bab`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. The compact typography preserves both words of Machine health. All five links and both actions fit. No machine action was used. Capture SHA-256 `dca77cb729e6bbd26cff93bc2938277a6b792a81a40eed5541326dafe532aa62`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. The status area, all five links and the fixed footer are visible. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `5ef9008055ded3d9edc9d571cf66a39d492908211c236a42952f7eb36500dd0f`. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence. ### Current medium round disposition Improved and verified at 320–479 px round. The first-view actions and the fixed footer have larger targets. The Link label keeps the full accessible connection name. See the [render, navigation and pack evidence](../inventory/catalogue-capture-recovery.md#universal-small-medium-round-guides).

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R15 R15-S9 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 b531a403720e952dfd411b9e8db4ee1e2160c2981bd4c29b875922544399e07e. R15-S9-F3: Machine health shows no alarms and partial lower list.. See docs/research/shift-notes.html#ref-R15-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S22 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 b531a403720e952dfd411b9e8db4ee1e2160c2981bd4c29b875922544399e07e. R15-S22-F3: Health shows no alarm.; R15-S22-F7: Back highlights Alarms.. See docs/research/shift-notes.html#ref-R15-S22, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R29 astra-397-1: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 0/6 matching static pairs. Baseline shows Alarm · cause unknown, not supplied messages; draft rejected by native schema because alert.text is both set and bound. No after, no comparison credit. Baseline shows Idle / No alarms reported. Draft rejected by native schema before render; no healthy-control pass. Baseline shows Alarm · cause unknown, not supplied messages; draft rejected by native schema because alert.text is both set and bound. No after, no comparison credit. Baseline shows Idle / No alarms reported. Draft rejected by native schema before render; no healthy-control pass. Baseline shows Alarm · cause unknown, not supplied messages; draft rejected by native schema because alert.text is both set and bound. No after, no comparison credit. Baseline shows Idle / No alarms reported. Draft rejected by native schema before render; no healthy-control pass. No production change or workflow approval. Baseline `b531a403720e952dfd411b9e8db4ee1e2160c2981bd4c29b875922544399e07e`; draft `515c36b55202575e4978138a8ed72e5511b0936afb30782c7f4d41d102820663`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-397-1).

### 2026-12-25 R29R astra-397-1: isolated comparison
Exact rejected R29 draft, remove only conflicting literal alert.text; original binding text and visibility, error tone and nonclosable flag remain. No action or production change. 9/9 matching static pairs. Pixel-identical compact fallback. Reported alarms: 2 fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical compact fallback. Alarm · cause unknown fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical healthy control. Idle and No alarms reported shown, no active alert or Stop shown. Existing lower navigation may be below viewport. Pixel-identical compact fallback. Reported alarms: 2 fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical compact fallback. Alarm · cause unknown fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical healthy control. Idle and No alarms reported shown, no active alert or Stop shown. Existing lower navigation may be below viewport. Actual nonclosable error alert now displays Reported alarms: 2 in bold left-aligned text, with existing separate Alarms route and visible Stop. All six existing links fit, and no close or duplicate action. Good partial wide candidate. Actual nonclosable error alert now displays Alarm · cause unknown in bold left-aligned text, with existing separate Alarms route and visible Stop. All six existing links fit, and no close or duplicate action. Good partial wide candidate. Pixel-identical healthy control. Idle and No alarms reported shown, no active alert or Stop shown. Existing lower navigation may be below viewport. No production change or workflow approval. Baseline `b531a403720e952dfd411b9e8db4ee1e2160c2981bd4c29b875922544399e07e`; draft `20ba08621fdf0c5ecebbe0ed740f5d80a7fa6165bab861bb6338fbc34c39f5bc`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-repair-astra-397-1).
