# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `universal-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `668b24e5cefe202dc2cfc4685bf34749b50363bc3ef66e422a9a20a11a88a350` (working-tree version; may differ from Git).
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

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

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

Catalogue case 473. The Fans route is reached through Tune, yet the supplied examples are all empty; this could reflect a fixture rather than a real multi-fan installation. The circle is well centered. At 800×480 and 640×172 No fans available hugs the heading; 256×144 uses a relatively tall footer. The populated source contains two distinct actions: the name opens speed editing and the switch sends full PWM 255 or zero. A toggle_button or slider replacement would not preserve those semantics or solve the targetless blank switch label. Proposal 1: empty_state · accept | device_list_status | Make the empty state fill and center in the available body after the header and exits, particularly 800×480 and 640×172. Determine emptiness from actual renderable mapped rows after profile filtering, retaining loading, error, ready-empty and unavailable messages. Do not invent a setup link. | Makes a genuine empty state intentional and prevents a nonempty backing array from producing a blank menu. Proposal 2: card · revise | fan_name / fan_switch / fan_off | Verify the repeated parent and make the complete device group follow final valid visibility. Use a small-padding card with a centered row stack, flexible wrapping name button and separate action/status region only where the populated layout benefits. Preserve name fan:$index navigation and compare it to $item.id at entry and return. | An untitled card expands to a column and does not ensure trailing switch alignment. The name alone has the profile guard in the supplied facts; wrapping it with controls without checking parent conditions could expose orphan actions. Proposal 3: switch · revise | fan_switch | Use a meaningful literal such as Full speed where compatible with observed on-state semantics, or Power with a visible 0/255 consequence and verified device-specific accessible association. Show the switch only for known nonnegative PWM readings; distinguish intermediate observed output from the next command. Preserve all guards and the exact inverse 0/255 PWM request. Require runtime labeling support if the expanded hit cannot expose its fan identity. | Power alone does not identify the device or explain that On requests maximum output. The switch's accessible hit uses its static label, not the dynamic sibling text. Proposal 4: tag · accept | fan_stale / fan_off | Use small noninteractive Stale and No reading alternatives, plus a distinct unit-mismatch indication when applicable. Preserve the existing separately guarded Off fallback for unavailable readings; do not claim Off until observed. | Distinguishes a command from the present output state at little additional width. Proposal 5: alert · revise | locked-set-output | Use a nonclosable small Output control unavailable warning for relevant rows under the supplied predicate; use brief wrapping text on very short roots. Keep fan-name navigation available and retain the independently bound unmapped count. | An alert above a 144p list and unmapped count can crowd out the first usable target. Capability absence is not a host denial. Proposal 6: scroll_area · accept | fan_name | Place the populated cards in one vertical fill scroll area with small gap, safe round padding and a visible overflow affordance; keep the empty state and exits outside it. Use the existing viewport instead if it already provides this contract. | Keeps all fans reachable without paging or tiny switches. Checks/uncertainties: Test zero, filtered, one and maximum fans, long duplicate-looking names, known zero/intermediate/full values, stale, negative, missing, wrong unit and read-only states. | Check separate touch regions and physical focus for name, switch and Off; verify exact ID, unit and value, no optimistic change, pending/refused/uncertain delivery and fresh report. | Reach the last row by every supported input, return and resize. Reorder or remove the target during a detour and check against stale index selection; no automatic replay. | No populated fan rows, accessible association mechanism, PWM delivery keys or reorder contract is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/fans.yaml 6 7.5 x 4.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/fans.yaml 6 4.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/fans.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/fans.yaml 6 7.5 x 4.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/fans.yaml 6 7.6 x 4.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/fans.yaml · material-dark · 800 28.63 28.06 +2.0% 36

### Historical comparison or proposal — astra-screen-design.html #fans-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#fans-0-1). Historic evidence; reconcile actual current revision before acting.

A steady fan-name column with thumb-sized round controls: Part cooling · 162 × 28 → 162 × 40 px Left-align fan names so device icons and names share a stable starting point whether the separate Off action is present or hidden. Keep switches aligned at the right edge. On round displays, increase both fan buttons from 28 to 40 pixels for easier selection while retaining the compact footer and scrolling. On Universal Small, recover horizontal room with tighter inline spacing and smaller button type. On Universal Large, widen Off to separate its symbol and label from the adjacent switch. Preserve Back and Stop throughout. The 172-pixel portrait layout remains a concern because two fixed-width controls leave little room for a device name. Verify long names, unmapped outputs, populated and active fans, observation refresh, device coverage, round-edge focus reveal and unpictured sizes. Request companion frames to check navigation rail movement and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #fans-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#fans-0-0). Historic evidence; reconcile actual current revision before acting.

A steady fan-name column with thumb-sized round controls: Layout changes · text align Left-align fan names so device icons and names share a stable starting point whether the separate Off action is present or hidden. Keep switches aligned at the right edge. On round displays, increase both fan buttons from 28 to 40 pixels for easier selection while retaining the compact footer and scrolling. On Universal Small, recover horizontal room with tighter inline spacing and smaller button type. On Universal Large, widen Off to separate its symbol and label from the adjacent switch. Preserve Back and Stop throughout. The 172-pixel portrait layout remains a concern because two fixed-width controls leave little room for a device name. Verify long names, unmapped outputs, populated and active fans, observation refresh, device coverage, round-edge focus reveal and unpictured sizes. Request companion frames to check navigation rail movement and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
