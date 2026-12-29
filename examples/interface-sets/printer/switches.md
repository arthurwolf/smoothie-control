# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `printer-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9477fa2e89e7d9de532e76ba90ad183d8704dae86231217a73dc3d88e422461b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (8), `button` (6), `machine_request` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `navigate` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Switches`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`, `Switch on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Printer dashboard > [Job] Job > [Tune] Tune job > [Switches] Switches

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

Catalogue case 251. At 800×480 No switches available sits directly beneath Switches with almost the entire body unused. The 640×172 and 256×144 views also use the rectangular heading/footer treatment. The 360 circular view already centers its two-line result. No mapped device is shown. In source, a missing non-stale value can produce a disabled off-looking switch beside the actual Off request; the whitespace label also gives its expanded hit button an unusable name. Proposal 1: empty_state · accept | device_list_status | Center the fallback in remaining rectangular body space instead of just below the heading. Preserve the round two-line presentation and four distinct configuration states. Compute emptiness after any actual row filtering and keep unmapped-output information separate. | Makes the empty result intentional without misreporting unavailable telemetry as Off. Proposal 2: stack · accept | switch_name/switch_switch/switch_off | Use one stretched, center-aligned row with a visible shared surface and inset per device. Give the bound name growing width and reserve measured space for the validity text and control. Wrap long names on compact roots; keep Off an independent target. | Makes the controlled hardware unambiguous without assuming the entire row is safe to activate. Proposal 3: switch · revise | switch_switch | Retain the bound wrapping name adjacent to a measured medium switch where possible, with a meaningful literal label and verified accessible row association. Show the switch only under known, nonnegative, switch-unit conditions and validate unexpected values against the actual contract. Preserve the existing value expression and one 0/1 change request to $item.id. Add pending suppression only through a verified per-output channel. | switch.label is literal, not bindable to $item.label; a larger row does not enlarge its fixed track. No per-device pending field is supplied. A positive value is currently treated as on, not necessarily an established binary contract. Proposal 4: tag · accept | switch_stale | Use mutually exclusive Stale, No reading and invalid-unit indicators. Preserve switch_off's original invalid-reading visibility and independent enable guard; label it as an action, not an observed condition. | Allows the existing safe-direction request without implying that a missing reading is already Off. Proposal 5: alert · accept | locked-set-output | Use a compact nonclosable alert for the existing capability lock. Retain unmapped_outputs as a bound descriptive count, naming outputs rather than claiming all are switches. Show verified request refusal or uncertainty beside the affected device. | Separates global inability to control outputs from device mapping and observation problems. Proposal 6: scroll_area · revise | switch_name | Use one labeled vertical fill viewport for nonshrinking populated rows; retain external exits and the centered empty sibling. Use fade:false with the runtime cue where needed, and verify runtime keyed restoration or require fresh focus on membership change. | A scroll viewport does not key focus by device itself, and default fade may cover the last control. Checks/uncertainties: Simulate empty, unmapped-only, read-only, duplicate and maximum lists. Distinguish configuration loading/error/unavailable from a mapped device with no observation. | Check valid 0 and 1, unexpected positives, null, negative, stale and wrong unit. Keep switch_off visibility at the original invalid-reading condition and enable only when controllable, compatible, capable and connected; it sends zero only. | Check one authorized set_output in switch units per deliberate activation, no optimistic applied state, no automatic replay, and host denial distinct from controller capability. | Measure row and switch hit regions at all four sizes. Swipe starting over a control, wheel, arrows, rotary, joystick and two-button traversal, Back and resize must not operate the wrong output. | Populated layout, current-device accessibility association, supported binary domain and correlated request feedback are not shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/switches.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/switches.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/switches.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch printer/switches.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml roobot · 600 px 31.08 33.63 +2.554

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml verre · 360 px 32.38 32.84 +0.463

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml retro · 172 px 35.98 36.31 +0.339

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml · roobot · 600 × 450 31.82 31.19 +2.0%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml · verre · 360 × 360 32.63 31.27 +4.2%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml · retro · 172 × 640 33.37 30.82 +7.6%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml · roobot · 600 27.02 27.30 -1.0% 29

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml · verre · 360 27.47 26.97 +1.8% 32

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml · retro · 172 27.88 26.28 +5.8% 36

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/switches.yaml · roobot · 600 30.49 29.84 14/20

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
