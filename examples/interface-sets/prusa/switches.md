# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `prusa-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2f08abdcf3ab4efa93c05d346ba60a55c410334e2c8d002b16af47121d31904b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (8), `button` (6), `machine_request` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `navigate` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Switches`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`, `Switch on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Home > [Tune] Tune job > [Switches] Switches

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+494/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+10/−8).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+30/−0).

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

Catalogue case 266. The 800×480 Switches view has a small empty message almost attached to its heading and a very large blank band. The 256×144 and 640×172 roots have the same top-biased arrangement with fixed horizontal exits. The 360 circle already provides a well-centered two-line empty result. No real switch row is pictured. Source nevertheless shows the ambiguous disabled switch for unknown non-stale reports and an independent zero-only action. Proposal 1: empty_state · accept | device_list_status | Give the status-specific empty state a growing centered body between fixed heading/status and footer, particularly on 800. Retain ready-empty, loading, error and unavailable distinctions and ensure mapping notices do not leave an orphan gap. | Makes the empty condition intentional rather than resembling a missing list. Proposal 2: card · accept | switch_name | Repeat a small-padding surface per mapped item with the complete bound name, switch or fallback Off, and observed-state label aligned within that same card. Keep a visible gap between adjacent devices and avoid a second hit area over the switch. | Makes accidental operation of the next device less likely than separated labels and controls. Proposal 3: switch · revise | switch_switch | Keep a bound device name on the same card, use a short literal On / Off label and verify its association for assistive output. Bind value to the reported Boolean and disabled to the existing controllable/unit/capability/connection and usable-report checks. Hide invalid-reading toggles; preserve one original switch-unit 0/1 intent. Use correlated pending protection only where contracted. | The registry switch uses a literal label for both text and its full-row hit button. Device identity cannot be passed through bindings.label. Local state is written before change and must not be treated as applied. No unresolved-request binding is shown. Proposal 4: tag · accept | switch_stale | Keep Stale and add mutually exclusive No reading or Unit mismatch tags for invalid observations. Retain the explicit switch_off action under its original independent guards, labeled as an action rather than a reading. | Separates an unavailable observation from the option to request Off. Proposal 5: alert · accept | locked-set-output | Use a nonclosable titleless warning for the actual set_output capability restriction; distinguish the unmapped count from this lock. Show verified per-device denial or uncertainty beside the relevant card only when correlated. | Gives a persistent explanation instead of obscuring the list with global notifications. Proposal 6: scroll_area · revise | switch_name | Use one labeled vertical fill scroll_area with nonshrinking cards and a verified trailing cue, disabling fade where it masks a target. Keep empty and exit regions outside. Resolve identity through the repeat/runtime before restoring focus, rather than trusting the old row number. | The viewport cannot itself restore focus by device ID, and a default fade could cover the final switch. Checks/uncertainties: Check global unmapped_count wording and all configuration states, valid zero, positive, malformed nonbinary, null, stale, negative, wrong unit and read-only observations. Preserve the original independent Off visibility and enablement; Off is always zero-only. | Compare one, several, duplicate and maximum mappings in both themes. Measure the actual medium 48×26 track and 44 px minimum row or small 36×20 track and 32 px row, not merely the card bounds. | Simulate authorized/denied, pending, delayed and uncertain responses, removal and reconnect. Confirm one request to the reviewed $item.id with no optimistic success or replay. | Test touch dragging without toggling, wheel, keyboard, rotary, joystick and two-button traversal, last-item reveal and restoration on return/resize. | No mapped fixtures, binary observation domain, correlated host delivery or dynamic accessibility implementation is shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/switches.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/switches.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/switches.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch prusa/switches.yaml 2 52.9 x 5.4

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
