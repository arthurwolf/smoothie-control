# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `universal-large-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `262ac775a46cff8e7aed292dc22a23ee8046153e9ff6c82ec267b44d4cfc02de` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (10), `navigate` (5), `menu_link` (4), `button` (3), `divider` (2), `machine_request` (2), `set_output` (2), `back` (1), `empty_state` (1), `icon` (1), `progress` (1), `switch` (1), `tag` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Switches`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- Universal workspace > [Job] Job > [Tune] Tune job > [Switches] Switches

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+447/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+48/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+51/−6).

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

Catalogue case 361. No switches available is centered on 800×480 and in the 640×172 task pane. On the 360 circle the first viewport instead contains Idle, None selected, Progress, Job and Coordinates; the 256×144 view likewise exposes shell facts only. No live switch row is pictured. Source shows that an unknown non-stale value can currently draw both a disabled off-looking switch and a separate Off command; that is misleading for coolant, vacuum or another mapped output. Proposal 1: switch · revise | switch_switch | Keep controlled bindings.value and the original typed inverse 0/1 set_output to $item.id, unit switch, only for a known non-null valid switch observation. Preserve controllable, unit, capability, connection and host checks. Verify repeat-time literal substitution into label and the expanded hit name; otherwise require engine support for a device-specific hit label or use a named primitive action that retains the same guards. Add per-target pending suppression only through an established delivery contract. | switch.label is mandatory, non-bindable and copied into its internal hit button's a11y label. A blank label cannot be repaired reliably by a root label alone. The supplied change action also shows no per-device pending or delivery guard. Proposal 2: tag · accept | switch_stale | Keep Stale and add a mutually exclusive small No reading tag for other invalid observations. Preserve switch_off when the current predicate permits an explicit zero request; never offer On from unknown data. | Explains why the normal switch is absent without removing the existing fallback. Proposal 3: card · accept | switch_name | Wrap each repeated item's name and controls in a small-padding card with aligned centers. Keep dynamic text in the bound child, not the fixed card title. Use a common trailing control width and wrap the name before controls overlap. | Makes the controlled device obvious while retaining independently gated actions; costs a little row height. Proposal 4: alert · accept | locked-set-output | Use a small non-closable local warning when timestamp and set_output conditions match. Describe capability unavailable rather than asserting host denial without evidence; retain unmapped_outputs separately. | Explains a disabled list without conflating configuration and authorization. Proposal 5: scroll_area · accept | device_list_status | Reserve exits first; put the output region first in compact layouts and the secondary workspace links after it. Use one continuous labeled viewport for populated rows, replacing it with the centered empty_state after filtering. Keep the wide rail separate. | Makes the task visible on entry rather than forcing navigation through generic facts. Proposal 6: label · additional | switch_name and observed switch state | Retain the bound wrapping name and add a short On or Off observation only for a valid known switch value where it fits. Keep Stale/No reading mutually exclusive and the separate zero control outside the switch hit surface. | Makes reported state legible without relying solely on thumb position, including at reduced contrast. Checks/uncertainties: Obtain labeled fixtures for empty, one, mixed and maximum inventories. Check missing ID, duplicate label, read-only, wrong unit, stale, null, negative and valid zero/positive observations. Inspect expanded repeat IDs and switch hit areas rather than the card bounds. | Simulate named switch activation and explicit Off separately. Verify exact output_id, unit and value, denial and ambiguous delivery without optimistic state, no On from unknown, and no unintended change while swiping. | Check offscreen focus and return by touch, wheel, keyboard, rotary, joystick and two-button schemes. Compare supported large workspaces and fallback eligibility before reordering the shell. | Populated layout, binary value domain beyond the existing nonnegative test, repeated accessibility substitution and per-output delivery channels are not established. The historical color_picker and toggle_button proposals do not match these observed binary outputs.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/switches.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/switches.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/switches.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/switches.yaml 6 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/switches.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-32
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-32). Historic evidence; reconcile actual current revision before acting.

Switches: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — panel-random-check.html #s13
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s13). Historic evidence; reconcile actual current revision before acting.

Switches: Detail · 469 pixels changed (0.12%) The heading gains a toggle and the sidebar labels progress as a percentage. The two switches stay on the far right. Baseline uses recovered icons. Missing paths were resolved from the shared folder.

### Historical comparison or proposal — astra-screen-design.html #switches-10-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#switches-10-0). Historic evidence; reconcile actual current revision before acting.

Give switch names room to breathe: Now fully in view — Settings, Settings · Fixed workspace rail The immediate decision is which output to toggle and whether it is already on. The 172-pixel portrait layout leaves only 12 pixels for the device name in the standard rows. Reduce horizontal overhead and allow names to wrap while keeping Off and the toggle together. Compact rows also expose more devices on the 144-pixel and 172-pixel landscape displays. On round displays, enlarge the switch action and separate rows without widening the cluster toward the curved edges. Keep the large display's existing device rows and make its progress readout inline to expose more navigation. Preserve Back, Stop and scrolling throughout. The tradeoff is less padding on ordinary rectangular panels. Verify wrapped names, physical key hints, round edges and the largest displays in additional renders. Only two off-state devices are pictured. Request populated on-state, unmapped, empty and unsupported examples, confirm observation refresh and configured device coverage, and compare companion destinations for rail movement. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Switches: Job progress stays visible in the workspace while this page is open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
