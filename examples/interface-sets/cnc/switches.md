# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `cnc-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c6e5f5a649925e95cbacbdd779c199a75150a367ae094c69665f3a1df637c77a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (8), `button` (6), `machine_request` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `navigate` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Switches`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`, `Switch on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Tune] Tune job > [Switches] Switches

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

Catalogue case 102. The simulated CNC list is empty. No switches available is near the title on 800×480, 256×144 and 640×172, while the 360 circle correctly centers it. The bar actually has bottom navigation, not a side rail. The populated source exposes a more important problem: unknown non-stale rows can show both a disabled off-looking switch and a real Off button, and the switch label is a blank literal. A missing observation is not an off state. Proposal 1: empty_state · accept | device_list_status | Give the empty branch the remaining body height after title, relevant warnings and exits, with centered content on 800, 256 and bar as on round. Retain loading, error, ready-empty and unavailable titles and compute visibility from final eligible mapped rows. Preserve unmapped_count separately when positive. | Makes intentional emptiness recognizable without centering populated content into unreachable overflow. Proposal 2: switch · revise | switch_switch | Keep bindings.value controlled by the reported known switch reading, never the internal toggle state. Validate the switch unit, ID and documented reading domain before showing the thumb. Use a meaningful literal label with the wrapping item name and verify accessible association on the expanded hit; if unavailable, require accessible repeat support or use an explicitly named primitive action. Preserve change→set_output with $item.id, unit switch and observed inverse 0/1. Add pending suppression only from verified per-output delivery. | switch.label is a required non-bindable literal and is copied to the generated hit button. A group does not necessarily supply its accessible name. The excerpt checks nonnegative values, not an established binary domain, and shows no delivery binding. Proposal 3: tag · accept | switch_stale; switch_off | Use small nonclosable warning Stale or neutral No reading tags for mutually exclusive invalid states, next to the separately labeled Off action. Retain its zero-only intent and existing permission guards; avoid rendering a second disabled thumb. | Preserves the deliberate zero fallback without claiming that the output is currently off. Proposal 4: stack · revise | switch_name; switch_switch; switch_off | Place an align:center row stack on one existing themed surface per repeated device, grow the wrapping name, reserve the actual switch or Off minimum, and stack long state labels below the name when needed. Preserve the bottom bar exits until the family shell is checked. | A stack is transparent and cannot by itself create a themed row surface. Moving the bar's exits is a shell change, not necessary to align these rows. Proposal 5: scroll_area · accept | Switches populated list | Use one labeled vertical fill viewport with visible overflow affordance for repeated rows, keeping navigation and important control restrictions outside it. Track focus by resolved device identity across rerenders. | Provides complete device access without shrinking controls on the short panels. Proposal 6: alert · additional | locked-set-output | Use a small nonclosable capability warning when the existing timestamp/capability condition holds. Keep actual host denial and unmapped_count separate; use compact wrapping text on 144p if needed. | Explains why a known device cannot be changed without mislabeling missing authorization. Checks/uncertainties: Simulate loading, error, ready-empty, unmapped-only, one, several and maximum mapped rows, including stale, unknown, malformed and externally changed readings. | Check zero-only fallback, controllability, unit, capability, connection and authorization. Verify no On request from unknown data; no duplicate or misdirected request on reordering. | Check measured switch hit boxes, swipe cancellation, keyboard/encoder/joystick/two-button traversal, resize and Back restoration. | The populated repeat wrapper, maximum count, dynamic accessible-name association and per-output outcome service are not shown. A latched toggle_button would not resolve these issues.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/switches.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/switches.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/switches.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch cnc/switches.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/switches.yaml roobot · 600 px 32.21 33.02 +0.808

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/switches.yaml · roobot · 600 × 450 31.02 31.13 -0.4%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/switches.yaml · roobot · 600 27.36 25.47 +6.9% 37

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/switches.yaml · material-dark · 360 27.13 26.92 +0.8% 32

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
