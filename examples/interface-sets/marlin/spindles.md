# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `marlin-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4bb56b3afe5ae4461e86a9c4ec83a3ff7fef05779abfe5075c518399d502d253` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `back` (7), `empty_state` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Configuration] Configuration > [More controls] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

Outgoing authored navigation targets (sample): `shared/machine-v1/common/spindle-alt.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1189/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+19/−19).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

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

Catalogue case 206. The 800×480 and 360 views have a centered No spindles available message; 256×144 and 640×172 retain equally clear body and exits. There is no visible populated row. The calling peripherals menu can expose Spindles from count alone, while this Marlin page additionally requires the spindle profile flag. Device selection pushes spindle-alt.yaml with an index, so identity through a refresh matters more than decorating the empty state. Proposal 1: scroll_area · revise | spindle_open | Retain repeated button nodes, max:16 and the profile predicate in one labeled vertical fill viewport. Use nonshrinking full-name rows and a verified visible discriminator for duplicate names. Keep the centered empty_state separate and shell fixed. Validate the current index against the captured device identity at activation and destination; on mismatch require reselection. Treat identity-based restoration as a runtime requirement if unavailable. | scroll_area supplies continuous layout, not stable device-key reconciliation. The excerpt shows only $item.label and device:$index; a stable identifier and return mapping must be verified before promising identity restoration. Proposal 2: alert · revise | device_list_status / spindle_open | For ready plus positive count plus a false spindle profile, replace the generic empty message with one compact nonclosable configuration-mismatch alert. Keep current status-specific empty titles otherwise. Do not expose retained stale entries while the configuration is unresolved. Only show a removed-device warning with verified selection context. Audit a single safe navigation bypass separately, preserving its exact index. | An inventory conflict can be detected, but no previously selected-ID binding is shown. A generic warning must not replace the established loading/error branches or imply that a removed item was observed. Checks/uncertainties: Use synthetic zero, one, two and sixteen-device inventories, long matching prefixes, duplicate labels and a disappearing last item. | Check profile true/false/missing with retained data, loading, error and direct entry from the Marlin plural route. | Verify last-row focus by rotary, two-button, keyboard and joystick, touch scrolling without navigation, Back and resize restoration. | Confirm the selected spindle-alt slot is the intended one, never a fallback device or a machine request. | Populated layout, stable IDs in the repeat contract and destination-side reconciliation are unseen. listbox's 16 static options cannot bind to this inventory; configurable_entry_list would invoke gesture descriptors rather than the required typed navigation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/spindles.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
