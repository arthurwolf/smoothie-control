# Override presets — screen design history

**Source:** [override-presets.yaml](override-presets.yaml) · ID `universal-small-override-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6f77a035df89e4e145ac36db09c543adaa01cbd78f06e8dbe892a9a2277181bd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap preset percentages for one override (chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (292), `set_state` (112), `container` (80), `navigate` (53), `text` (46), `icon` (39), `back` (15).
- Current visible labels from authored roots (sample, not a render): `Override presets`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `50%`, `50 %`, `50 %, current`, `75%`, `75 %`, `75 %, current`, `100%`, `100 %`, `100 %, current`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed presets") : (parameters.override == "flow") ? ("Flow presets") : ("Laser presets")`.
- Current variant roots: 14 selector records, including: `{"priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))", "shape": "round"`; `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))`; `{"shape": "rect", "min_width": 320, "min_height": 160, "max_height": 240, "priority": 24, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile`; `{"shape": "rect", "min_width": 540, "min_height": 160, "max_height": 220, "priority": 25, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))", "priority": 1}`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Tune] Tune job > [Presets] Override presets
- Machine dashboard > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Presets] Override presets

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `override-adjust.yaml`.

Direct incoming source references (2, not a reachability claim): [override-adjust.md](override-adjust.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2308/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4815/−681).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+82/−248).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+247/−203).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+58/−15).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+5386/−6342).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 432. Unlike the overview, all percentages here stage a session draft only. The 800×480 row is shallow while Review draft is a much taller target; the 360 layout leaves 125% alone across a row. At 256×144 the five inline options are small, and at 640×172 the two-column arrangement gives the percentage group little height and a disproportionately bold 50%. Complementary active/no-op buttons are mutually exclusive, so they do not necessarily produce duplicate simultaneous focus stops, although changing node identity may disrupt focus. A controlled picker is reasonable; a segmented_control would incorrectly highlight its first option for an empty key. Proposal 1: button_group · revise | n9–n36 percentage pairs | Use a dedicated group per parameter with stable string keys and a distinct local bind. Derive bindings.value from the corresponding session percentage, returning a nonmatching key or empty string for null, -1 and custom values; never seed a false selection. Map events.select through exact recognized string keys to the original numeric session writes, ignoring unchanged picks. On round use two controlled groups sharing the same derived session selection, with equal cell widths and centered 3+2 or 2+2 rows. Preserve a visible Draft readout so tint is not the sole cue; retain the original gated buttons where group fit or focus fails. | button_group supports selectable and a controlled value but its items are static, its highlight is tint only, and separate groups cannot share a single internal choice safely without explicit controlled values. It also does not expose per-item dynamic styling or suppress reselection events automatically. Proposal 2: key_value · accept | n38/n39 | Use foreground Draft, with exact session percentage or Choose a preset for absent/-1. Stack on round, inline on micro and bar. Keep Review draft visible under its original profile conditions and pass the unchanged override argument. | Clarifies that the selection is not reported or applied; saves a line on the narrowest rectangle. Proposal 3: stack · accept | Review draft | Center a measured column of choices, draft and review on 800 and round; use equal-height group rows and a smaller secondary navigation row. Retain the bar's two-column arrangement and use its spare height for the selector. | Makes the primary action easier to hit without enlarging the review detour. Proposal 4: empty_state · accept | unavailable-reason | Use small centered mutually exclusive fallback instances with bound profile reason and existing Tools or Machine configuration action, retaining compact labels on 144p. | Makes the exceptional state purposeful rather than leaving a detached link. Checks/uncertainties: Verify feed/flow 50/75/100/110/125 versus speed 25/50/75/100, zero/custom/unset and repeated picks. No choice sends set_override or silently updates another session target. | Check the status of unsupported override capability separately from local draft selection. Review draft must push override-adjust.yaml with the same override, respecting extruder/laser conditions; test entry from Tune and the adjustment detour without losing context. | Compare 56/44/32 px group minima to usable panel height. Test touch, key hints, keyboard, rotary, joystick and two-button traversal, selected versus focused contrast, Back, filtering, resizing and profile recovery. | No selected-state render, profile failure, actual speed semantic contract or interaction evidence is supplied. The apparent first-option emphasis on the bar is not proof of a selected draft.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/override-presets.yaml 7 9.3 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/override-presets.yaml 7 6.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/override-presets.yaml 7 21.0 x 3.8

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../docs/research/screen-reviews/universal-small/override-presets.md). Historic evidence; reconcile actual current revision before acting.

# Feed % presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `177c24ed16c185cea961588c0e941052cc08405ccdeebb7e5a80623adfa7d099`). The full heading fits, but the historical five numbers still put their percent sign on the second line. The focused hint overlaps the smallest preset. Recheck the [shared numeric preset and hint repairs](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-presets.md#browser-initial-256144-compact). SHA-256 `27704381bf919822cf4c5d1162c0840490e8e1a094607a9cfdaaf46265c5cdc3`. This assessment covers the historical initial view. Interaction requires separate evidence. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4557bd3847e10949d01d503c691db2f7cfc55774ebca39b2c66eeceb20fd124f` for universal-small. All five feed presets are visible, with percent signs wrapped onto a second line. Review and apply and the unset request fit. No control was activated. The desktop wrap is the same historical caption problem documented in the [shared numeric preset repair](../host/numeric-preset-fit.md). The current universal-small template has 45 numeric button definitions across its layouts and override branches. Each has a numeric-only visible caption, a percent-bearing accessible label and a minimum width of at least 44 px. This source readback supplements the matched browser evidence linked above.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
