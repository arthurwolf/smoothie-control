# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `plotter-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `107daf1e44bc5c9530b41544e867d2b6a87477a269c4f21406c10e78adaeea95` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `button` (8), `text` (6), `machine_request` (4), `navigate` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Fans`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Plot workflow > [Job] Job > [Tune] Tune job > [Fans] Fans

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

Catalogue case 219. The 800×480 and 640×172 empty Fans states sit immediately beneath the header, unlike the centered 360 result. The 256×144 view has a tall footer and limited remaining height. No populated fan is visible. The source condition hides fan_name when the profile flag is false, but the empty predicate only checks the collection, and control visibility is separate. A name link and a full-power toggle must never become one hit target. Proposal 1: empty_state · revise | device_list_status | Apply a verified common eligibility predicate to the whole repeated row and derive mutually exclusive body states from it. Preserve configuration loading/error/unavailable and ready-empty titles; show a distinct configuration mismatch for retained records excluded by profile. Center only the empty body and keep global unmapped counts separate. | Simply changing the empty predicate could leave stale control rows visible beside a conflicting empty message. Positive inventory and a false profile can represent inconsistent configuration, not genuine emptiness. Proposal 2: card · accept | fan_name | Put each eligible fan's name link and its status/control region on one small-padding surface, using a two-column row when wide and stacking when needed. Preserve fan:$index and verify the detail resolves the same device ID after list changes. | Makes the affected fan unambiguous without turning name taps into output changes. Proposal 3: switch · revise | fan_switch | Show a controlled switch only for known, non-null valid PWM evidence. Bind value to the observation, retain original controllability/unit/capability/connection guards and 0/255 change request. Provide verified expanded-control device naming and a clear full-output action distinction. Add unresolved-request suppression only from correlated runtime delivery state; treat absent support as a blocking issue for repeat safety. | switch.label is literal and copied into an internal hit button; a generic Fan output label does not identify a device. No target-specific pending or delivery binding is supplied. The current positive test also needs the verified PWM domain. Proposal 4: tag · accept | fan_stale / fan_off | Use small nonclosable Stale, No reading or Unit mismatch tags for invalid observations. Preserve explicit guarded Off for the original invalid-reading cases; never offer On from an unknown state. | Separates sensor uncertainty from an intentional zero command. Proposal 5: scroll_area · accept | fan_name / fan_switch | Use one fill-height vertical viewport for populated cards, with a visible overflow cue, safe circle insets and no nested vertical scrolling. Keep exits fixed. | Scales beyond a single fan without shrinking switches. Proposal 6: alert · accept | locked-set-output | Use a small nonclosable warning for the existing capability condition; keep unmapped output counts separate and do not label them all as fans. | Explains why visible output controls are disabled without blocking inspection. Proposal 7: key_value · additional | fan_name and fan_switch observation region | When the PWM contract confirms 0–255, show Output with the rounded percent and exact raw PWM beside the named link on wide roots, compact exact text below on narrow ones. Do not infer fan speed or tachometer RPM. | A lit switch alone cannot distinguish partial duty from the full-power command. Checks/uncertainties: Exercise empty, one, several, maximum, duplicate, reordered and removed fan records. Validate fan:$index at the speed destination against the selected ID. | Test 0, partial, 255, stale, null, negative, excessive and wrong-unit readings; preserve the original fallback Off guard and send no On from invalid data. | Check touch boundaries, scroll cancellation, offscreen physical traversal, Back, resize, denial, uncertain delivery and context restoration without replay. | No populated render, per-fan delivery tracking, PWM limits or programmatic naming association is established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/fans.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/fans.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/fans.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/fans.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch plotter/fans.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/fans.yaml light · 360 px 30.53 31.41 +0.878

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/fans.yaml · light · 360 × 360 32.99 33.05 -0.2%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/fans.yaml · light · 360 27.68 28.01 -1.2% 32

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/fans.yaml · retro · 800 27.56 28.65 -3.9% 32

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/fans.yaml · light · 360 31.24 30.74 13/20

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/fans.yaml · retro · 800 30.88 30.39 13/20

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
