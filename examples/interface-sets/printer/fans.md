# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `printer-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9e74c9de3e7623023ac8719e8f7a52c954dd05de14d0f4b6fd14066c0dfb9912` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `button` (8), `text` (6), `machine_request` (4), `navigate` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Fans`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Printer dashboard > [Job] Job > [Tune] Tune job > [Fans] Fans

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

Catalogue case 241. The simulated 800×480 Fans view strands No fans available immediately below the heading; 640×172 and 256×144 do likewise with less wasted height. The 360 circle already centers the result well. None shows a populated row. Source reveals a more serious distinction: an unknown non-stale reading can paint a disabled off-looking switch alongside Off, and only the name has the visible profile predicate in the excerpt. Speed navigation and immediate PWM requests must remain separate. Proposal 1: empty_state · revise | device_list_status | Inspect the repeated parent and apply consistent device membership to identity and controls. Keep a passive bound identity if navigation alone is filtered. Center the existing four-state empty_state in growing remaining space only when no rows remain; preserve the global unmapped count. | Filtering only the empty predicate could conceal or contradict controls whose enclosing repeat is not shown. Proposal 2: stack · accept | fan_name/fan_switch/fan_off | Use one stretched row per mapped fan, name button growing on the left, status and switch or Off aligned centrally at the right with a visible gap. Wrap device labels when necessary; add a second line on constrained roots. | Keeps the name and actual controlled output together without merging their hit regions. Proposal 3: switch · revise | fan_switch | Use a static action label such as On 255 / Off, alongside the bound device identity and actual PWM. Show only for known nonnegative pwm observations, preserve the existing observation-bound Boolean and exact change intent. Verify accessible device association and obtain correlated pending support before adding suppression; do not invent a state key. | Full on/off can describe the command but not an intermediate observed PWM. switch.label is literal and its expanded hit button inherits that literal; dynamic device accessibility and pending bindings are not established. Proposal 4: tag · accept | fan_stale | Add mutually exclusive Stale, No reading and incompatible-unit tags; keep independently guarded Off for its existing unknown/stale conditions. | Prevents missing telemetry from being mistaken for a stopped fan. Proposal 5: key_value · accept | fan_name | Show a compact inline PWM pair for known nonnegative PWM observations, using exact reported value, not RPM or percent. Place beneath the name on micro roots. | Shows whether an already-on fan is partially driven without opening the editor. Proposal 6: alert · revise | locked-set-output | Use a titleless small warning alert with closable false for the existing timestamp/capability condition. Keep mapping and any independently verified device outcome separate. | The capability predicate is not evidence of host refusal or individual delivery. Proposal 7: scroll_area · revise | fan_name | Use one labeled vertical fill area, fade false where it covers controls, with the existing runtime overflow cue. Keep empty_state and exits outside; verify identity restoration through the repeat/runtime. | scroll_area supplies scrolling, not device-keyed restoration or a configurable scrollbar. Checks/uncertainties: Simulate zero, one, multiple and maximum mapped fans, profile disagreement, stale, missing, negative, wrong-unit, 0, partial and 255 reports. | Check speed push with fan:$index versus one set_output to $item.id in pwm; Off remains zero-only. Test delayed, denied and uncertain delivery without optimistic updates. | Check touch scrolling without activation, wheel, keyboard, encoder, joystick and two-button reveal, Back and resize on all four roots. | Populated bounds, repeat parent, stable focus identity, delivery correlation and physical target sizes are not demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/fans.yaml 6 7.5 x 4.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/fans.yaml 6 4.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/fans.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/fans.yaml 6 7.5 x 4.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch printer/fans.yaml 6 7.6 x 4.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/fans.yaml · verre · 172 27.75 28.28 -1.9% 30

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

printer/fans.yaml · verre · 172 31.64 31.01 11/20

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
