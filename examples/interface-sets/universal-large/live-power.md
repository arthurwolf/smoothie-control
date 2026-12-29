# Power observations — screen design history

**Source:** [live-power.yaml](live-power.yaml) · ID `universal-large-live-power` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5249d5fe75d9eeba47f33d673c7f516c238c1a5bf76a2fd30a8cee9d6e84ca86` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The controller's power state, voltage and current.

- Root kind: `container`.
- Component/node kinds in current source: `container` (25), `text` (20), `button` (6), `navigate` (6), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `machine_request` (2), `refresh_status` (2), `stat` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Power observations`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Refresh`, `Refresh observations`, `Power state`, `concat(text(machine.power.state ?? "No reading"), "")`, `Voltage (V)`, `Current (A)`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `concat(text(machine.power.state ?? "No reading"), "")`, `machine.power.voltage.value`, `machine.power.current.value`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Power] Power observations

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [diagnostics.md](diagnostics.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1555/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2401/−696).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+53/−2445).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+63/−25).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+111/−50).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 327. The 800×480 panel gives Power state and Voltage equally sized cards but lets Current span the entire next row, while Refresh dominates the top. On the 360 circle the title ends in observati… and the three narrow reading cells truncate both labels and missing values. The 640×172 bar initially contains only Refresh and tile edges, and 256×144 contains generic status. All supplied power observations are missing; they do not establish supply health, expected voltage, or current range. Proposal 1: key_value · accept | n25–n26 | Show Power state as a full-width inline pair, stacked when necessary. Bind the existing textual report, with explicit No reading for null/empty and no inferred healthy tone. Use n4's Power short title on the circle. | Reclaims width for the numeric peers without inventing a green supply lamp. Proposal 2: stack · accept | n28–n32 | Place Voltage and Current in equal growing columns with centered caption/value groups directly below Power state. Use two full-width rows if the complete fallback or signed value cannot fit two columns. Put Refresh after this group in constrained roots. | Makes units and values easier to compare than the current two-plus-one arrangement. Proposal 3: stat · accept | supply_voltage, supply_current | Use centered small stats in constrained variants with the same known/unit/non-null/exactness guards as the wide root. Preserve text for higher precision and for Stale with age or No reading, never round away meaningful digits. | Promotes valid values with their units while retaining precise fallback data. Proposal 4: scroll_area · revise | n22 | Use one labeled vertical fill scroll_area only for genuine overflow, with nonshrinking state and numeric groups, fade false when there is already a continuation cue, and external Back/Home/Stop. On short layouts place readings first and keep Refresh identifiable and reachable. Preserve the original refresh_status intent and result labels; prevent duplicate pending activation where delivery is tracked. | The default scroll_area fade is a fixed bottom overlay even when content fits. An always-scrolling replacement could compromise the wide comparison layout and obscure Refresh. Checks/uncertainties: Test null and empty power state, verified zero voltage/current, fractional and higher-precision reports, negative current only where supported, absent units and wrong-unit fallbacks independently. | Check both stat nodes' known, exact-two-decimal and nonnull tests; remove duplicate units from captions when the value carries V or A. Preserve the stale age calculation only with a positive compatible observed_at and nonnegative difference. | Compare 800×480, 360 round, 640×172 and 256×144 fallback behavior against eligible large rectangular dimensions. Check full title, missing phrases, signs and units in both themes. | Exercise swipe, wheel, encoder, joystick and two-button reading, Refresh pending/not-sent/uncertain and Back to Diagnostics with scroll restored. | No real supply thresholds or current ranges are established. The historical power_status proposal rounds voltage to one decimal and can show a green lamp for any nonnegative value with default thresholds; the meter proposal likewise lacks a verified range. Neither should replace the guarded stats.

### Historical comparison or proposal — component-adoption-gallery.html #power-metrics
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#power-metrics). Historic evidence; reconcile actual current revision before acting.

Read supply voltage and current: Earlier version. The screen source has changed since this capture. Large digits keep both units visible. Readings with extra precision retain their original text. No nominal supply or warning threshold is assumed. Core test 248 checks host observations across eleven interfaces, including missing and stale readings. The test only injects simulated snapshots.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/live-power.yaml 3 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/live-power.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/live-power.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/live-power.yaml 7 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/live-power.yaml 6 52.9 x 5.4

### Historical comparison or proposal — research-screen-comparisons.html #comparison-18
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-18). Historic evidence; reconcile actual current revision before acting.

Power observations: Live power puts the refresh or connection action first and makes stale or unavailable voltage and current explicit. Session transcript line 50136. Live diagnostics put Refresh or connection guidance first and label stale or unavailable voltage, current and signal readings. Before route examples/interface-sets/universal-large/live-power.yaml · source SHA-256 fd0b9d1aaaf893569385ce090789858fe1350173ddfb424ebee9ef98459ec4e6 After route examples/interface-sets/universal-large/live-power.yaml · source SHA-256 c4721373755fad5fa7bc39f6d1051279884fbc00b08b66029fa4eac4ce96e22c

### Historical comparison or proposal — panel-changes.html #sample-50
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-50). Historic evidence; reconcile actual current revision before acting.

Power observations: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #live-power-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#live-power-2-0). Historic evidence; reconcile actual current revision before acting.

Three instruments, one power check: Now fully in view — Settings, Settings · Fixed workspace rail Center each reading beneath its label so State, Voltage and Current form a coherent instrument cluster. On the narrow portrait bar, give each reading its own full-width tile to protect signed values and units, using the otherwise empty vertical space. On landscape bars, let the readings occupy the unused height beneath Refresh. Keep the compact footer, round boundaries, scrolling and large navigation rail intact. The unpictured short and small-round variants receive alignment only. Populated readings, refresh capability, rail movement between destinations and the missing portrait title symbol need separate verification. Review Universal Large eligibility on compact panels against the requested threshold above 800 × 600. The unavailable state wording and progress percentage placement require changes outside the permitted fields.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Power observations: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../docs/research/screen-reviews/universal-large/live-power.md). Historic evidence; reconcile actual current revision before acting.

# Power observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `a6966ffa1eb735ed35ffbd7ff1cc163e4a3d35e6eed06d564d3b49c2ee3bc307`). The no-switching guidance and State and Voltage labels fit. The readings start below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `1017475b4b2b9317d022f6db0f2f48497f43041e1939093d3d0059feee9edc11`). The old heading ellipsizes, but Power and the observation-only guidance fit. State and Voltage placeholders are visible. Current continues below the scroll edge. Back and Stop remain visible. This fixture leaves values unset. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `23f36e094d891d3bdfc32cb19e8ed93188ca4a44201becd7c2101dc099055af2` for universal-large. The power observation advisory, missing State, Voltage and Current, and Refresh observations fit. The status sidebar is visible. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
