# Override presets — screen design history

**Source:** [override-presets.yaml](override-presets.yaml) · ID `laser-override-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8bead8f56aa47831c066d2f3e5abb7c8c38cd5c8958e22775442a34b32f0c6fc` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap preset percentages for one override (chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (276), `set_state` (112), `container` (80), `text` (46), `icon` (39), `navigate` (37), `back` (15).
- Current visible labels from authored roots (sample, not a render): `Override presets`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `50%`, `50 %`, `50 %, current`, `75%`, `75 %`, `75 %, current`, `100%`, `100 %`, `100 %, current`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed presets") : (parameters.override == "flow") ? ("Flow presets") : ("Laser presets")`.
- Current variant roots: 14 selector records, including: `{"priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")", "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"shape": "rect", "min_width": 320, "min_height": 160, "max_height": 240, "priority": 24, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"shape": "rect", "min_width": 540, "min_height": 160, "max_height": 220, "priority": 25, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")", "priority": 1}`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")) ?? false)"}`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")) ?? false)"}`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")", "shape": "round", "min_height": 160, "max_height": 319}`.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Presets] Override presets
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Presets] Override presets

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `override-adjust.yaml`.

Direct incoming source references (2, not a reachability claim): [override-adjust.md](override-adjust.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2233/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5482/−858).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+96/−255).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+217/−187).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+77/−18).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+5154/−6766).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 132. The source contradicts the one-tap wording if interpreted as machine application: percentage taps only write the session draft and matching buttons are inert. At 800×480 five equal choices are followed by a subdued Draft percentage panel and a disproportionately tall Review draft. On the round root 125% alone spans the second row, suggesting false priority. At 640×172 the first percentage is larger than its peers; 256×144 gives much of its height to the summary. There is no evidence for treating a default as a current selection. Proposal 1: button_group · revise | n9–n36 percentage pairs | Trial separate horizontal groups only where joined targets remain distinct. Bind value to an explicit matching string key or empty string, not null, so internal last choice cannot reappear. Map select through an allowlist to the numeric session key only when different; use the bound Draft summary as a non-color cue. Keep independent buttons on narrow roots or if focus and selected state are unclear. | button_group can represent an empty controlled highlight, but its selectable highlight is a 30%-opacity fill without a separate selected marker, and every enabled tap writes local state and raises select, including the current option. Its literal options cannot reproduce dynamic per-item locks. Proposal 2: stack · accept | Feed presets / Review draft | Center the measured choice-summary-review group on 800; use spare height for the actual choice row. On round arrange five choices 3+2 with equal cell widths and centered final pair, four speed choices 2+2. Reclaim some micro summary height for buttons and grow the bar's choices vertically. Retain Review draft only for feed/speed and existing push argument. | Restores comparable targets and removes the oversized lone round preset. Proposal 3: key_value · revise | n38 / n39 | Use a compact foreground Draft pair with bindings.value selecting the correct per-target session percent, explicitly preserving zero and exact custom values. Show Choose a preset for the actual absent sentinel. Keep a dedicated centered numeric text where it is more readable, and no highlight for a custom draft. | key_value's default caption/body treatment does not guarantee a prominent or centered draft. Missing and nonpreset drafts cannot be conflated. Proposal 4: alert · accept | override-blocked | Use a nonclosable short warning for unsupported controller capability; distinguish profile failure from target conflict. Keep any valid local draft, and do not add Apply here. | Explains why review may not lead to an available command. Proposal 5: empty_state · accept | unavailable-reason | Center the short fallback reason with the existing conditional Tools or Controller navigation action, preserving the task-specific title and exits. | Names the unavailable task while keeping the correction route direct. Checks/uncertainties: Check all five feed/flow choices and four speed choices, absent, zero, 97%, matching and repeated selection. Verify only local/session state changes; no set_override, navigation or automatic Apply on selection. | Review draft must remain limited to feed/speed with the exact override argument. Check whether flow has a usable route back to its original editor without adding unsupported actions. | Compare 3+2 and 2+2 round banks, bar equal type and height, micro summary clearance and 800 growth. Test touch boundaries, encoder/keyboard/joystick/two-button traversal, resize and focus after draft changes. | The selected appearance, actual flow journey and controller limits are unshown. segmented_control would implicitly highlight its first option with an empty key; radio_group could represent no selection but would need separate fit evidence.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — astra-screen-design.html #override-presets-3-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#override-presets-3-2). Historic evidence; reconcile actual current revision before acting.

Give the percentage choices the space: 75 · 51 × 28 → 166 × 64 px Choosing a percentage is the primary decision. On narrow portrait displays, use a vertical bank of five equal-height presets with larger numerals, followed immediately by the draft and centered Review action. This uses the otherwise empty middle while retaining scrolling and fixed exits. On landscape bars, make the preset bank as tall as the adjacent draft and Review group, with larger numerals and a centered inline Review action. On Universal Small, tighten horizontal spacing and use compact numerals to encourage five equal choices on one row instead of an oversized isolated 125. Increase their height at the expense of the oversized Review tile. On the shortest panels, reclaim draft padding for taller presets. Center unavailable messages without centering scroll containers. Preserve the balanced standard round layout. On Universal Large, give presets more height and center the state reading. Unpictured dimensions, conditional flow and speed choices, populated drafts, unavailable states, physical key hints and round-edge clearance require verification. Check valid preset limits and companion rail frames separately. Universal Large also needs a size-policy review because the requested threshold above 800 × 600 differs from the current 600 × 400 minimum.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../docs/research/screen-reviews/laser/override-presets.md). Historic evidence; reconcile actual current revision before acting.

# Override presets The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `c61079c13cb99621969ed95c7b1a5d07463ffe8b071bb71b28843c917fbb32b2` | [Reviewed frame](../marlin/override-presets.md) | Historical 144p browser replay JPEG SHA-256 `27704381bf919822cf4c5d1162c0840490e8e1a094607a9cfdaaf46265c5cdc3` for laser. The initial viewport is byte-identical to the frame documented in the [marlin override-presets review](../marlin/override-presets.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `8213d681e4f1cc83216489f4f4409dac585b7cd408372465b811f8868de24397` for laser. The initial viewport is byte-identical to the frame documented in the [marlin override-presets review](../marlin/override-presets.md). Interaction is tracked separately.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
