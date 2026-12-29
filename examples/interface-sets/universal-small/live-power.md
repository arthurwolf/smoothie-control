# Power observations — screen design history

**Source:** [live-power.yaml](live-power.yaml) · ID `universal-small-live-power` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bad233be235cf9197a05e738e2a9ce940203253e06f9c3f347b39f1e1f0eeb08` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The controller's power state, voltage and current.

- Root kind: `container`.
- Component/node kinds in current source: `container` (67), `text` (49), `button` (21), `back` (7), `machine_request` (7), `navigate` (7), `refresh_status` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Power observations`, `Refresh`, `Refresh observations`, `Power state`, `concat(text(machine.power.state ?? "No reading"), "")`, `Voltage (V)`, `Current (A)`, `Back`, `Stop`, `Power`, `concat(text(machine.power.state ?? "—"), "")`, `Volts`.
- Addressable binding references (sample): `concat(text(machine.power.state ?? "No reading"), "")`, `concat(text(machine.power.state ?? "—"), "")`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Power] Power observations

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [diagnostics.md](diagnostics.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+981/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2462/−560).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+22/−466).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+73/−30).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+10/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+256/−151).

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

Catalogue case 417. At 800×480 a very large Refresh strip precedes three equal passive tiles, with a large unused region below and captions offset from centered values. On 360 Power state and Voltage share the first row above a full-width Current tile. The 256×144 root uses short inline Power/Volts/Current labels and dashes. The 640×172 root retains three across with ample width. All supplied views show missing observations. A supply reading is not a power command or proof of health. The historical power_status and meter candidates need particular caution: power_status falls back to raw snapshot values regardless of validity and creates a green lamp by default; no safe warning thresholds, nominal voltage or meter range are supplied. Proposal 1: panel · accept | Power state / Voltage (V) / Current (A) | Use a plain stretched reading region beneath Refresh, with equal grow and basis zero for the three wide peers. Center caption/value groups together, allocate spare 800 height to readable measurements, keep the existing round two-plus-one and bar three-across arrangements. Preserve fixed navigation and usable Refresh height. | Uses the large blank area for the supply comparison rather than a bigger Refresh strip. Proposal 2: key_value · revise | n9–n16 and compact equivalents | Use inline key_value only where the measured short caption and complete bound string fit, with a separate accessible quantity name. Otherwise retain centered text pairs on existing surfaces and use compact explicit missing text that fits. Use Voltage and Current captions without duplicate unit notation when the valid values already include V or A. Keep state, voltage and current independently qualified, and preserve the timestamp-safe stale-age expression rather than reducing it to a lamp. | key_value is not a centered tile and has no compact size prop; inline mode spreads its label and value apart. Three full-width rows may cost the existing 144p action and exit clearance. Proposal 3: stat · accept | n13, n16 | On 800 present centered Voltage and Current stats only for known, non-null volt/ampere readings exactly representable at the chosen precision up to three decimals. Supply V or A, no trend or delta. Use existing full-precision text and stale/missing branches otherwise. | Improves distance readability while avoiding arbitrary meter scales or silent precision loss. Checks/uncertainties: Test zero voltage/current, a false or unfamiliar power state, negative and high-precision readings, known wrong units, missing mapping and independent stale transitions. For stat use only exact representable values with fixed V/A and a static caption; fall back without arbitrary rounding. | Check light and dark themes, long stale ages, compact row fit, 360 center alignment, and 800 actual child growth rather than enlarged empty containers. Retain reachable Refresh and separated Back/Home/Stop. | Verify only the existing refresh_status request, pending/uncertain/not_sent feedback and behavior under rapid repeated activation, keyboard, encoder, joystick, buttons and touch. Acknowledgment is not a new measurement; do not infer automatic updates. | No valid telemetry or device-specific limits are pictured. The underlying power.state type, freshness channel and existing request deduplication are not established by these excerpts.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/live-power.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/live-power.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/live-power.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/live-power.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/live-power.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #live-power-1-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#live-power-1-6). Historic evidence; reconcile actual current revision before acting.

Three instruments, one power check: Layout changes · icon stack, max height, text align Center each reading beneath its label so State, Voltage and Current form a coherent instrument cluster. On the narrow portrait bar, give each reading its own full-width tile to protect signed values and units, using the otherwise empty vertical space. On landscape bars, let the readings occupy the unused height beneath Refresh. Keep the compact footer, round boundaries, scrolling and large navigation rail intact. The unpictured short and small-round variants receive alignment only. Populated readings, refresh capability, rail movement between destinations and the missing portrait title symbol need separate verification. Review Universal Large eligibility on compact panels against the requested threshold above 800 × 600. The unavailable state wording and progress percentage placement require changes outside the permitted fields.

### Existing Markdown review (recorded at earlier revision) — live-power.md
Source: [live-power.md](../../../docs/research/screen-reviews/universal-small/live-power.md). Historic evidence; reconcile actual current revision before acting.

# Power observations Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Compact browser initial frame at 256×144 (JPEG `2c781d82806d4af04b722d8e06b425dda40af6ad06dace0b181a1b46ca97c46b`). The no-switching guidance and State and Voltage labels fit. The readings start below the scroll edge. Back and Stop stay visible. Round browser first frame at 360×360 (JPEG `33f68011d1a236ab5d23e63dbd5a39d810bb2c424030fa2be1dbf917541d6a0b`). The old heading ellipsizes, but Power and the observation-only guidance fit. State and Voltage placeholders are visible. Current and Refresh observations also fit. Back and Stop remain visible. This fixture leaves values unset. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `6875115444e02bcada0c2521127bdaf3e8d3b3bca9bd8bbb4472f4e8274db985` for universal-small. The power observation advisory, missing State, Voltage and Current, and Refresh observations fit. The body takes the full width. No control was activated. The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
