# Select work system — screen design history

**Source:** [work-offset.yaml](work-offset.yaml) · ID `universal-large-work-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `98ef8d1b78bb641170433029079133e5e73ef143c34b3581bc5eddb3503abad6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See the active work coordinate system, switch between G54 to G59 and start setting an origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (60), `navigate` (44), `container` (20), `machine_request` (18), `set_work_offset` (18), `text` (12), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Select work system`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Active system: Unavailable`, `Set G54 origin…`, `Set G55 origin…`, `Set G56 origin…`, `Set G57 origin…`, `Set G58 origin…`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system
- Universal workspace > [Tasks] Milling preparation > [Select work system] Select work system
- Universal workspace > [Tasks] Turning preparation > [Select work system] Select work system

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `zero-confirm.yaml`, `zero-work-origin.yaml`, `zero-g59-1.yaml`, `zero-g59-2.yaml`, `zero-g59-3.yaml`, `coordinate-system.yaml`, `coordinate-g59-1.yaml`, `coordinate-g59-2.yaml`, `coordinate-g59-3.yaml`, `coordinate-systems.yaml`, `stop.yaml`.

Direct incoming source references (15, not a reachability claim): [coordinate-center.md](coordinate-center.md), [laser-setup.md](laser-setup.md), [machine-settings.md](machine-settings.md), [media-load.md](media-load.md), [media.md](media.md), [milling-preflight.md](milling-preflight.md), [motion.md](motion.md), [observe-axis.md](observe-axis.md), [pen.md](pen.md), [prepare.md](prepare.md), [probe.md](probe.md), [stock.md](stock.md), [turning-preflight.md](turning-preflight.md), [turning.md](turning.md), [z-offset.md](z-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1635/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+84/−28).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4933/−905).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+60/−4295).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+460/−48).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+52/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+996/−203).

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

Catalogue case 368. The 800×480 Select work system preview shows Wait for status above an Idle rail, Active system: Unavailable, nine disabled G-code buttons and a separate Inspect work systems link. The circle shows only the first two complete grid rows; the bar barely reaches the grid and micro shows shell material. The important behavior is that an inactive cell requests a frame change while its active counterpart opens inspection. These different actions presently share the same caption. Proposal 1: key_value · revise | n23 | Use a short literal Active system label and foreground bound value where both fit. Keep the integral 1–9 validation, 1–6 to G54–G59 and 7–9 to G59.1–3 mapping. Use an explicitly centered foreground text pair if the caption loses contrast. Separate Stale from No reading and never promote a request to active telemetry. | key_value can compact an inline reading but has a permanently muted caption and an 80-character value limit. A foreground tone changes only the value, not both parts. Proposal 2: alert · accept | n5 | Place the readiness reason in the task pane beside Active system. Distinguish timestamp missing, alarm, excluded job states, stale observation and capability absent. Display request delivery separately so an old accepted outcome does not hide a new block; retain uncertainty until reconciled. | Resolves the apparent Idle versus Wait for status contradiction without making Idle the only readiness check. Proposal 3: stack · revise | n35 | Retain three stable row stacks and each exact complementary visibility pair. Use explicit Select Gxx and Inspect Gxx names on roomy roots. For tight cells keep full G-code plus a verified distinct inspection symbol and full accessible action name, or reflow to fewer columns rather than ellipsize the suffix. Keep the conditional origin action visibly distinct after the grid and preserve its individual route. | The 3×3 arrangement works, but full Select and Inspect captions will not necessarily fit three cells on the 360 chord. The alternate cells are semantically different and must not swap underneath an ongoing activation. Proposal 4: scroll_area · accept | inspect-work-systems | Keep active frame and current blocking reason above a single task-first continuous viewport. Put the grid, conditional origin link and Inspect work systems inside it; retain fixed exits. Use Work system short title on constrained roots and place secondary rail facts after the task. | Makes all nine choices and inspection reachable without pagination or shrinking disabled cells into unreadable targets. Checks/uncertainties: For each reported index 1–9 and unknown/stale/invalid frames check one visible cell per pair, one original literal set_work_offset index per eligible Select and no request on inspection. Check coordinate-system.yaml arguments versus dedicated coordinate-g59-1/2/3 routes. | Check the G54 zero-confirm push, G55–G59 zero-work-origin arguments and dedicated G59.x zero pages. Test pending, acknowledgment without readback, uncertain, authority denial, Alarm and all excluded job states. | Exercise frame change during touch/focus, safe Back and G59.3 reveal via every supported input. Compare 800×600, 1024×600 and larger eligibility. | No active-frame capture or correlated session delivery is supplied. The historical coordinate table proposal lacks a live cells writer; segmented_control has only five static options and cannot preserve nine mixed command/navigation cells.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/work-offset.yaml 13 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/work-offset.yaml 13 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/work-offset.yaml 13 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/work-offset.yaml 17 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/work-offset.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-07
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-07). Historic evidence; reconcile actual current revision before acting.

Select work system: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #work-offset-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#work-offset-2-0). Historic evidence; reconcile actual current revision before acting.

Give the active coordinate system a clear visual anchor: Now fully in view — Motion, Settings, Settings · Fixed workspace rail Center the live coordinate-system readout over the preset grid and tighten the square layout’s vertical rhythm to reveal more of the inspection action. On the narrow portrait strip, let all three preset rows absorb the large unused space above Back and Stop while retaining compact secondary actions. Reduce the Universal Small title size to address the visibly truncated round heading. On Universal Large, place state and progress beside their labels to recover navigation space while retaining the full-width job name. Preserve the compact landscape action rail, the shortest layout and the already balanced dedicated round layout. The unpictured short-height and small-round variants remain unchanged because their fit is unverified. Check the revised heading against round edges, unavailable values and physical key hints in companion renders. The narrow portrait title lacks a symbol, which requires a structural change. Verify navigation rail consistency across destinations and review Universal Large eligibility on compact displays against the requested threshold above 800 × 600, separately from the generator’s 600 × 400 minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Select work system: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — work-offset.md
Source: [work-offset.md](../../../docs/research/screen-reviews/universal-large/work-offset.md). Historic evidence; reconcile actual current revision before acting.

# Work coordinate systems Historical round browser first frame at 360×360 with the synthetic profile (JPEG `033531379b5de2e8fc21976640e1b6ff7c9b3dac0c6c3e7570e256b5e9d1580b`). The heading truncates. Select coordinate system, the unknown offset index and the complete text distinguishing selection from zeroing fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `d1e439d6357426c876158e685cf361c1f88a086d3777d043176ed7c1e0d81707` for universal-large. The missing active index, separate zeroing guidance, six coordinate options and Zero work axes link fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `fb848cfc39e14faccd4c54cced5e7f57b8264211211311eb9018dde850f16ce6` for universal-large. The coordinate selector, unavailable index and separate-zeroing explanation fit above Back and Stop. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
