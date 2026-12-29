# Override presets — screen design history

**Source:** [override-presets.yaml](override-presets.yaml) · ID `machine-v1-overrides-without-extruder-override-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b381681ac312354bd2bb603e32ab07556ade4cc5e0d2bb3958a3e928d0918b2f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap preset percentages for one override (chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (284), `set_state` (112), `container` (80), `text` (46), `navigate` (45), `icon` (39), `back` (15).
- Current visible labels from authored roots (sample, not a render): `Override presets`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `50%`, `50 %`, `50 %, current`, `75%`, `75 %`, `75 %, current`, `100%`, `100 %`, `100 %, current`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed presets") : (parameters.override == "flow") ? ("Flow presets") : ("Laser presets")`.
- Current variant roots: 14 selector records, including: `{"priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"shape": "rect", "min_width": 320, "min_height": 160, "max_height": 240, "priority": 24, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"shape": "rect", "min_width": 540, "min_height": 160, "max_height": 220, "priority": 25, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "priority": 1}`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))) ?? false)"}`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))) ?? false)"}`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_height": 160, "max_height": 319}`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job > [Presets] Override presets
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Presets] Override presets

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `shared/machine-v1/overrides/without-extruder/override-adjust.yaml`.

Direct incoming source references (2, not a reachability claim): [tune.md](../../common/tune.md), [override-adjust.md](override-adjust.md).

