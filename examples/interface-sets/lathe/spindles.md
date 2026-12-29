# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `lathe-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `325045dc19ac6333d38f16e976b78f5887ec06165b5c7a0512e93ecd63b16893` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `back` (7), `empty_state` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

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

Catalogue case 168. No spindles available is properly centered on the 800×480 and round 360 views, with similarly clear 256×144 and 640×172 fallbacks. The blank space serves the empty state; it does not justify illustrative RPM or actuator widgets. This route normally exists for multiple spindles, but the fixture is empty. Populated entries repeat up to 16 dynamic device labels and push the common spindle page with device=$index. A static listbox or select cannot reproduce that live collection, and a knob would both add a control and assume a unit that this screen does not establish. Proposal 1: scroll_area · revise | spindle_open | Keep the repeat, max 16, profile gate and device=$index navigation in a single labeled growing viewport only for populated data. Use fade:false with an existing tested overflow cue, or provide clearance for the 20 px fade. Wrap long button names and preserve their full accessible identity. Verify current row-to-device identity against the receiving screen; require runtime support if reordered indices cannot be safely invalidated. | The dynamic repeat and identity validation are appropriate, but scroll_area has no scrollbar property and its default fade can cover a final label. A reused index cannot by itself guarantee spindle identity. Proposal 2: stack · accept | spindle_open | Within the populated body use a small-gap stretched column of content-sized rows. Center a fitting short group and start overflowing groups at the top. For exactly one valid device audit whether the caller can safely bypass this chooser with the same device argument and one Back; otherwise keep a centered labeled link, never auto-activate the device. | Uses the center well for a short collection without turning 16 entries into tiny targets or creating a redundant navigation stop. Proposal 3: label · revise | device_list_status | Keep device_list_status as the one centered empty_state. Extend its bound title for a ready, nonempty inventory filtered out by the profile, for example Spindles unavailable for this profile. Preserve loading, error, unavailable and genuine ready-zero titles. Do not make retained stale device entries actionable during a configuration change without verified context. | A false interface_profile.spindle is not necessarily a reported control capability or host denial. A separate label risks duplicate empty content and lacks intrinsic text centering. Checks/uncertainties: Exercise zero, one, two and 16 spindles, profile true/false/missing, duplicate labels, long translated names, loading with retained data and reorder while focused. | Check Installed peripherals' count-dependent direct versus plural paths and direct entry here. Validate the exact device argument and one Back from any permitted single-link bypass; never trigger the only device on render. | At all four sizes test swipe and wheel, keyboard, joystick, rotary and two-button traversal, selecting the last device and restoring its context after resize. No spindle request should be issued by this chooser. | The current spindle identity contract, default-device behavior, physical focus naming and populated row heights cannot be verified from empty renders.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: No spindles available is centered on a vast empty strip while title is vertical. recommendation: Use a compact empty-state explanation or health link, preserving the right navigation rail.

### Historical comparison or proposal — component-adoption-gallery.html #spindle-empty
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#spindle-empty). Historic evidence; reconcile actual current revision before acting.

Check whether any spindle is configured: After the read finishes the panel identifies the missing spindle mapping. The same round panel shows a loading message while the profile is pending.

### Historical comparison or proposal — component-adoption-gallery.html #spindle-loading
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#spindle-loading). Historic evidence; reconcile actual current revision before acting.

Wait for the spindle configuration: The message tells the operator the panel is still reading the configuration. The simulation supplied a loading profile with zero mapped spindles.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/spindles.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
