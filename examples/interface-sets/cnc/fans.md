# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `cnc-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7aeac2d091de44e629b9971dfa485fa78fa81c48a4dc11a49bb83e628e30eacd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `button` (8), `text` (6), `machine_request` (4), `navigate` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Fans`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Tune] Tune job > [Fans] Fans

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+521/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+7/−5).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+39/−3).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control/examples/interface-sets; grep -n -A3 'target: "shared/machine-v1/common/temperature.yaml"' cnc/prepare.yaml | grep -A3 "n11" | head -3; awk '/id: "n11"/{f=1} f&&NR<400' cnc/prepare.yaml | sed -n 1,4p | cut -c1-200; for p in fans heaters switches; do echo "== $p"; grep -ln "target: \"$p.yaml\"" cnc/*.yaml | head -3; done; grep -n -B2 -A12 'target: "fans.yaml"' cnc/peripherals.yaml | grep -n "visible_when\|text:\|enabled_when" -A1 | head -12 | cut -c1-200; grep -n "empty\|No fans\|none" cnc/fans.yaml | head -5 | cut -c1-160

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 62. Every supplied Fans view is empty. The 360 circle already centers No fans available; at 800×480 and 640×172 it is stranded under the title, while 256×144 has little spare height. The populated source reveals a more important issue: fan_name alone has the profile visibility guard, and the small switch has a blank label and can appear off for missing feedback. The empty preview cannot establish actual row sizing. A switch is appropriate only for explicit full/zero operation, not as a speed editor. Proposal 1: empty_state · revise | device_list_status | Apply a consistent profile/mapping visibility condition to the row, derive the complementary empty condition and retain loading/error/ready/unknown wording. Center the empty body outside the list. Use a separate error-only empty_state with action_text: Machine configuration and events.action pushing shared discovery; use a text-only instance otherwise. | The final visible-row predicate must cover the entire repeated group, not merely the name. empty_state has one fixed action_text and a 44 px action minimum. Proposal 2: card · accept | fan_name | Wrap each existing device row in a small-padding card, retaining the original repeat scope, identity and conditional actions. Keep the name button distinct, with a navigation symbol and visible edge. | Makes the controlled fan apparent without joining the name and switch hit zones. Proposal 3: stack · accept | fan_switch | Center name, reading and switch/Off on a row stack with small gap, growing the name and reserving actual control width. Use a second line for feedback when narrow. | Uses space for target size rather than a detached track. Proposal 4: switch · revise | fan_switch | Use a static meaningful Full / Off label and a device-qualified accessible group, verifying the expanded hit name in repeats. Bind value to valid reported PWM >0 and disabled to the inverse of all original guards plus valid 0–255 feedback. Do not optimistically change telemetry; preserve the distinct Off path and 0/255 actions. Require verified request correlation before adding device-specific pending state. | switch uses bindings.value, not on. Its label is literal and also becomes the generated hit button's accessible name. A row's name does not automatically qualify a blank switch. No per-device delivery binding is shown. Proposal 5: tag · accept | fan_stale | Retain Stale and add mutually exclusive No reading and Wrong unit tags with text, not color alone. Keep an independently gated Off fallback where the existing valid PWM command permits it. | Separates missing feedback from known zero without hiding the existing zero-output route. Proposal 6: label · accept | fan_name | Show a compact foreground reported percentage from valid PWM only, using the same conversion as fan detail; keep it passive and separate from the name button. | An intermediate fan setting is recognizable before toggling it off. Proposal 7: alert · accept | locked-set-output | Use a small nonclosable local alert for a confirmed inability to control outputs. Retain the independent unmapped_outputs count as outputs, not specifically fans; distinguish missing support from explicit denial. | Explains unavailable switches without manufacturing a fan count. Proposal 8: scroll_area · revise | Fans | Use one labeled vertical fill area with a single repeated row template, fade disabled if the existing cue is present. Keep the empty state outside. Preserve identity through the repeat/runtime and check node expansion at maximum count. | A scroll_area supplies scrolling, not automatic stable-ID restoration or an arbitrary number of child slots. Checks/uncertainties: Render 0, 1, several and 32 fans, profile false with records, missing ID, stale, wrong unit, intermediate PWM, and output restrictions. Confirm no false Off indication or 255 request on invalid data. | Verify fan_name pushes the correct slot after reorder and that fan_by_slot resolves the original $item.id. Probe separate switch, Off and name hits, including compact and round chords. | Check no duplicate pending request, denial and uncertain outcomes with a simulated dispatcher. Traverse and restore the last row using all supported physical inputs and touch. | No populated repeat, slot/index contract, per-fan delivery source or device-specific accessible-name mechanism is demonstrated. The reason for the empty fixture is not established.

### Historical comparison or proposal — component-adoption-gallery.html #fan-list-short
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#fan-list-short). Historic evidence; reconcile actual current revision before acting.

Check whether the panel found any fans: The blank area above Back and Home now says No fans available. The message fits without scrolling. All ten short-panel interfaces showed the full text for loading, failure, missing configuration and an empty list.

### Historical comparison or proposal — component-adoption-gallery.html #stale-output
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#stale-output). Historic evidence; reconcile actual current revision before acting.

Check a fan before switching it: The stale value used to appear as On. Its row now identifies the fan, labels the reading Stale and offers an explicit Off action. Fresh readings restore the toggle. Core test 096 checks stale, blocked and fresh states for fans and switches. It inspects the exact target and value of the simulated Off request.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/fans.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/fans.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/fans.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/fans.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch cnc/fans.yaml 2 52.9 x 5.4

### Historical comparison or proposal — panel-random-check.html #s1
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s1). Historic evidence; reconcile actual current revision before acting.

Fans: Detail · 370 pixels changed (0.16%) A fan replaces the folder in the heading. The two controls still occupy only the top of the panel.

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/fans.yaml roobot · 600 px 32.45 35.22 +2.768

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/fans.yaml verre · 600 px 34.69 35.00 +0.311

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/fans.yaml · verre · 600 × 450 34.78 33.78 +2.9%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/fans.yaml · roobot · 600 × 450 34.58 32.16 +7.0%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/fans.yaml · roobot · 600 28.53 28.11 +1.4% 34

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

cnc/fans.yaml · verre · 600 29.69 27.86 +6.2% 35

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