Shared body for 3 explicit aliases: [cnc/override-presets.yaml](../../../../interface-sets/cnc/override-presets.md), [lathe/override-presets.yaml](../../../../interface-sets/lathe/override-presets.md), [plotter/override-presets.yaml](../../../../interface-sets/plotter/override-presets.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+6073/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+224/−189).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+54/−11).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+5284/−6130).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 90. All pictured Feed presets choices stage a session value only. At 800×480 the five peers are clear but the whole group ends well above the footer. At 360 the 125% button alone fills a row and seems more important. At 256×144 all five fit in shallow cells; 640×172 uses a useful side-by-side draft/review arrangement but inconsistent font sizes. Review draft is not Apply. The historical segmented picker would highlight the first item for an empty key, incorrectly suggesting 50% on arrival. Proposal 1: button_group · revise | n9–n36 preset pairs | Trial a selectable, nonloading button_group for the wide feed branch with literal string keys, bind to a separate screen key, and bindings.value mapped from the matching numeric session draft or an unmatched empty string. On events.select allowlist the key and write the corresponding numeric session value only when it differs. Keep a visible Draft · not sent readout as a non-color selection cue. Do not expose unsupported flow/speed branches or change feed-only review. Keep individual buttons if group styling, accessibility or fit fails. | button_group's selectable highlight is a 0.3-opacity tint without a selected border; its label is accessible only, not drawn. An empty controlled value is suitable, but a select event always writes a screen key even for a previously selected item. Existing selected alternatives have empty actions. Proposal 2: key_value · accept | n38/n39 Draft percentage | Use a foreground value pair labeled “Draft · not sent”, bound to the selected session percentage or “Choose a preset”. Use stacked layout on round and micro when required. Keep Review draft separate and preserve the parameterized feed push; do not promote the currently false flow/speed review branch. | Makes the distinction from immediate override presets explicit and preserves a nonpreset draft arriving from the exact editor. Proposal 3: stack · accept | n9–n18 round preset actions; n40 Review draft | At 360 round use a centered 3+2 arrangement of equal-width peers with larger usable heights, keeping the second pair centered rather than stretching 125% across the grid. For any retained individual buttons maintain matching geometry for selected and unselected alternatives. At 800×480 center the combined choice, readout and review block in remaining space; on the bar increase peer height and fit text uniformly. | Removes accidental emphasis and improves hit areas without reducing the visibility of Review draft. Checks/uncertainties: Compare no draft, explicit 0, 50, 75, 97, 100, 110 and 125, including returning from exact entry. No choice should appear selected for an unmatched draft. Test repeated activation and ensure no machine request or unrelated session write. | Check all supplied CNC, lathe and plotter parameter cases against profile availability and existing interface limit. Do not enable n41 or infer a laser operation from the speed argument. | Measure medium/large joined controls against individual gaps on the bar, 360 centered equal-width second pair, micro focus gutters and longest captions. Verify touch, keyboard, encoder, joystick and two-button selection. | Review draft pushes override-adjust with the unchanged override argument; check repeated Presets/Review detours, Back history, valid draft retention, resizing and recovery. | Only unselected feed is pictured. There is no evidence yet of joined-control contrast, duplicate focus restoration under the existing selected/unselected swaps, or supported non-feed behavior.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-presets.yaml: 2.41-inch cnc/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-presets.yaml: 2.41-inch lathe/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-presets.yaml: 2.41-inch plotter/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-presets.yaml: 1.85-inch round cnc/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-presets.yaml: 1.85-inch round lathe/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-presets.yaml: 1.85-inch round plotter/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-presets.yaml: 3.49-inch bar, portrait cnc/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-presets.yaml: 3.49-inch bar, portrait lathe/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-presets.yaml: 3.49-inch bar, portrait plotter/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-presets.yaml: 5-inch cnc/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-presets.yaml: 5-inch lathe/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-presets.yaml: 5-inch plotter/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — panel-random-check.html #s2
Source: [panel-random-check.html](../../../../../docs/panel-random-check.html#s2). Historic evidence; reconcile actual current revision before acting.

Feed presets: Identical · 0 pixels changed (0.00%) The five presets, draft and review action occupy exactly the same space.

### Historical comparison or proposal — panel-random-check.html #s2
Source: [panel-random-check.html](../../../../../docs/panel-random-check.html#s2). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-presets.yaml: Feed presets: Identical · 0 pixels changed (0.00%) The five presets, draft and review action occupy exactly the same space.

### Historical comparison or proposal — astra-screen-design.html #override-presets-2-1
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#override-presets-2-1). Historic evidence; reconcile actual current revision before acting.

Give the percentage choices the space: 75 · 51 × 28 → 166 × 64 px Choosing a percentage is the primary decision. On narrow portrait displays, use a vertical bank of five equal-height presets with larger numerals, followed immediately by the draft and centered Review action. This uses the otherwise empty middle while retaining scrolling and fixed exits. On landscape bars, make the preset bank as tall as the adjacent draft and Review group, with larger numerals and a centered inline Review action. On Universal Small, tighten horizontal spacing and use compact numerals to encourage five equal choices on one row instead of an oversized isolated 125. Increase their height at the expense of the oversized Review tile. On the shortest panels, reclaim draft padding for taller presets. Center unavailable messages without centering scroll containers. Preserve the balanced standard round layout. On Universal Large, give presets more height and center the state reading. Unpictured dimensions, conditional flow and speed choices, populated drafts, unavailable states, physical key hints and round-edge clearance require verification. Check valid preset limits and companion rail frames separately. Universal Large also needs a size-policy review because the requested threshold above 800 × 600 differs from the current 600 × 400 minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved27
Source: [screen-layout-trials.html](../../../../../docs/research/screen-layout-trials.html#saved27). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-presets.yaml: Feed presets: The percentages and draft label were small compared with the blank area. Enlarge the numbers and center the review link.

### Historical comparison or proposal — screen-layout-trials.html #saved27
Source: [screen-layout-trials.html](../../../../../docs/research/screen-layout-trials.html#saved27). Historic evidence; reconcile actual current revision before acting.

Feed presets: The percentages and draft label were small compared with the blank area. Enlarge the numbers and center the review link.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../../../docs/research/screen-reviews/cnc/override-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-presets.yaml: # CNC Override Presets Reviewed the historical initial browser previews in the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [capture matrix](browser-capture-matrix.md). The compact five-button strip wraps digits onto separate lines, making the requested values harder to read. Round wraps percent signs under the numbers and puts the final preset on another row. The review action and requested readout are present. No override was issued. See the [shared findings](../shared-causes.md). Current renders, alternate themes, editors, and physical behavior remain open where applicable. The [shared numeric preset repair](../host/numeric-preset-fit.md) records the current implementation and verification evidence.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../../../docs/research/screen-reviews/lathe/override-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-presets.yaml: # Override presets The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `a55983bfc07303953af4c96f88c4df022ac39dba972de179de9b9ed03587dd04` | [Reviewed frame](../universal-large/override-presets.md) | Historical 144p browser replay JPEG SHA-256 `27704381bf919822cf4c5d1162c0840490e8e1a094607a9cfdaaf46265c5cdc3` for lathe. The initial viewport is byte-identical to the frame documented in the [marlin override-presets review](../marlin/override-presets.md). Interaction is tracked separately. Historical desktop Lathe browser replay JPEG SHA-256 `6fe6ef160d4e752e0bdbcde00a9d0460c222d92250f8412d15f068413b51b249`. The historical percent presets wrap even at this width. See the shared numeric preset repair.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../../../docs/research/screen-reviews/plotter/override-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-presets.yaml: # Feed % presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c61079c13cb99621969ed95c7b1a5d07463ffe8b071bb71b28843c917fbb32b2`). The historical five-button row breaks every percent sign onto another line and the first hint competes with its text. Review and apply is a separate destination. Recheck the [shared numeric preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-presets.md#browser-initial-256144-compact). SHA-256 `27704381bf919822cf4c5d1162c0840490e8e1a094607a9cfdaaf46265c5cdc3`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-presets.md#browser-initial-1280720-desktop). SHA-256 `8213d681e4f1cc83216489f4f4409dac585b7cd408372465b811f8868de24397`. Alternate states and interaction require separate evidence.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
