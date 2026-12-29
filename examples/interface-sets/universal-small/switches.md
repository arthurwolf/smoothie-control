# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `universal-small-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `798f905339d78dd77aeda58dd4bf64c500f1554e0945ce134550833ae4b33bf1` (working-tree version; may differ from Git).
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

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+494/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+11/−9).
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

Catalogue case 451. All four simulated views are empty. The 360 body is appropriately centered, whereas 800×480 and 640×172 leave No switches available immediately under the heading; 256×144 has little room for additional messages. The important populated-state defect is in the source: an unknown nonstale value can render a disabled switch falsely resembling Off alongside an actual Off request. The current switch is the appropriate immediate binary control; the historical toggle_button alternatives for peripherals and switches would not solve identity, unknown-state or delivery problems. Proposal 1: empty_state · accept | device_list_status | Give the empty-state container the remaining height between heading/status and navigation on all rectangular roots. Retain the centered round case and the four existing title bindings. Compute emptiness after final device filtering; keep unmapped_count separate when positive. | Explains a genuinely empty list rather than making the page look unfinished; no fictitious setup action. Proposal 2: switch · revise | switch_switch | Show switch_switch only for known nonnegative switch-unit observations; retain the original controllable, unit, capability and connection predicates and inverse 0/1 set_output action keyed to $item.id. Use a meaningful literal label and verify an accessible per-device association on the expanded hit node; if unavailable, record the runtime labeling requirement rather than claiming the blank label fixed. Keep invalid units separately identified. | The reported-value and guard changes are sound, but switch.label is a literal, not a bindable property. Its full-row transparent button receives that literal as its accessible name, so a neighboring name does not establish an association. Proposal 3: tag · accept | switch_stale | Retain small noninteractive Stale and add a mutually exclusive No reading tag for missing/invalid readings. Keep switch_off visible under its original non-known predicate, labeled as an action, with exactly its existing permission gate. | The operator can distinguish an unknown state from an available Off request without extra dialogs. Proposal 4: card · revise | switch_name | Use an untitled filled card with small padding around a stretch-width inner row stack, growing wrapping switch_name on the left and a measured independent action region on the right. Keep the fallback Off and passive status distinct. Compare with the existing row before adding surfaces to compact roots. | A card expands to a non-scrolling column, not an automatically aligned device row. Its default spacing also consumes scarce micro height. Proposal 5: scroll_area · accept | switch_switch | Place repeated cards in one labeled vertical fill viewport with small gaps and trailing affordance; leave empty_state and shell exits outside. Avoid a second vertical scroller. | Keeps full-size controls reachable with many devices instead of compressing rows. Proposal 6: alert · revise | locked-set-output | Retain the timestamp/capability expression, use Output control unavailable and a nonclosable warning where it fits; use a compact wrapping reason otherwise. Do not duplicate it when there are no relevant controls; keep the unmapped count independent. | A 36 px alert plus independent unmapped count can leave very little usable body at 144p. Missing capability is not evidence of a host refusal. Checks/uncertainties: Use zero, one, several and maximum mapped fixtures, including a positive unmapped count, configuration transitions, zero, positive, null, negative, stale, read-only and unit mismatch. | Check the Off fallback requests only zero, never toggles on, and remains governed by its original gate. Inspect denial, pending and uncertain behavior without optimistic readback. | Measure actual switch hit regions and name/Off separation; swipe, wheel and physically traverse to the last row, return, resize and recover with the same device and scroll. | No populated repeat parent, device-specific accessible-name mechanism or output delivery binding is established by the supplied views.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/switches.yaml 2 42.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/switches.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/switches.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/switches.yaml 2 53.6 x 3.8

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/switches.yaml material-dark · 600 px 34.00 34.72 +0.718

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/switches.yaml roobot-dark · 800 px 30.57 30.87 +0.298

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/switches.yaml verre · 600 px 32.97 33.06 +0.086

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/switches.yaml · verre · 600 × 450 31.62 31.56 +0.2%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/switches.yaml · roobot-dark · 800 × 480 31.63 30.68 +3.0%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/switches.yaml · material-dark · 600 × 450 33.51 31.96 +4.6%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/switches.yaml · material-dark · 600 27.79 26.72 +3.9% 34

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/switches.yaml · roobot-dark · 800 28.36 27.10 +4.4% 35

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/switches.yaml · verre · 600 27.93 25.70 +8.0% 36

### Historical comparison or proposal — astra-screen-design.html #switches-9-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#switches-9-0). Historic evidence; reconcile actual current revision before acting.

Give switch names room to breathe: Layout changes · gap, height, padding The immediate decision is which output to toggle and whether it is already on. The 172-pixel portrait layout leaves only 12 pixels for the device name in the standard rows. Reduce horizontal overhead and allow names to wrap while keeping Off and the toggle together. Compact rows also expose more devices on the 144-pixel and 172-pixel landscape displays. On round displays, enlarge the switch action and separate rows without widening the cluster toward the curved edges. Keep the large display's existing device rows and make its progress readout inline to expose more navigation. Preserve Back, Stop and scrolling throughout. The tradeoff is less padding on ordinary rectangular panels. Verify wrapped names, physical key hints, round edges and the largest displays in additional renders. Only two off-state devices are pictured. Request populated on-state, unmapped, empty and unsupported examples, confirm observation refresh and configured device coverage, and compare companion destinations for rail movement. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
