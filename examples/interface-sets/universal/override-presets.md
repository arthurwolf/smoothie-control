# Override presets — screen design history

**Source:** [override-presets.yaml](override-presets.yaml) · ID `universal-override-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ead6602490f971fed172081bcff141ef37746f43d34a1380c18fc1d25524517e` (working-tree version; may differ from Git).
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

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `override-adjust.yaml`.

Direct incoming source references (2, not a reachability claim): [override-adjust.md](override-adjust.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2308/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4869/−735).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+95/−261).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+237/−196).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+54/−11).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+5386/−6339).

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

Catalogue case 493. The controls here write session drafts, not immediate overrides. At 800×480 the 50–125% feed choices are usable but the group leaves considerable space beneath Review draft. At 360 a 4+1 arrangement gives 125% an exaggerated full row; at 640×172 50% is visibly larger than the other choices. The 256×144 row fits but hits are shallow. The historical button_group pattern is more promising here than on direct command pages: it permits empty controlled selection. segmented_control defaults an empty value to the first choice, a false indication for null or custom drafts. Proposal 1: button_group · accept | n9–n36 | Use separate target-guarded selectable groups with string keys for 50/75/100/110/125 for feed and flow, 25/50/75/100 for speed. Bind value from the matching session draft only when it equals a preset, otherwise empty; on select map the chosen key to the corresponding numeric session state only. Keep an empty initial key. Use a horizontal group where it fits; on round use a single vertical group if measured targets fit, otherwise retain independently guarded equal-width two-row buttons with stable focus IDs. | Provides a persistent selected marker and reduces no-op node replacement while preserving custom drafts; avoids a false mandatory default. Proposal 2: key_value · accept | n38 / n39 | Show Draft and the actual matching session percentage in a foreground inline pair, stacked on narrow chords when necessary. Preserve Choose a preset for absent draft and show a custom retained percentage even when no preset matches. | Makes the pending value readable without implying it was applied or losing non-preset edits. Proposal 3: label · revise | Review draft | Use Draft as the persistent readout label, explicit Choose a preset when absent, and target-specific accessible names for the choice group and Review draft. Where ambiguity persists, incorporate Draft into the target heading or readout rather than adding another row. Keep the original guarded push without requiring a preset before exact review. | A separate Draft only label duplicates Draft percentage and Review draft and may cost a complete row on micro. The main issue is clearly distinguishing this page from immediate presets without extra instructional copy. Proposal 4: stack · accept | Feed presets / Flow presets / Laser presets | Use a centered measured stack with equal gaps and shared button fitting on 800 and round. For the bar retain the side-by-side choices and review block with consistent percentage type. Keep the compact 144p row visible and use spare space for readable targets before adding space below. | Removes disproportionate 125% emphasis and the mismatched 50% caption while retaining direct choice comparison. Proposal 5: alert · accept | override-blocked | Show the actual missing capability or conflicting flow/speed condition next to the draft, nonclosable and explicitly about application being unavailable. Do not transform selection into a set_override request or weaken downstream Apply guards. | Explains why a valid local draft may not be actionable. Proposal 6: empty_state · revise | unavailable-reason | Use mutually exclusive error and non-error fallback instances or retain existing separately guarded buttons. Error goes to shared connection/discovery; loading or unsupported goes to shared extensions. Keep the correct feed/flow/speed title and do not mutate draft state on these branches. | An empty_state has one static action label, so a single instance cannot safely switch its caption and route using live profile data. Its minimum action size also matters on short panels. Proposal 7: scroll_area · accept | Override presets | Use a single vertical overflow viewport for preset content when needed, leaving review and shell reachable and avoiding nested same-direction scrolling. | Preserves option heights rather than forcing all choices into a narrow chord. Checks/uncertainties: Verify separate button_group screen bind keys, selectable:true, empty initial and controlled string value derived only from exact session preset matches; events.select maps recognized keys to numeric session values. The group stores a screen key before emitting; no machine_request is permitted. | Test all feed/flow and speed choices, null, zero, custom 97, a previous matched value, repeated selection and independent draft retention. Use equal-width 3+2 or 2+2 compact alternatives if group layout fails. | Test touch, wheel, rotary, arrows, joystick and two-button activation, selected/focus contrast, full review push arguments, existing Back history and resize. Preserve downstream conflict and application checks. | The selected-state render, repeated no-op focus behavior, target-specific limits and caller history when cycling Review draft/Presets are unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #override-presets-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#override-presets-0-1). Historic evidence; reconcile actual current revision before acting.

Give the percentage choices the space: 75 · 51 × 28 → 166 × 64 px Choosing a percentage is the primary decision. On narrow portrait displays, use a vertical bank of five equal-height presets with larger numerals, followed immediately by the draft and centered Review action. This uses the otherwise empty middle while retaining scrolling and fixed exits. On landscape bars, make the preset bank as tall as the adjacent draft and Review group, with larger numerals and a centered inline Review action. On Universal Small, tighten horizontal spacing and use compact numerals to encourage five equal choices on one row instead of an oversized isolated 125. Increase their height at the expense of the oversized Review tile. On the shortest panels, reclaim draft padding for taller presets. Center unavailable messages without centering scroll containers. Preserve the balanced standard round layout. On Universal Large, give presets more height and center the state reading. Unpictured dimensions, conditional flow and speed choices, populated drafts, unavailable states, physical key hints and round-edge clearance require verification. Check valid preset limits and companion rail frames separately. Universal Large also needs a size-policy review because the requested threshold above 800 × 600 differs from the current 600 × 400 minimum.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../docs/research/screen-reviews/universal/override-presets.md). Historic evidence; reconcile actual current revision before acting.

# Override presets Source is `examples/interface-sets/universal/override-presets.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `207af0f895a30a78c3dfceef6e177bc1958a61979fa77756feeb924fbedc712c`). The historical key hint overlaps 50 and the three-digit captions break across lines. See the [shared preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `1ef6d2cd05560aee1992697cd616b7c0e1dc4d1042251882db248617525dd9a6`. Five presets, the review link and missing requested value fit. Historical desktop Universal browser replay JPEG SHA-256 `081194e83208363488b78a8c36e41554e401eeca880423cd03602fd607a5a3f8`. Three-digit presets wrap mid-number in the historical segmented row. Compare numeric preset repair.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
