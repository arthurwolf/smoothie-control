# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `lathe-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3c8dfe4a0ea10c9f18d753469cc0ac93bf7d19a8730e2d1a8337e8a412f76ebb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (8), `button` (6), `machine_request` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `navigate` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Switches`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`, `Switch on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Switches] Switches

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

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

Catalogue case 170. No switches available is centered effectively on 360, but the same message sits just below the heading on 800×480, 256×144 and 640×172. The latter two use a bottom shell rather than a right rail. No populated row is pictured. Source shows an adjacent dynamic name, a blank-label switch and a separate guarded Off button. With nonstale unknown data the current switch can indicate Off even though no state is known. The control's entire expanded rectangle is an activation target. A toggle_button or a decorative LED would not resolve the distinction between observed and requested output. Proposal 1: switch · revise | switch_switch | Keep switch_name bound to $item.label and use a nonblank static switch label. Require a verified repeated-row accessibility association or flag runtime support for device-specific focus names; do not put $item.label in bindings.label. Show the controlled switch for known nonnegative switch-unit readings only, retaining the controllable, unit, capability and connection gates. Keep the existing opposite 0/1 set_output by $item.id and preserve separately guarded zero fallback where authored. Treat malformed or wrong-unit data as unavailable, not Off. | The switch's required label is a nonbindable literal and also names its internal transparent hit button. A wrapper's dynamic accessible name cannot be assumed to reach that button. A nonnegative reading in an incompatible unit is not a verified switch state. Proposal 2: tag · accept | switch_stale, switch_off | Show the existing small noninteractive Stale tag for stale data and a separate No reading tag for other invalid data. Show only the explicitly labeled Off button as the fallback action in those cases, preserving its current enable predicate and value=0 intent; make its accessible name include the device. Keep a persistent per-device pending/denied/unconfirmed result only if correlated delivery data is available. | Makes the fallback an action rather than a claim that the output is off, without weakening the guarded path to de-energize it. Proposal 3: stack · accept | switch_name, switch_switch, switch_off | Use one clearly bounded device surface per repeat with a stretched small-gap row stack, vertically centered name and control, reserved control width and growing wrapped name. At 256 or narrow round widths place a long name above its own control row rather than separating it into another tile. Do not make both a parent hit and switch fire the same event. | Prevents device/action misassociation with minimal chrome compared with a full card per output. Proposal 4: empty_state · accept | device_list_status | Give the empty branch the remaining body height between header, any actual mapping/permission notice and fixed exits. Center the existing bound small/medium empty_state as on 360. Keep the populated list top-aligned and compute emptiness after final filtering. | Fixes the stranded wide-panel message without fabricating switch rows or controls. Proposal 5: alert · accept | locked-set-output | Use a nonclosable small warning near the list for a reported unavailable control capability. Keep the positive unmet mapping count separately readable; distinguish capability absence from host rejection where the host actually reports rejection. | Explains a visible but disabled switch without implying failed communication. Proposal 6: scroll_area · accept | switch_name repeated output body | Use one vertical fill viewport for populated rows with safe round inset, visible overflow cue and separate fixed exit area. Preserve device identity, valid focus and scroll on observation changes; do not nest row scrolling. | Supports variable hardware counts while retaining readable labels and direct Off access. Checks/uncertainties: Use labeled empty, unmapped-only, one, several and maximum fixtures. Test null/negative, known zero/positive, stale, wrong unit, disconnected recovery, controllability false and host refusal. | Verify control hit bounds separately from the passive name, including row edges, drag cancellation and the switch's small 36×20 track within its 32 px minimum row. Check disabled and focused surfaces in both themes. | Inspect exact set_output ID, unit switch and 0/1 for a deliberate activation; explicit Off must never send 1. Check delayed telemetry, duplicate inputs and changing order without optimistic confirmation or cross-device feedback. | Use touch, wheel, arrows, encoder, joystick and two buttons to reach the last item, resize and return to the same device with fixed exits. | No repeat bound, item-level delivery correlation, switch value domain beyond the shown predicate or effective accessible-name support is demonstrated.

### Historical comparison or proposal — component-adoption-gallery.html #switch-error
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#switch-error). Historic evidence; reconcile actual current revision before acting.

Recognize a failed switch configuration read: The failure message explains why the switches are missing. An empty list alone used to give no reason. The device list tests distinguish failure, loading and a valid empty profile.

### Historical comparison or proposal — component-adoption-gallery.html #stale-switch
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#stale-switch). Historic evidence; reconcile actual current revision before acting.

Compare stale and current switches: Coolant has an explicit Stale label and a separate Off action. The last report no longer looks like a current On reading. The two current switches keep their reported states. No action was sent.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/switches.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/switches.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/switches.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/switches.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/switches.yaml · roobot · 800 27.59 27.42 +0.6% 33

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/switches.yaml · verre · 172 28.19 27.24 +3.4% 37

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/switches.yaml · roobot · 600 27.59 26.48 +4.1% 31

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
