# Override adjustment — screen design history

**Source:** [override-adjust.yaml](override-adjust.yaml) · ID `universal-large-override-adjust` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ea7e21ccf929944dc62752f45f6406b18bc2c5eadaa8c1bd8ad13188048a0964` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Change one running override (feed, flow or laser speed, chosen by parameter) in steps.

- Root kind: `container`.
- Component/node kinds in current source: `button` (32), `set_state` (24), `container` (22), `text` (17), `navigate` (15), `icon` (9), `machine_request` (6), `number_input` (6), `set_override` (6), `slider` (6), `menu_link` (4), `back` (3), `divider` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Override adjustment`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Now · no reading`, `5%`, `Requested percentage`, `Feed %`, `Flow %`, `Speed %`, `Presets`, `Set request from preset`, `Apply`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed %") : (parameters.override == "flow") ? ("Flow %") : ("Laser %")`, `session.operator_feed_percent ?? 100`, `session.operator_flow_percent ?? 100`, `session.operator_speed_percent ?? 100`, `range_operator_feed_percent`, `range_operator_flow_percent`, `range_operator_speed_percent`, `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.overrid`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))", "priority": 1}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment
- Universal workspace > [Job] Job > [Turning monitor] Turning monitor > [Adjust feed] Override adjustment
- Universal workspace > [Job] Job > [Drawing monitor] Drawing monitor > [Adjust feed] Override adjustment

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `override-presets.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`.

Direct incoming source references (8, not a reachability claim): [override-overview.md](override-overview.md), [override-presets.md](override-presets.md), [run-cnc.md](run-cnc.md), [run-laser.md](run-laser.md), [run-lathe.md](run-lathe.md), [run-plotter.md](run-plotter.md), [run-printer.md](run-printer.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+3881/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5636/−2520).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+301/−5436).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+49/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+2/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+276/−125).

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

Catalogue case 340. The simulated Feed % screen juxtaposes Now · no reading and Choose a value with a dominant editable 100 and mid-track thumb. At 800×480 the two 5% actions are spacious but Presets and disabled Apply are oversized relative to the missing controller context. At 360 the comparison wraps awkwardly. At 640×172 the exact field and step row are bisected; at 256×144 the workspace facts come first. The initial 100 is an editing default, not a reported or committed draft. Flow and speed are mutually excluded at dispatch even when their separate capabilities are affirmative. Proposal 1: key_value · accept | override-now-next | Show Reported and Draft as distinct directly bound pairs. Require known non-null telemetry for Reported, show Stale separately, and display Choose a value for an unset draft. Identify the initial 100% field as an editing default, not an applied reading. Use compact inline rows or two equal peers with full measured fit. | Removes the contradiction between the dominant 100 and missing controller data, especially on the circle. Proposal 2: slider · accept | range_operator_feed_percent, range_operator_flow_percent, range_operator_speed_percent | Place the labeled slider on the left and contrasting existing exact field on the right, about one quarter of usable row width. Keep the ±5% buttons as equal signed peers immediately adjacent to the edit group. Preserve target-specific session keys and draft-only change actions. Validate each authored 0–200 range and one-percent step against its actual controller contract before enabling it. | Connects the track to the exact number and retains fast five-point changes without sending on drag. Proposal 3: alert · revise | override-blocked, n7 | Use a short nonclosable warning for missing or unsupported overall/target capability, conflicting flow/speed capabilities and verified not-sent/uncertain delivery. Keep a separate ordinary line for pending or accepted and a local No draft indication for null. Retain each Apply predicate including range and pending checks; revalidate session, epoch, applicable profile and authority before activation. Do not infer support from a painted slider or confirmed effect from acceptance. | The original override-blocked expression omits the flow/speed conflict. The existence of a disabled Apply does not itself prove host denial or an invalid draft, and the delivery key lacks demonstrated controller correlation. Proposal 4: scroll_area · accept | Presets | On constrained roots use one vertical viewport for comparison and editing; reserve Presets/Apply and fixed exits where possible. On the short bar arrange reported/draft and the editor side by side first. Maintain the existing Presets parameter and extruder/laser visibility checks. | Provides complete controls rather than a clipped draft row while retaining short routes to presets. Proposal 5: empty_state · additional | unavailable-reason, n10, n11 in unavailable roots | Where it preserves the existing action size, use mutually exclusive small centered states with short profile-specific bound titles and literal Available tools or Machine configuration actions pushing extensions.yaml or discovery.yaml respectively. Retain the override-specific heading and external exits. | Distinguishes a missing profile from a supported parameter with no draft, without creating or applying a value. Checks/uncertainties: Test all three parameter values, invalid input, pure lathe versus extruder/laser profiles, missing and simultaneous capabilities. Establish what override.speed means before aligning Laser and Speed wording. | Check 0, 100, 200, fractional telemetry, saved nondefault values and independent session keys. Ensure exact entry, ±5, slider movement and preset navigation send nothing; only eligible Apply sends the matching set_override target/percent. | Check Presets guard and argument, physical adjustment versus focus, touch cancellation, resize, Back, denial, reconnect and new-context review. | Only Feed is pictured; independent controller ranges, laser interpretation and session-delivery lifetime are not established. A knob would not resolve the misleading initial draft or replace exact entry.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/override-adjust.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/override-adjust.yaml 11 0.0 x 35.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/override-adjust.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-02
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-02). Historic evidence; reconcile actual current revision before acting.

Feed override: Drag to set the draft or type the exact value. Apply still sends the request.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Feed override: Drag to set the draft or type the exact value. Apply still sends the request.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../docs/research/screen-reviews/universal-large/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

# Feed % Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3e48333f56a1da491c5ed6e0afc374c4f358685a907ea23296bc9cb85e8fe425`). The editor presents the requested percentage, symmetric decrement and increment, and a separate dimmed Apply control. More readouts follow in the scroller. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical initial 1280×720 desktop image match The retained JPEG is byte-identical to the [reviewed initial frame](../universal-large/adjust-feed.md#historical-desktop-browser-overview). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `877f6f2e059476017392bc8132be1fd53e77b5d3d7f659c21fccddf9833b3699`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `045d83ffdb7a2fd87fc43199a941700dfee6c116c21db045d824fcfc4d0ad4c5` for universal-large. The value, signed adjustments and Apply fit above the scroll cue. Back and Stop stay visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
