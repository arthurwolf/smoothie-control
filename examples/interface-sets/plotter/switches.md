# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `plotter-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b65f9e99eb33101f7fdebc2c38307df89f44f712f5a43dda7e7ddcd349013897` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (8), `button` (6), `machine_request` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `navigate` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Switches`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`, `Switch on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Plot workflow > [Job] Job > [Tune] Tune job > [Switches] Switches

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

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

Catalogue case 233. At 800×480 No switches available sits directly under the title above a nearly empty page. The 360 sample centers it in two lines, while the 256×144 and 640×172 roots use bottom exits and a comparatively tall header. The supplied populated source shows a blank literal switch label, an independent fallback Off and a stale tag. An unknown non-stale record can currently produce an unchecked-looking switch alongside Off, obscuring the difference between unknown and confirmed zero. Proposal 1: empty_state · accept | device_list_status | Give the empty state the remaining body height and center its short message on rectangular roots, matching the effective round treatment. Compute emptiness from finally displayed switch rows, preserving loading, error, unavailable and ready-empty wording. | Makes the intentional absence clear without suggesting a failed render or creating a fake output. Proposal 2: card · accept | switch_name / switch_switch / switch_off | Group each mapped $item.label, its observation and the switch or fallback Off in one small-padding surface. Center name and control on the same row where possible; wrap long names without making the entire card a command. Reserve separate, stable hit rectangles for the fallback. | Associates the command with the right output without enlarging the accidental activation region. Proposal 3: switch · revise | switch_switch | Keep $item.label visibly paired with a controlled switch using a meaningful literal label only if the expanded hit receives a verified device-specific accessible name. Otherwise retain an equivalent explicitly named primitive control until shared support exists. Show it only when the observation is known, non-null, nonnegative and of switch unit, applying any stricter validated domain. Keep original controllable, connected and set_output guards, with the inverse observed 0/1 request to $item.id. Require correlated pending suppression before claiming safe rapid-repeat behavior. | The registry's switch.label is a fixed string copied directly into the expanded .hit button, not a bindable device label. It has no loading property or target-specific request state; an outer card label does not automatically provide the needed accessible association. Proposal 4: tag · accept | switch_stale / switch_off | Use nonclosable small Stale, No reading or Unit mismatch tags instead of an unchecked disabled switch for unusable data. Keep the existing separate guarded Off request where originally offered, with explicit device context and no On option from an invalid observation. | Preserves the available deactivation path without misrepresenting telemetry. Proposal 5: alert · accept | locked-set-output / unmapped_outputs | Use a nonclosable small alert for the existing control-capability restriction and keep unmapped output counts distinct from the switched list. When supported, display per-device denied or unresolved outcomes adjacent to the affected row, not as global success. | Separates unavailable control from missing mappings and unconfirmed delivery. Proposal 6: scroll_area · accept | Switches | Place populated cards in one growing vertical viewport with an overflow indication and safe circle insets. Keep exits outside it and do not nest same-axis scrolling. | Supports many devices without shrinking switches or splitting the list into pages. Checks/uncertainties: Check configuration loading, error, unknown, ready-empty, unmapped-only, mixed and maximum inventories. Keep machine.devices.unmapped_count distinct from eligible switch count. | Test known zero and positive observations, unsupported values, stale, negative, null, invalid units and disabled controls. Preserve original independently guarded Off in fallback cases; no On from unusable evidence. | Inspect touch boundaries between similar devices, label and thumb alignment, noninteractive name and separate Off. Ensure no request on scrolling, focus or repaint; simulate exactly one permitted matching set_output. | Use physical focus through the last offscreen output, return and resize. Check removal/reorder and denial or uncertain delivery during system recovery. | Only the empty view is pictured. Per-output pending, refusal and identity-association contracts and physical dimensions are missing. A status_led alone would lose immediate control; toggle_button also has a fixed label and cannot solve the naming issue.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/switches.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/switches.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/switches.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch plotter/switches.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/switches.yaml blueprint-dark · 172 px 34.54 36.83 +2.289

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/switches.yaml · blueprint-dark · 172 × 640 31.47 32.56 -3.4%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/switches.yaml · blueprint-dark · 172 27.98 27.18 +2.9% 31

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

plotter/switches.yaml · botify · 360 27.53 26.49 +3.8% 37

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
