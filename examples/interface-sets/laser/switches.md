# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `laser-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `69fb0a43e513ad8b95afe3a5f1a3439c906293b241bc3e78fe4808c54764611f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (8), `button` (6), `machine_request` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `navigate` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Switches`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`, `Switch on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Switches] Switches

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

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

Catalogue case 138. No switches available is centered on the 360 circle but sits directly below the title on 800×480, 256×144 and 640×172. The bar has a bottom exit band in this fixture, unlike most laser menus. The unseen populated design uses a dynamic name, a blank-label small switch and a separate Off action. Unknown non-stale readings can currently appear off and show Off simultaneously. The task requires a distinction between an observed switch state, an authorized zero request and a pending change. Proposal 1: switch · revise | switch_switch | Require a verified device ID, switch unit and valid known reading before showing the controlled thumb. Keep the observed >0 interpretation only for the supported value domain. Supply a meaningful literal label and verify that the item identity is announced with the hit; require a repeat-aware alternative if it is not. Preserve change→set_output with the observed inverse 0/1 and the original controllable, capability, unit and connection checks. Retain a separately guarded zero-only Off fallback. | The switch's generated focusable hit uses its fixed label, not the adjacent dynamic switch_name. Its non-bindable label cannot be supplied as bindings.label, and a positive number is not necessarily a valid switch observation without the controller domain. Proposal 2: tag · accept | switch_stale | Use mutually exclusive small textual tags for Stale, No reading and verified read-only status. Show the observed On or Off in text when needed for non-color identification. Never obscure the explicit Off command or label unknown as Off. | Communicates the difference between unavailable telemetry and an actual off state. Proposal 3: card · accept | switch_name / switch_off / switch_switch | Group each repeated device in one small-padding card. Keep the dynamic switch_name as child text, not a static card title. Align its center with the switch or explicit Off and state tag; wrap into a second line on micro. Avoid nested row-wide touch handlers. | Reduces wrong-device activation by keeping label and control together. Proposal 4: scroll_area · accept | switch_name repeated output list | Use one filling, labeled vertical viewport for populated cards. Reserve fixed exits and any permission notice first; position the empty-state sibling outside it. | Supports many outputs without page controls or clipped rows. Proposal 5: empty_state · accept | device_list_status | Grow the empty-state host between title and exits, center it on 800, 256 and 640 as on round, and retain configuration-state wording and unmapped count when applicable. Compare the bar shell against the approved family rail before changing navigation placement. | Makes an intentional empty configuration evident rather than an apparently broken top-aligned list. Proposal 6: alert · accept | locked-set-output | Use a compact nonclosable warning for the verified control lock. Where the host exposes correlated per-output delivery, display pending, denied and uncertain outcomes beside that device and prevent duplicate unresolved changes while preserving authorized Off behavior. | Avoids mistaking a visible switch or accepted request for a confirmed output state. Checks/uncertainties: Use synthetic loading, error, ready-empty, only-unmapped and 1/several/maximum device fixtures. Check duplicate and long labels, missing IDs, stale, negative, wrong-unit, known 0/1 and external transitions. | Check small 36×20 and medium 48×26 track geometry separately from the 32/44px row and its full-row hit. Test neighboring device boundaries, label versus Off, touch scrolling without activation and disabled readability. | Verify exactly one authorized 0/1 request per deliberate activation to the matching $item.id, no On while unknown, no optimistic completion, and no duplicate unresolved change where the host supports correlation. | Verify physical traversal, final-row reveal, Back, resize, remapping and recovery; compare bar shell against adjacent laser routes before moving exits. | No populated row, repeated owner, maximum count or per-output delivery binding is shown. Historical color_picker and toggle_button proposals do not establish a multicolor output capability or solve unknown telemetry.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/switches.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/switches.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/switches.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/switches.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

laser/switches.yaml roobot-dark · 800 px 29.86 30.97 +1.103

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

laser/switches.yaml · roobot-dark · 800 × 480 32.87 31.30 +4.8%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

laser/switches.yaml · roobot-dark · 800 27.37 27.00 +1.3% 33

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

laser/switches.yaml · vector-defense · 360 27.92 27.50 +1.5% 32

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
