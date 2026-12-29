# Interface preferences — screen design history

**Source:** [preferences.yaml](preferences.yaml) · ID `universal-large-preferences` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `332974487b26def0c056fc390898fb4ad669be8141f5a69b2ad6d5305cdf1aa5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Interface preferences such as the jog step and a feedback tone test.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `text` (18), `navigate` (11), `button` (9), `menu_link` (8), `divider` (4), `back` (3), `fieldset` (3), `icon` (3), `play_sound` (3), `segmented_control` (3), `set_state` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Interface preferences`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `concat(text(session.jog_step ?? 0.1), " mm")`, `Exact preset (mm)`, `0.01`, `0.1`, `10`, `Test feedback tone`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `concat(text(session.jog_step ?? 0.1), " mm")`, `exact_choice`, `text(session.jog_step ?? 0.1)`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Exact preset] Interface preferences
- Universal workspace > [Settings] Settings and information > [Interface preferences] Interface preferences

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [motion.md](motion.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1423/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2333/−410).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+43/−2078).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+138/−85).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+2/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+388/−69).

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

Catalogue case 345. The 800×480 and 360 views already have the appropriate fieldset and four-way segmented_control. The prominent 0.1 mm display and highlighted 0.1 segment convey the current session distance. The feedback-tone button is disproportionately large on the wide view. At 640×172 the control itself is almost entirely below the fold; at 256×144 generic workspace facts appear first. The relevant setting is a session Exact preset, not a universal jog step or a movement request. Its role must not be confused with fixed fine/coarse steps or rotary motion. Proposal 1: fieldset · revise | exact_preset | Keep the existing filled exact_preset fieldset and small gap. Use a fixed legend such as Exact preset · mm, retaining the actual scoped X/Y/Z context where verified. Keep centered n24 and controlled preset_distance. Check selected border contrast through existing theme parts without altering unrelated callers, and reduce the tone-test row to a secondary measured height. | Linear jog step could imply that every jog control changes. The supplied input rules explicitly restrict this preset to the positive distance copied into an Exact draft. fieldset.legend is literal, and segment highlight styling belongs to its component part rather than an invented selection prop. Proposal 2: stack · accept | n24 / preset_distance | On short landscape use a small-gap horizontal stack with a measured readout cell and growing four-choice control; allow a compact heading. On round retain the stacked readout. Keep the exact key-to-number mapping and Test feedback tone's 600 Hz, 70 ms action unchanged. | Makes every distance selectable on entry rather than showing only the previous value. Proposal 3: scroll_area · accept | Test feedback tone | Put preferences before secondary workspace facts in a single labeled overflow body on compact fallbacks; preserve exits and reveal focused segments and tone test. | Retains all actions without shrinking the segment targets. Checks/uncertainties: Inspect literal keys 0.01, 0.1, 1 and 10; ensure change maps screen.exact_choice to the corresponding number in session.jog_step. Confirm display and selection use the same default and handle nonmatching values without silently replacing them. | Check through Motion and Settings entries, including X/Z-only machines and rotary auxiliaries. Verify Exact draft copying is separate from movement and fixed steps remain unchanged. | Test segment focus versus selected tint, indicator contrast in both themes, 44/56 px group minima, touch edges, keyboard, rotary, joystick and two-button navigation. Inspect the short-bar label and readout beside the group and Back after resize. | Test the independent 600 Hz, 70 ms play_sound action without a machine request; assess actual large-workspace eligibility before compact deployment. | No nondefault segment, physical audio result or short-bar scrolled state is shown. Historical radio-group alternatives would use more height; date, time and PIN controls have no supported preference here.

### Historical comparison or proposal — component-adoption-gallery.html #exact-context
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#exact-context). Historic evidence; reconcile actual current revision before acting.

Read the preset with its unit and axes: The workspace groups the current amount and the four choices under the affected axes. The unit stays beside the value and the tone test is outside the group. Core test 246 checks each distance by touch or button activation, selection after resizing and absence of machine requests.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/preferences.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/preferences.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/preferences.yaml 11 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/preferences.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #preferences-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#preferences-2-1). Historic evidence; reconcile actual current revision before acting.

Give the jog presets the space the tone test gets: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The immediate decision is which jog increment to use. Give the four presets equal, larger touch targets, emphasize the current value and keep the tone test secondary. On round displays, use two balanced rows instead of three presets above a solitary 10. On the narrow portrait bar, enlarge the existing wrapped controls. On the shortest landscape screen, reclaim readout padding for the presets. Preserve the dedicated landscape rail, normal shared square layout, scrolling and Back/Stop. Center the short machine state in both large sidebar variants. Unpictured compact, round and large fallback roots need render verification, particularly wrapping, physical hints and round-edge clearance. Check rail continuity with companion destinations, live value refresh and valid preset limits separately. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400.

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/universal-large/preferences.md). Historic evidence; reconcile actual current revision before acting.

# Interface preferences Historical round browser first frame at 360×360 with the synthetic profile (JPEG `6b50be52a333d3115cb746ee5db03556028a0ba358792967e2c43ef47c568e0b`). The historical header truncates and mm wraps onto its own line on each preset where the first key hint competes with the number. The two explanation blocks fit. Recheck the [shared title, hint and preset repairs](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `c6b83fb37aade604de7192bc3d6e7601e4a0349eb3138a3b581ebe2eceac10e2` for universal-large. The historical jog-default buttons split numbers and units into two lines. The selected step and tone control fit. See the [shared preset finding](../shared-causes.md). No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `81ecff21929c037c5bc93489cc7adb75e4efb5de16cec59401ce9ec0f8477dca` for universal-large. Historical jog presets wrap and clip units, and the first key hint crowds its value. The selected-step card fits. See the [shared preset and hint findings](../shared-causes.md). No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
