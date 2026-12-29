# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `prusa-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a21a0dad635be1fecc2ab706efbd5d5944144a018469609024ed42b951f760f5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `button` (8), `text` (6), `machine_request` (4), `navigate` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Fans`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Home > [Tune] Tune job > [Fans] Fans

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+521/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+7/−5).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+38/−2).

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

Catalogue case 259. The Prusa Tune → Fans examples are empty. No fans available is well centered on the 360 circle but sits just below the heading at 800×480, 256×144 and 640×172. The 800 view has a particularly large unused body. The source supports actual PWM, a speed-screen link, and immediate full-on or zero requests. A partially driven fan is on, but is not necessarily at full power. The profile predicate appears on the name rather than every shown control. Proposal 1: empty_state · accept | device_list_status | Place the conditional empty state in the growing body, centered between the title/status and fixed exits on rectangles as on round. Derive emptiness from the final usable rows and distinguish a profile/list inconsistency from ready-empty. Preserve loading, error and unavailable messages. | Explains an empty list without top-stranding text or hiding mapped controls. Proposal 2: card · accept | fan_name | Repeat one small-padding card per fan, keeping the name button and control in separate aligned hit regions on the same surface. Permit a second line for long names and invalid states; retain the name push with fan:$index and ensure the displayed identity remains available when navigation is filtered. | Prevents a speed-screen tap from being confused with energizing the output. Proposal 3: switch · revise | fan_switch | Use a literal functional label such as On 255 / Off with a bound identity beside it and an independently readable actual PWM. Retain observation-bound value, compatible known nonnegative visibility, all original guards and the change request using $item.id. Require proof of device-specific accessible association and delivery suppression before relying on either. | Labeling an observed positive switch Full power is misleading at intermediate PWM. Its label and nested accessible hit name are literal, not dynamic device bindings. Proposal 4: tag · accept | fan_stale | Retain the Stale tag and add mutually exclusive No reading and unit-mismatch labels where applicable. Keep the independently guarded fan_off request for unavailable readings; distinguish it visually as an action rather than reported state. | Avoids displaying a false Off indication while preserving the existing fallback. Proposal 5: alert · accept | locked-set-output | Use a small nonclosable warning on actual capability restriction, separate from the unmapped-count notice and any verified per-device delivery failure. | Distinguishes permission problems from configuration errors. Proposal 6: scroll_area · revise | fan_name | Use one labeled vertical fill area for nonshrinking cards with a verified runtime cue and fade:false where appropriate. Keep exits and the empty sibling separate. Restore focus through the existing repeat/runtime identity mechanism, or require reselection if identity changes. | scroll_area has no restoration-by-ID property and its default gradient can cover a focused control. Proposal 7: key_value · additional | fan_name | Use a compact PWM pair bound to text($item.value) for known nonnegative pwm observations; put it next to the name on wide roots and below it on narrow ones. Do not infer RPM or percentage. | Distinguishes partial drive from the 255 that switching on requests. Checks/uncertainties: Simulate profile false with records, empty/loading/error states, read-only fans, duplicate names, removal and maximum mappings. Each visible control must have a visible identity. | Check zero, partial, 255, stale, negative, missing and wrong-unit readings. Keep fallback Off's original visibility and eligibility; it must never send 255. | Verify one guarded pwm set_output per activation, no request from name navigation or scrolling, denial and delayed telemetry without optimistic updates, and no recovery replay. | Check touch, wheel, encoder, joystick, arrows and two-button last-row reveal, speed push with fan:$index, Back/resize and theme contrast. | No populated cards, output delivery bindings, repeat parent or physical hit rectangles are pictured.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/fans.yaml 6 7.5 x 4.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/fans.yaml 6 4.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/fans.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/fans.yaml 6 7.5 x 4.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch prusa/fans.yaml 6 7.6 x 4.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

prusa/fans.yaml · roobot-dark · 600 27.85 27.33 +1.9% 34

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
