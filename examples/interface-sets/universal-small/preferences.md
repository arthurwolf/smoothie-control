# Interface preferences — screen design history

**Source:** [preferences.yaml](preferences.yaml) · ID `universal-small-preferences` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e4b7cc670bea2de2845373fff35f022738a9f03352b7e32b71e23e04c018b0a3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Interface preferences such as the jog step and a feedback tone test.

- Root kind: `container`.
- Component/node kinds in current source: `button` (61), `container` (40), `text` (24), `set_state` (22), `back` (7), `navigate` (7), `play_sound` (7), `icon` (5), `fieldset` (2), `segmented_control` (2).
- Current visible labels from authored roots (sample, not a render): `Interface preferences`, `concat(text(session.jog_step ?? 0.1), " mm")`, `Exact preset (mm)`, `0.01`, `0.1`, `10`, `Test feedback tone`, `Back`, `Stop`, `Preferences`, `text(session.jog_step ?? "No reading")`, `Applies to Exact · X, Y, Z`, `0.01 mm`, `0.01 mm, current`, `0.1 mm`, `0.1 mm, current`.
- Addressable binding references (sample): `concat(text(session.jog_step ?? 0.1), " mm")`, `exact_choice`, `text(session.jog_step ?? 0.1)`, `text(session.jog_step ?? "No reading")`.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 45, "shape": "round", "min_width": 160}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 47}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Exact preset] Interface preferences
- Machine dashboard > [Settings] Settings and information > [Interface preferences] Interface preferences

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [motion.md](motion.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+882/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2015/−263).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+15/−405).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+74/−63).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+817/−143).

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

Catalogue case 435. The 800×480 and 360 variants already use a filled fieldset and controlled segmented_control for four XYZ exact presets, with the current 0.1 mm clearly visible. The 800 layout leaves much of the lower body empty while Test feedback tone dominates the selector. At 256×144 and 640×172 the fallback uses separate complementary buttons, with 0.1 visibly selected, plus a separate scope line. This is a session preference, not an axis movement or a machine setting that requires an Apply request. A knob, stepper_input or slider cannot naturally express the four nonuniform increments; radio_group would consume more vertical space. No date, PIN or time setting exists here. Proposal 1: segmented_control · revise | preset_distance and n11–n18 | Keep the working roomy selector. On compact roots trial literal keys '0.01', '0.1', '1', '10' with a distinct exact_choice screen key and bindings.value derived from the verified effective session step. Return an unmatched nonempty key for an unsupported value; use the documented default only if it is actually effective. Map events.change to the four exact numeric session values exclusively. Combine the scope/unit line with the readout to recover height. Retain original compact buttons if selected contrast, key fit or focus behavior regresses. | The small segmented_control has a 32 px minimum; it may exceed the existing compact row and its highlight is a tone-tinted border, not the compact variant's solid selected surface. Empty controlled values automatically highlight the first item. The compact and roomy missing-value expressions differ. Proposal 2: stack · accept | exact_preset / n7–n9 / n20 | Center the measured picker-and-test group vertically when it fits on 800 and round. Give the current value stronger centered type and adjacent mm. On micro and bar combine the scope and unit into one compact line above the selector, move the readout into that group and give the saved height to the four targets. Make Test feedback tone a proportionate separate row. | Improves perceived priority and compact hit area without creating a second editable step field. Checks/uncertainties: Check missing, default, custom and all four legitimate values, including same-value reselection, across both entry paths. Verify selection is distinct from focus and that no menu detour changes the stored numeric type or silently chooses 0.01. | Confirm exact preset consumers seed only the eligible XYZ draft when deliberately selected. Fixed steps and rotary modes must remain unaffected. Tone test must issue only one play_sound at 600 Hz for 70 ms, without changing jog_step or requesting motion. | Compare 800 vertical centering and smaller tone emphasis, 360 chord clearance, 256/640 compact line fit, long translations, dark/light contrast, touch, keyboard, encoder, directional and two-button access. Preserve Back, Stop and restored focus after resize. | The effective session default on this specific screen and handling of externally supplied custom increments are not fully shown. The actual selected/pressed rendering and sound output on hardware are unverified.

### Historical comparison or proposal — component-adoption-gallery.html #exact-choices
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#exact-choices). Historic evidence; reconcile actual current revision before acting.

Select a distance without losing focus: Each distance now keeps the same focus target when selected. The previous row swapped between separate selected and unselected buttons. Core test 246 checks each distance by touch or button activation, selection after resizing and absence of machine requests.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/preferences.yaml 6 11.8 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/preferences.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/preferences.yaml 6 26.4 x 3.8

### Historical comparison or proposal — astra-screen-design.html #preferences-1-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#preferences-1-0). Historic evidence; reconcile actual current revision before acting.

Give the jog presets the space the tone test gets: 10 · 84 × 28 → 84 × 60 px The immediate decision is which jog increment to use. Give the four presets equal, larger touch targets, emphasize the current value and keep the tone test secondary. On round displays, use two balanced rows instead of three presets above a solitary 10. On the narrow portrait bar, enlarge the existing wrapped controls. On the shortest landscape screen, reclaim readout padding for the presets. Preserve the dedicated landscape rail, normal shared square layout, scrolling and Back/Stop. Center the short machine state in both large sidebar variants. Unpictured compact, round and large fallback roots need render verification, particularly wrapping, physical hints and round-edge clearance. Check rail continuity with companion destinations, live value refresh and valid preset limits separately. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/universal-small/preferences.md). Historic evidence; reconcile actual current revision before acting.

# Interface preferences Historical round browser first frame at 360×360 with the synthetic profile (JPEG `9e594f706d75c16361375c51d8c572329e73bfa3df23c14231a9ac18cc48e98b`). The compact density exposes the current step and feedback tone button. The historical title still truncates and the unit wraps under all four preset numbers. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4fb210db1aae3b714a192dd10cc15931d908978a09057468a97fc0b27f412e03` for universal-small. The historical jog-default buttons split numbers and units into two lines. The selected step and tone control fit. See the [shared preset finding](../shared-causes.md). No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `fa97a7104dc1da2ebb548fcc72a8a3f4bcb32ac1edff336c921471c17baec117` for universal-small. Historical jog presets wrap and clip units, and the first key hint crowds its value. The selected-step card fits. See the [shared preset and hint findings](../shared-causes.md). No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
