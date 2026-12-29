# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `marlin-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2c38017fc4cc8bdb7fb8420b08ceab003736fa66bf3820a6eedd8bb393783c2e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (8), `button` (6), `machine_request` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `navigate` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Switches`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`, `Switch on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Info screen > [Tune] Tune job > [Switches] Switches

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+494/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+10/−8).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+30/−0).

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

Catalogue case 207. The rectangular views put No switches available immediately under Switches, leaving a large blank band at 800×480 and a smaller one on 640×172. The 360 circle centers the two-line result appropriately. At 256×144 the unusually tall shell already leaves little body height. Populated rows are unseen; source shows a blank switch label and an unchecked-looking disabled thumb for unknown, non-stale readings. Neither should be mistaken for a confirmed Off state. Proposal 1: switch · revise | switch_switch | Use a nonblank literal action label and retain the visible repeated $item.label. Require verified per-device accessible association for the expanded hit button; if unavailable, retain a separate explicitly named bound primitive control with equivalent guarded action rather than a blank switch. Show the switch only for usable known switch-unit values and bind value to the reported positive test. Preserve controllability, capability, connection and host checks and the original 0/1 request. | The switch's literal label is copied into its internal full-row hit button. A surrounding device name alone is not evidence of a usable accessible name. The current fallback for unknown values can appear Off. Proposal 2: tag · accept | switch_stale / switch_off | Keep Stale visible for stale observations; show a noninteractive No reading tag for missing or invalid data instead of a switch. Keep Off alongside it under its existing independent enable checks; never offer On from an unknown observation. Use small tags on compact bodies. | Separates unknown from known Off and preserves the explicit zero-output action. Proposal 3: card · accept | switch_name / switch_switch / switch_off | Place each repeated name and its corresponding control/status in one small-padding outlined card with no duplicate header. Align name and control centers, use a visibly separate fill/border and keep the Off hit rectangle independent. Reserve a short in-row outcome line only when verified target-specific delivery is available. | Prevents reading a switch as controlling the next device; costs some row height compared with unframed text. Proposal 4: scroll_area · revise | switch_name | Keep this family's current footer on the bar and micro. Use one labeled fill-height vertical region for nonshrinking cards, with lid and footer clearance and a verified scroll indicator. Require real identity-based focus reconciliation on reorder; keep notices outside only if at least one usable row remains. | A new side shell would diverge from the displayed fixed footer, and scroll_area has no per-device focus key or automatic overflow-only cue. Proposal 5: empty_state · accept | device_list_status | Give the empty state the remaining body as a mutually exclusive sibling of the list; center at 800×480 and 640×172 as on the round view. Retain the status-dependent title, distinguish a nonzero unmapped count, and do not hide working mapped rows. | Clarifies an intentional empty result rather than an unfinished page. Proposal 6: alert · accept | locked-set-output | Use a nonclosable small warning for the existing timestamp/capability lock next to the list. Describe unsupported control separately from an actual host denial when available. Keep observed states readable and controls disabled as appropriate. | Explains why mapped devices cannot be changed without implying a connection failure. Checks/uncertainties: Compare loading, error, unavailable, mapped-empty, unmapped-only, mixed and maximum inventories; preserve the global unmapped count rather than calling every missing output a switch. | Simulate known 0, positive, stale, null, negative, wrong unit and read-only outputs. Preserve independently guarded Off only for the original fallback cases; never expose On without valid evidence. | Check the switch's full internal hit region versus the separate name and Off, touch drag cancellation, physical focus, removal, return and resize. | Verify one correct set_output per permitted activation, no optimistic state, host denial and changed-session recovery without replay. | No device-specific pending/outcome binding, accessible-label association or populated target geometry is shown. The historical toggle_button alternative also has a static label and offers no solution to unknown state or target correlation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/switches.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/switches.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/switches.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch marlin/switches.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/switches.yaml material-dark · 172 px 30.29 34.06 +3.764

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/switches.yaml vector-defense · 800 px 31.78 31.89 +0.108

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/switches.yaml · vector-defense · 800 × 480 31.32 32.62 -4.1%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/switches.yaml · material-dark · 172 × 640 32.47 30.64 +5.6%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/switches.yaml · material-dark · 172 27.64 27.08 +2.0% 34

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/switches.yaml · vector-defense · 800 28.35 26.76 +5.6% 32

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
