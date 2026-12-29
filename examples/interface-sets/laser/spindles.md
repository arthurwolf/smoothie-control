# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `laser-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `df897813a33bc0960e209d78f919f3d9970476aa3b30242bf3374bfc047ce0c7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `back` (7), `empty_state` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

Outgoing authored navigation targets (sample): `shared/machine-v1/common/spindle.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1189/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+19/−19).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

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

Catalogue case 137. The Laser Spindles screen has a clear centered ready-empty presentation on 800×480, 360 round and 256×144; the 640×172 title and right rail also leave the message comfortably centered. The parent plural link is driven by spindle array length, whereas this repeat requires the spindle profile flag. A nonempty array with that flag false can therefore lead to a misleading No spindles available. A simulated empty view does not settle the real machine configuration. Populated selection must carry the correct identity, not merely a plausible label. Proposal 1: scroll_area · accept | spindle_open | Use a labeled filling vertical viewport only for the populated repeat, retaining max 16, profile filter, $item.label and device=$index push. Do not vertically center overflow. Keep the empty state as a mutually exclusive filling sibling, not inside the list. Wrap long labels or provide a full-name reading path without internal button scrollbars. | Supports all configured entries without pagination or disrupting the already good empty presentation. Proposal 2: label · accept | device_list_status / spindle_open | Distinguish a populated spindle array with unavailable profile mapping from a genuinely empty ready list. For invalid or duplicate labels, show a concise identity warning and use a verified unique device identifier before allowing ambiguous selection; never invent an identifier. Preserve the existing configuration failure text when applicable. | Avoids selecting the wrong spindle through a plausible label or mistaking an inconsistent profile for an empty machine. Checks/uncertainties: Exercise the originating Installed peripherals branch with profile true/false and 0, 1, 2, 16 and over-limit spindle records. Keep configuration loading, read error, unavailable mapping and genuine ready-empty states distinct; preserve the existing single-device bypass only where the resolved output matches. | Inspect the actual repeated $item.label and $index values against machine.devices.spindle_slot for every configured row, including gaps, duplicate names, removal and reordering. Require the destination to reject an invalid explicit index rather than silently falling back to the default spindle. | At 800×480, 360 round, 256×144 and 640×172 verify full distinguishing names, edge clearance and a continuation cue clear of focused content. Check touch swipe versus tap, wheel, keyboard, joystick, rotary and two-button traversal to the final record. | Open the selected device, return, resize and restore the same identity and list position. Selection and navigation must never issue set_output. Verify Back to peripherals and the distinct Stop confirmation route. | No populated view, over-limit policy or safe upstream/downstream identity contract is supplied. The 16-entry limit is explicit, but silently discarding additional devices would require investigation. menu_link.text is not bindable, and listbox/data_table rely on literal option or row keys; none is a direct substitute for the current dynamic repeat.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/spindles.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
