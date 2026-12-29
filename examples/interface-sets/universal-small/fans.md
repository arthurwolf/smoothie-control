# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `universal-small-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5050e1056dc73f7162bf3b5f8b6ee463bac13c5ca5641b4625af9abb74ce84ad` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `button` (8), `text` (6), `machine_request` (4), `navigate` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Fans`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Tune] Tune job > [Fans] Fans

Outgoing authored navigation targets (sample): `fan.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+521/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+11/−9).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+39/−3).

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

Catalogue case 395. Every supplied Fans view is empty. On 800×480, 256×144 and 640×172 the message sits immediately below the title despite spare body height; the 360 circle centers it correctly. This does not demonstrate the repeated fan rows. Source exposes a serious ambiguity: fan_name may disappear on a profile mismatch while an output control remains, and a non-stale unknown observation can render as a disabled off-looking switch beside Off. Proposal 1: empty_state · accept | device_list_status | Give the existing empty_state the remaining body height and center it on the rectangular and bar variants as on round. Compute absence after validating the actual visible fan rows, not merely raw array length. Keep separate loading, failed, unavailable and ready-empty titles; offer an existing configuration-navigation action only for a verified corrective route. | Explains the observed empty display consistently and avoids a blank state when profile visibility disagrees with the raw list. Proposal 2: switch · revise | fan_switch | Show fan_switch only for validated known numeric PWM in 0–255 on a named mapped output. Preserve controlled value, controllable, unit, set_output, connection and host checks. Verify actual repeated literal label expansion or require an accessible-hit implementation before adopting the switch; otherwise use named explicit actions preserving 0→255 and positive→0. Make the full-output consequence clear. Suppress duplicates only with a verified per-device request lifecycle. | switch.label is a fixed literal copied to the expanded hit button. Root accessibility metadata alone cannot guarantee the repeated device name. No per-item pending channel is shown, and the switch's internal state is not controller confirmation. Proposal 3: tag · accept | fan_stale and fan_off | Keep Stale for stale observations; add a small neutral No reading tag for missing/invalid samples instead of the disabled false-looking switch. Retain the dedicated Off action where its existing guards allow it. Ensure the device name remains present even when normal detail navigation is unavailable. | Separates unavailable feedback from confirmed stopped output while retaining the guarded recovery command. Proposal 4: stack · revise | fan_name and fan_switch | Keep one nonshrinking row stack with separate name-navigation and switch/Off hit areas, using a common themed surface and measured control width. Validate the original index against fan_by_slot and the row's stable ID before the fan.yaml push, retaining its fan argument. When navigation cannot be verified show a passive name instead, never an anonymous action. Require destination revalidation after reorder. | The relationship between machine.devices.fan array positions and fan_by_slot is not established. Filtering or reordering an array can invalidate $index, and the name's profile guard does not cover sibling actions. Proposal 5: key_value · accept | fan_name | In populated rows with sufficient width add a short Reported pair for known PWM, using the verified duty conversion and the actual unit. Use a compact stacked or inline arrangement according to measured space; never infer RPM. Avoid duplicating unknown text already shown by the validity tag. | A known partially driven fan is distinguishable from a full-output fan even though both switches are on. Proposal 6: scroll_area · accept | Fans | Use one continuous vertical device viewport between the title/status and existing fixed exits. Start populated lists at the top, retain focus by stable device identity and keep scroll through refresh, resize and Back. Do not bypass a single row because it owns a command. | Preserves per-device access and context at the largest supported configuration without paging. Proposal 7: alert · accept | unmapped_outputs and locked-set-output | Use short persistent local warnings for verified unmapped-output counts and unavailable command authority. Preserve singular/plural and distinguish capability unknown from explicit refusal. Keep the warning about outputs general unless the count is proven fan-specific; surface request failures only from actual per-target delivery data. | Explains missing controls without fabricating fan counts or successful operation. Checks/uncertainties: Provide labeled fixtures for zero, one, several, maximum and partially mapped fans. Check profile loading/error, confirmed empty, wrong units, duplicate IDs/names, sparse slots and known, stale or absent samples. Keep unmapped output count general. | Simulate touch, keyboard, joystick, encoder and two-button hits on name, switch and Off independently. Check exact set_output ID and pwm 0 or 255; no On from unknown, no send from scrolling or navigation and no optimistic confirmation. | Compare full-name fit, 36×20 small switch track versus expanded hit region, equal centers, disabled contrast, last-item focus reveal, Back/resize and changed controller context on all four geometries. | No populated row, complete parent repeat, per-output delivery binding or qualifying physical layout is available. A single row owns commands and must not be auto-bypassed.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/fans.yaml 6 42.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/fans.yaml 6 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/fans.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/fans.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/fans.yaml 6 53.6 x 3.8

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/fans.yaml roobot-dark · 172 px 33.95 36.21 +2.260

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/fans.yaml botify · 360 px 33.67 34.62 +0.954

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/fans.yaml · botify · 360 × 360 32.51 32.23 +0.9%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/fans.yaml · roobot-dark · 172 × 640 32.55 32.02 +1.7%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/fans.yaml · roobot-dark · 172 29.11 27.93 +4.1% 39

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/fans.yaml · botify · 360 28.78 27.47 +4.5% 40

### Historical comparison or proposal — astra-screen-design.html #fans-9-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#fans-9-0). Historic evidence; reconcile actual current revision before acting.

A steady fan-name column with thumb-sized round controls: Enclosure · 226 × 28 → 234 × 28 px Left-align fan names so device icons and names share a stable starting point whether the separate Off action is present or hidden. Keep switches aligned at the right edge. On round displays, increase both fan buttons from 28 to 40 pixels for easier selection while retaining the compact footer and scrolling. On Universal Small, recover horizontal room with tighter inline spacing and smaller button type. On Universal Large, widen Off to separate its symbol and label from the adjacent switch. Preserve Back and Stop throughout. The 172-pixel portrait layout remains a concern because two fixed-width controls leave little room for a device name. Verify long names, unmapped outputs, populated and active fans, observation refresh, device coverage, round-edge focus reveal and unpictured sizes. Request companion frames to check navigation rail movement and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
