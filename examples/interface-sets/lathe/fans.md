# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `lathe-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bfbd88d50dd6198e07d5878deb1f209133fee35ce8465db21954a07c740e3830` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `button` (8), `text` (6), `machine_request` (4), `navigate` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Fans`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Fans] Fans

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+521/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+7/−5).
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

Catalogue case 151. All four simulated views show No fans available. The 360 empty state is well centered; at 800×480 the message sits directly beneath the title with most of the panel blank, repeated on the 640×172 and 256×144 rectangular roots. Populated behavior needs separate evidence. The name is a speed-editor link, not part of the switch hit area. Currently the profile gate is shown on fan_name only, the blank switch label is inaccessible, and an unknown nonstale value can appear as a disabled Off switch alongside the explicit Off action. Proposal 1: empty_state · revise | device_list_status | Determine eligibility on the actual repeated row, preserving mapped device identity and the guarded Off path even if speed navigation is unavailable. Derive empty visibility from final rows, distinguish a profile mismatch from ready-zero and retain configuration loading/error/unavailable and the separate unmapped count. Give the existing empty_state a growing rectangular body. | Only the name's profile gate is shown. Applying it to all controls without tracing the repeat could hide an existing guarded Off path or misreport mapped devices as nonexistent. Proposal 2: card · accept | fan_name / fan_switch / fan_off | Repeat one small-padded card per eligible device. Keep the name as an independent growing speed-navigation button and put the status and switch or Off beside it; stack within the same card on a narrow chord. Do not let the switch hit area overlap the name. | Clarifies exactly which device will change while preserving speed navigation; cards cost some list height. Proposal 3: switch · revise | fan_switch | Use a meaningful literal such as Power and keep the dynamic name visibly adjacent. Require proof that the focused control is announced with the device identity; otherwise flag a shared accessibility requirement rather than claiming a dynamic label binding. Show the controlled switch only for valid known PWM, keeping the independent Off predicate and all original operation gates. Bind the observed state and preserve the 0/255 request by $item.id. | switch.label is a literal required at decode time; its transparent child button uses that literal as its accessible name. A named card alone does not establish device-specific focus output. Nonnegative alone does not establish a valid PWM scale. Proposal 4: tag · accept | fan_stale | Retain Stale and add a mutually exclusive No reading or unsupported-unit tag for mapped but invalid observations; use small nonclosable treatment. Keep separately labeled fan_off available under its existing guard instead of showing an inactive false switch. | Makes uncertainty explicit while retaining the existing safe-off path. Proposal 5: scroll_area · accept | fan_name repeated region | Use one labeled vertical fill viewport for populated cards only, with a visible overflow affordance, small gap and safe round insets. Replace rather than nest any existing vertical scroller. Keep Back, Home and Stop… outside. | Supports large configurations without shrinking per-fan targets. Proposal 6: alert · accept | locked-set-output | Use a nonclosable small warning for the reported capability restriction with precise wording; avoid inferring a host denial from missing capability. Keep per-device controllability reasons in the row. | Explains disabled controls without hiding read-only speed access. Proposal 7: key_value · additional | Populated fan reading beside fan_name | On 800×480 show Reported PWM with a bound raw value only when the unit, validity and scale are verified. Omit the extra pair where it would crowd a compact row. | Distinguishes partial output from full output without confusing PWM with measured RPM. Checks/uncertainties: Use labeled fixtures for zero, filtered, one, multiple and maximum devices, long duplicate labels, stale, missing, negative, zero, partial, full and mismatched-unit reports. | Check touch edges, drags, encoder and button focus, Off-only paths, pending and refused operations. Verify fan:$index still resolves to the same device after reorder, resize, Back and recovery; no send from name navigation. | Repeat parent, fan count bound, per-device delivery channel, PWM range and effective accessibility tree are not supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/fans.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/fans.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/fans.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/fans.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/fans.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/fans.yaml material-dark · 600 px 33.77 34.27 +0.501

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/fans.yaml cyberpunk-dark · 600 px 36.44 36.76 +0.319

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/fans.yaml · material-dark · 600 × 450 30.92 32.04 -3.6%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/fans.yaml · cyberpunk-dark · 600 × 450 33.88 33.09 +2.3%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/fans.yaml · material-dark · 600 28.77 28.19 +2.0% 40

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

lathe/fans.yaml · cyberpunk-dark · 600 28.46 27.37 +3.8% 37

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
