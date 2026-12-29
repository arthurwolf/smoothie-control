# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `universal-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fd627fcc8c0b4d26bcebe15747bdbff6384112514086d2e3b2b21625273b8402` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (8), `button` (6), `machine_request` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `navigate` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Switches`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`, `Switch on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Tune] Tune job > [Switches] Switches

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+494/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+10/−8).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+31/−1).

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

Catalogue case 507. The simulated empty Switches view is centered on 360 round but stranded directly under the heading at 800×480, 256×144 and 640×172. The bar uses a bottom shell here, unlike several Universal screens. Populated rows are unseen. In source, the small switch has a blank literal label and can paint an unknown non-stale value as an off thumb. Its absolute hit button covers the switch root, not the neighboring name. Off is a separate request in unreported states. Unlike a toggle_button or color_picker, the controlled switch is appropriate for a verified binary output. Proposal 1: empty_state · accept | device_list_status | Center the empty-state group in the available body on 800 and short rectangles as on the round root, reserving header, active notices and exits first. Derive emptiness from the final usable mapped-record visibility conditions; retain distinct loading, error, ready-empty and unavailable messages. | Explains an intentional empty panel without a misleading blank workspace or invented output. Proposal 2: card · accept | switch_name / switch_switch / switch_off | Repeat a small-padding outlined card per output with the bound name as a child, not a static card title. Align name, status and control centers on the same surface; allow a second line for long names. Keep individual identity and the actual switch hit rectangle distinct from adjacent rows. | Reduces wrong-device activation compared with detached names and a remote column of small controls. Proposal 3: switch · revise | switch_switch | Show switch_switch only for known nonnegative switch-unit observations. Retain its observation-driven value and full controllable/unit/capability/connection checks and existing change request for the same $item.id. Use a meaningful literal label and verify repeated focus-context association with switch_name on the generated hit; if unavailable retain a dynamically named primitive action with equivalent safeguards or require accessible-name support before adoption. Keep the original independently guarded Off for missing/stale values. Never offer On from unknown or invalid units. | switch.label is not bindable; the generated hit button copies that literal, and a generic Output does not identify which device will change. Per-row focus-context resolution and pending delivery are unproven. Proposal 4: tag · accept | switch_stale | Use mutually exclusive small nonclosable tags for Stale and No reading; where a known value cannot be controlled, identify read-only status separately. Do not let the tag replace the observed state or the fallback Off command. | Distinguishes lack of observation from an actual off state without relying on color. Proposal 5: alert · accept | locked-set-output / unmapped_outputs | Use a compact nonclosable warning for a reported lack of control capability and a concise bound unmapped count when positive. Keep missing mapping distinct from permission denial and avoid implying the host has denied a request merely because capability is absent. | Explains why activation is unavailable without hiding valid readings. Proposal 6: scroll_area · accept | switch_name | Place populated cards in one labeled vertical fill viewport with fixed exits and an overflow cue. In the short landscape root consider the established right exit rail if it increases full rows without changing navigation. | Keeps names and controls readable instead of shrinking repeated switches to fit. Checks/uncertainties: Inspect actual card children, using bound name text rather than card.title and a small-gap row for status and control. Compare 32 px small and 44 px medium switch hit regions with one, several and maximum outputs. | Test known zero, positive, missing, negative, stale and wrong-unit records, mixed controllability and unmapped counts. Read-only state must not conceal the reported value. | Verify simulated set_output uses the unchanged output_id and unit:switch, opposite 0/1 only for fresh known observations, and guarded zero alone for fallback Off. Check rapid input, rejection and uncertainty without optimistic state. | Test physical focus, swipe cancellation, reorder, removal, detour, resize and recovery; keep switches isolated from adjacent Off targets. | Repeated parent structure, host request correlation, pending suppression, accessible context propagation and real control sizes require populated evidence.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/switches.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/switches.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/switches.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/switches.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml retro · 800 px 35.00 36.73 +1.723

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml material-dark · 600 px 32.71 33.39 +0.685

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml retro · 600 px 32.32 32.63 +0.312

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml material-dark · 800 px 31.19 31.47 +0.274

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml verre · 360 px 31.45 31.52 +0.070

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · retro · 800 × 480 31.66 31.65 +0.0%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · retro · 600 × 450 32.72 31.88 +2.6%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · verre · 360 × 360 32.14 31.22 +2.9%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · material-dark · 800 × 480 32.18 30.70 +4.6%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · material-dark · 600 × 450 33.99 32.08 +5.6%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · verre · 360 26.72 27.36 -2.4% 27

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · material-dark · 800 27.61 27.44 +0.6% 30

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · retro · 800 27.68 27.21 +1.7% 27

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · material-dark · 600 28.73 27.54 +4.1% 35

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · retro · 600 28.76 27.32 +5.0% 38

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/switches.yaml · verre · 360 31.06 29.64 13/20

### Historical comparison or proposal — astra-screen-design.html #switches-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#switches-0-1). Historic evidence; reconcile actual current revision before acting.

Give switch names room to breathe: Off · 56 × 28 → 56 × 36 px The immediate decision is which output to toggle and whether it is already on. The 172-pixel portrait layout leaves only 12 pixels for the device name in the standard rows. Reduce horizontal overhead and allow names to wrap while keeping Off and the toggle together. Compact rows also expose more devices on the 144-pixel and 172-pixel landscape displays. On round displays, enlarge the switch action and separate rows without widening the cluster toward the curved edges. Keep the large display's existing device rows and make its progress readout inline to expose more navigation. Preserve Back, Stop and scrolling throughout. The tradeoff is less padding on ordinary rectangular panels. Verify wrapped names, physical key hints, round edges and the largest displays in additional renders. Only two off-state devices are pictured. Request populated on-state, unmapped, empty and unsupported examples, confirm observation refresh and configured device coverage, and compare companion destinations for rail movement. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #switches-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#switches-0-0). Historic evidence; reconcile actual current revision before acting.

Give switch names room to breathe: Layout changes · gap, height, padding The immediate decision is which output to toggle and whether it is already on. The 172-pixel portrait layout leaves only 12 pixels for the device name in the standard rows. Reduce horizontal overhead and allow names to wrap while keeping Off and the toggle together. Compact rows also expose more devices on the 144-pixel and 172-pixel landscape displays. On round displays, enlarge the switch action and separate rows without widening the cluster toward the curved edges. Keep the large display's existing device rows and make its progress readout inline to expose more navigation. Preserve Back, Stop and scrolling throughout. The tradeoff is less padding on ordinary rectangular panels. Verify wrapped names, physical key hints, round edges and the largest displays in additional renders. Only two off-state devices are pictured. Request populated on-state, unmapped, empty and unsupported examples, confirm observation refresh and configured device coverage, and compare companion destinations for rail movement. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved38
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved38). Historic evidence; reconcile actual current revision before acting.

Switches: The switch was visually far from its name. A shared row surface connects each label, Off action and toggle.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
