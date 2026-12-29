# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `smoothie-glcd-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3b06f4bff3445ca3629ffa636d3a7d0fed9c4c2b416e162ff514d129cab66ae2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `button` (8), `text` (6), `machine_request` (4), `navigate` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Fans`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Watch > [Tune] Tune job > [Fans] Fans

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

Catalogue case 275. The GLCD Watch → Tune → Fans empty fixture places No fans available just below the header on 800×480, 640×172 and 256×144, while 360 round centers it effectively. The first problem in the populated source is not the amount of decoration: a non-stale missing report can show a disabled apparent Off state and an independent Off request, while the fan name alone has a profile visibility gate. Names, reported PWM and actions must remain associated. Proposal 1: empty_state · revise | device_list_status | Trace the enclosing repeat and final visibility. Center the four-state empty component only when no actual rows remain; preserve a passive bound identity where navigation is filtered but a mapped row must remain. Show mapping/profile inconsistency distinctly and keep the global count separate. | A profile flag on only the name is insufficient evidence that the whole repeated control group is ineligible. Hiding a command-bearing row for an inconsistent profile could lose an existing guarded Off action. Proposal 2: card · accept | fan_name / fan_switch / fan_off | Group each repeated identity and its controls in one small-padding card. Give the speed link remaining width and the control a separate measured hit region. Allow meaningful names to wrap; use a second row on 144p if necessary. Preserve fan:$index navigation and verify its identity against $item.id. | Makes it clearer which fan a switch controls without making a name tap energize it. Proposal 3: switch · revise | fan_switch | Use an explicit literal on-action label such as On 255 / Off and an adjacent dynamic identity and PWM value. Preserve known nonnegative pwm visibility, observation-bound state and original 0/255 change intent. Verify accessible association and use only established per-device pending data. | Full / Off can be mistaken for the observed speed, and the expanded switch hit label cannot be bound to a repeated device name. Proposal 4: tag · accept | fan_stale | Keep Stale; add mutually exclusive No reading and Unit mismatch tags as appropriate. Preserve the existing independent guarded zero-only fan_off fallback for unavailable readings, not an enabled toggle. | Keeps safe Off available without asserting a current reading. Proposal 5: scroll_area · revise | fan_name | Use one labeled vertical fill area, nonshrinking cards and an existing unobtrusive overflow affordance. Keep the shell fixed and validate repeat-level focus by current device ID on return. | scroll_area does not own keyed device restoration or a conditional scrollbar. Proposal 6: alert · accept | locked-set-output | Use a small, nonclosable warning for the existing observed capability restriction; distinguish unsupported from verified host denial. Keep unmapped_outputs separate and do not attribute the global count specifically to fans. | Explains disabled controls without obscuring speed inspection. Proposal 7: key_value · additional | fan_name | Add compact PWM with bindings.value:text($item.value) only for valid nonnegative pwm readings. Stack beneath long names if required. | Makes partial drive visible without implying that switching on restores the previous setting. Checks/uncertainties: Simulate zero/one/many/max, duplicate labels, reordering, missing readings, negative sentinel, stale, wrong unit, 0, partial and 255. Verify compatible guarded Off requests zero only. | Check exactly one authorized set_output to the current $item.id per deliberate activation, no optimistic update or replay after denial/recovery. Name pushes fan.yaml with fan:$index. | Check touch scroll cancellation, wheel, encoder, arrows, joystick and two-button navigation, full control reveal, speed detour, Back and resize at all four geometries. | No populated repeat, stable focus contract, actual pending producer or hardware interaction trace is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/fans.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/fans.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/fans.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/fans.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch smoothie-glcd/fans.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/fans.yaml roobot-dark · 172 px 35.18 35.63 +0.454

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/fans.yaml · roobot-dark · 172 × 640 32.45 32.92 -1.5%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/fans.yaml · roobot-dark · 172 28.00 27.32 +2.4% 28

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/fans.yaml · botify · 172 29.41 28.64 +2.6% 35

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/fans.yaml · roobot · 600 29.47 27.67 +6.1% 39

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
