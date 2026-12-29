# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `marlin-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `aeca20b10e6545ea75b31811aab5279b2e39436ae8e9733cd124a7963f993a1a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `button` (8), `text` (6), `machine_request` (4), `navigate` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Fans`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Info screen > [Tune] Tune job > [Fans] Fans

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+521/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+7/−5).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+38/−2).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes/b7/examples/interface-sets; python3 ../../../t2.py root marlin/heaters.yaml marlin/fans.yaml marlin/fan.yaml marlin/home.yaml printer/prepare.yaml printer/babystep.yaml universal/status.yaml | cut -c1-420 # nofilter

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 185. The Marlin Fans example shows only No fans available. It is centered on 360, but stranded immediately below the title at 800×480, 256×144 and 640×172. The rectangular compact shells have bottom exits, not a side rail. No fan row is visible, so populated sizing and the claimed benefits of cards remain trials. Source shows a blank-labeled controlled switch, an independent speed-name push and an Off-only fallback. Unknown nonstale observations currently risk a misleading false switch. Replacing that switch with a slider or toggle_button would not repair device identity or request semantics. Proposal 1: empty_state · revise | device_list_status | Compute emptiness from the actual final row predicates, not fan_name visibility alone. Preserve mapped fallback rows, distinct loading/error/unavailable and ready-zero titles, and separate output-mapping counts. Give the existing empty_state the remaining rectangular body without centering overflowing content. | The name's navigation predicate is not necessarily the eligibility of the whole row. A mapped device can still need a passive identity and authorized Off action when the link is unavailable. Proposal 2: card · accept | fan_name / fan_switch / fan_off | Repeat one small-padding card per mapped fan, with a stretching left name button, adjacent observation and independent right control, vertically centered with a visible narrow gap. Preserve fan:$index navigation and item.id command targeting. | Reduces wrong-device activation compared with unassociated switches; costs a little list height. Proposal 3: switch · revise | fan_switch | Use a meaningful literal Power, maintain the dynamic adjacent device identity and require proof of the effective accessible name, or record runtime support as necessary. Show only a known valid PWM switch, with observed value and all original controllability, connection, unit and capability checks. Send only the original opposite 0/255 by ID; no optimistic reading. | switch.label is not bindable and its expanded hit button has its own literal accessibility label. A dynamic repeated group name is not demonstrated to be inherited. Proposal 4: label · accept | fan_name / fan_off | Use a bound foreground device-name label when fan_name navigation is unavailable; show No reading for unknown nonstale observations. Keep stale tag and guarded Off available under their existing conditions. | Retains target identity and the independent safe-zero route without a fictitious switch. Proposal 5: key_value · accept | fan_switch | On wider rows add an inline Reported PWM pair from the same valid item value, showing raw value / 255 only for verified scale; do not call it RPM. | Distinguishes partial from full output without adding another editor. Proposal 6: alert · accept | locked-set-output | Use a small, nonclosable warning when populated output control is unavailable. Keep unmapped_outputs separately labeled as outputs, not fans. | Makes a shared lock visible without duplicating warnings on each device. Proposal 7: scroll_area · revise | fan_name | Use one labeled fill viewport with fade:false and a tested existing overflow cue, or reserve measured bottom clearance for a fade. Keep the complete repeated card, including fallback identity and control, within one scroll owner and leave exits fixed. | The default 20 px fade is painted even at the scroll end and can obscure the last device or Off button. Checks/uncertainties: Exercise missing profile, zero, one, several and maximum fans, stale, null, negative, zero, partial, 255, wrong unit and out-of-contract data. Verify raw PWM scale before adding /255. | Check name versus control hits, swipe cancellation, encoder/two-button offscreen selection and restored identity after $index reorder. Confirm item.id commands and speed navigation remain distinct. | Test denial, uncertainty, delayed readback and session replacement without replay or fictitious Off. | The repeat parent, maximum collection size, correlated delivery and dynamic accessibility behavior are not supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/fans.yaml 6 7.5 x 4.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/fans.yaml 6 4.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/fans.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/fans.yaml 6 7.5 x 4.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch marlin/fans.yaml 6 7.6 x 4.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/fans.yaml roobot-dark · 600 px 34.40 34.55 +0.149

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/fans.yaml · roobot-dark · 600 × 450 34.89 33.93 +2.8%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

marlin/fans.yaml · roobot-dark · 600 28.48 27.30 +4.1% 29

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
