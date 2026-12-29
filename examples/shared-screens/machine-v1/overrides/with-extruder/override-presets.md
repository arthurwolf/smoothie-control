# Override presets — screen design history

**Source:** [override-presets.yaml](override-presets.yaml) · ID `machine-v1-overrides-with-extruder-override-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f386150e76a02a230d7d6d5549a82ee9ecd31c4ed34a4677d9d195999c84544d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap preset percentages for one override (chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (284), `set_state` (112), `container` (80), `text` (46), `navigate` (45), `icon` (39), `back` (15).
- Current visible labels from authored roots (sample, not a render): `Override presets`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `50%`, `50 %`, `50 %, current`, `75%`, `75 %`, `75 %, current`, `100%`, `100 %`, `100 %, current`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed presets") : (parameters.override == "flow") ? ("Flow presets") : ("Laser presets")`.
- Current variant roots: 14 selector records, including: `{"priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"shape": "rect", "min_width": 320, "min_height": 160, "max_height": 240, "priority": 24, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.ove`; `{"shape": "rect", "min_width": 540, "min_height": 160, "max_height": 220, "priority": 25, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.ove`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "priority": 1}`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_height": `.

Authored navigation examples:
- Marlin: Info screen > [Tune] Tune job > [Presets] Override presets
- Marlin: Info screen > [Tune] Tune job > [Adjust flow %] Override adjustment > [Presets] Override presets

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `shared/machine-v1/overrides/with-extruder/override-adjust.yaml`.

Direct incoming source references (2, not a reachability claim): [tune-alt.md](../../common/tune-alt.md), [override-adjust.md](override-adjust.md).

Shared body for 4 explicit aliases: [marlin/override-presets.yaml](../../../../interface-sets/marlin/override-presets.md), [printer/override-presets.yaml](../../../../interface-sets/printer/override-presets.md), [prusa/override-presets.yaml](../../../../interface-sets/prusa/override-presets.md), [smoothie-glcd/override-presets.yaml](../../../../interface-sets/smoothie-glcd/override-presets.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+6096/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+224/−189).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+54/−11).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+5308/−6151).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b7/examples/interface-sets/printer/override-presets.yaml -> shared/machine-v1/overrides/with-extruder/override-presets.yaml [{'max_width': 319, 'when': '(parameters.override == "feed") || ((machine.interface_profile.extruder == true) && (parameters.override == "flow")) || ((false) && (parameters.override == "speed"))'}, {'max_height': 159, 'when': '(parameters.override == "feed") || ((machine.interface_profile.extruder == true) && (parameters.override == "flow")) || ((f
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b8a/examples/interface-sets/printer/override-presets.yaml -> shared/machine-v1/overrides/with-extruder/override-presets.yaml [{'max_width': 319, 'when': '(parameter

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 199. This is a session-only preset picker. The initial 800×480 view has five equal choices and a disproportionately large Review draft below Choose a preset. The 360 layout gives 125% an entire row after four compressed siblings. The 256×144 choices are shallow and 640×172 places a small row beside a separate draft block. Swapping active and inert duplicate buttons can destabilize focus, but replacing them must preserve the genuinely unselected state and numeric session values. Proposal 1: button_group · revise | n9–n36 preset pairs | Use separate selectable groups per eligible target with distinct screen bind keys and literal items. Bind value to the corresponding preset key only for an exact numeric match in that group's items, otherwise explicitly ''. In events.select map the local key through guarded literal numeric set_state actions to the relevant session.operator_*_percent, skipping an equal current value. Use coordinated 3+2 round groups, retaining equal cell widths and a textual Draft result. Do not expose speed where the interface forbids it. | button_group can represent no selection, but stores string keys and emits select even on reselection. Its highlight alone is a low-opacity tint. A second round group needs an explicitly controlled nonmatching value or it can retain its own previous highlight. Proposal 2: key_value · accept | n38 / n39 | Bind Draft to the existing target-specific formatted value or Choose a preset. Use inline on 256×144, stacked beside Review on the bar and a strong foreground value on larger panels. Preserve the original unset semantics and do not initialize on entry. | Makes the value and its draft status unmistakable while recovering height. Proposal 3: stack · accept | n40 / n41 | Group the draft pair and Review with a small gap, center the short block when it fits and enlarge shallow choice rows before enlarging Review. Keep the existing feed and extruder-flow navigation guards and override argument. For no draft, label the existing editor route Edit percentage rather than implying a draft exists. | Clarifies the next action without hiding the existing exact-entry path or manufacturing an Apply operation. Checks/uncertainties: Start with null, -1, zero, 100, 103 and every preset; confirm no first-choice highlighting or session initialization until a choice. Verify a selection in either round group clears the other highlight. | Check five feed/flow choices versus four speed choices, extruder filtering, profile loading/error and the existing capability notice without converting a local choice to a command. | Exercise Enter, encoder, two-button traversal, touch and joystick focus; ensure the same logical option survives feedback, editor return and resizing. Measure 32/44/56 px group minima against actual panel space. | Review draft or Edit percentage must push override-adjust.yaml with the matching override, not Apply. Check Back from both Tune and adjustment entry histories and absence of unintended requests. | Actual expansion inside each size root, focus retention across group replacement and numeric-string conversion behavior need renderer confirmation. segmented_control's empty value selects its first item, so it is unsuitable despite historical preset proposals.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-presets.yaml: 2.41-inch marlin/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-presets.yaml: 2.41-inch printer/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-presets.yaml: 2.41-inch prusa/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-presets.yaml: 2.41-inch smoothie-glcd/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-presets.yaml: 1.85-inch round marlin/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-presets.yaml: 1.85-inch round printer/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-presets.yaml: 1.85-inch round prusa/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-presets.yaml: 1.85-inch round smoothie-glcd/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-presets.yaml: 3.49-inch bar, portrait marlin/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-presets.yaml: 3.49-inch bar, portrait printer/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-presets.yaml: 3.49-inch bar, portrait prusa/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-presets.yaml: 3.49-inch bar, portrait smoothie-glcd/override-presets.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-presets.yaml: 5-inch marlin/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-presets.yaml: 5-inch printer/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-presets.yaml: 5-inch prusa/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-presets.yaml: 5-inch smoothie-glcd/override-presets.yaml 7 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #override-presets-1-1
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#override-presets-1-1). Historic evidence; reconcile actual current revision before acting.

Give the percentage choices the space: 75 · 51 × 28 → 166 × 64 px Choosing a percentage is the primary decision. On narrow portrait displays, use a vertical bank of five equal-height presets with larger numerals, followed immediately by the draft and centered Review action. This uses the otherwise empty middle while retaining scrolling and fixed exits. On landscape bars, make the preset bank as tall as the adjacent draft and Review group, with larger numerals and a centered inline Review action. On Universal Small, tighten horizontal spacing and use compact numerals to encourage five equal choices on one row instead of an oversized isolated 125. Increase their height at the expense of the oversized Review tile. On the shortest panels, reclaim draft padding for taller presets. Center unavailable messages without centering scroll containers. Preserve the balanced standard round layout. On Universal Large, give presets more height and center the state reading. Unpictured dimensions, conditional flow and speed choices, populated drafts, unavailable states, physical key hints and round-edge clearance require verification. Check valid preset limits and companion rail frames separately. Universal Large also needs a size-policy review because the requested threshold above 800 × 600 differs from the current 600 × 400 minimum.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../../../docs/research/screen-reviews/marlin/override-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-presets.yaml: # Feed % presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c61079c13cb99621969ed95c7b1a5d07463ffe8b071bb71b28843c917fbb32b2`). The historical five-button row breaks every percent sign onto another line and the first hint competes with its text. Review and apply is a separate destination. Recheck the [shared numeric preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-presets.md#browser-initial-256144-compact). SHA-256 `27704381bf919822cf4c5d1162c0840490e8e1a094607a9cfdaaf46265c5cdc3`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-presets.md#browser-initial-1280720-desktop). SHA-256 `8213d681e4f1cc83216489f4f4409dac585b7cd408372465b811f8868de24397`. Alternate states and interaction require separate evidence.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../../../docs/research/screen-reviews/printer/override-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-presets.yaml: # Override presets Source is `examples/interface-sets/printer/override-presets.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `4effb532bf26d99c16cf6b508125a22aaad9356ec890f66ee53c509eeea95a36`). The historical hint overlaps 50 and the three-digit captions break across lines. See the [shared preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `1ef6d2cd05560aee1992697cd616b7c0e1dc4d1042251882db248617525dd9a6`. All five presets, Review and apply and the missing requested value fit. Historical desktop Printer browser replay JPEG SHA-256 `081194e83208363488b78a8c36e41554e401eeca880423cd03602fd607a5a3f8`. Historical three-digit percentages wrap across lines even at desktop width. See the shared numeric preset repair.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../../../docs/research/screen-reviews/prusa/override-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-presets.yaml: # Feed % presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c61079c13cb99621969ed95c7b1a5d07463ffe8b071bb71b28843c917fbb32b2`). The historical five-button row breaks every percent sign onto another line and the first hint competes with its text. Review and apply is a separate destination. Recheck the [shared numeric preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-presets.md#browser-initial-256144-compact). SHA-256 `27704381bf919822cf4c5d1162c0840490e8e1a094607a9cfdaaf46265c5cdc3`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-presets.md#browser-initial-1280720-desktop). SHA-256 `8213d681e4f1cc83216489f4f4409dac585b7cd408372465b811f8868de24397`. Alternate states and interaction require separate evidence.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../../../docs/research/screen-reviews/smoothie-glcd/override-presets.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-presets.yaml: # Feed % presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c61079c13cb99621969ed95c7b1a5d07463ffe8b071bb71b28843c917fbb32b2`). The historical five-button row breaks every percent sign onto another line and the first hint competes with its text. Review and apply is a separate destination. Recheck the [shared numeric preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 256×144 compact The historical Feed preset buttons split their numbers onto two lines, clipping the second line at the bottom of the row. The first preset also receives a hint over its number. Review and apply and the fixed footer fit. See [the shared numeric preset repair](../host/numeric-preset-fit.md). No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `27704381bf919822cf4c5d1162c0840490e8e1a094607a9cfdaaf46265c5cdc3`. ## Browser initial 1280×720 desktop Desktop width still leaves the percent sign on a second line inside each narrow historical button. The hint covers part of the first choice. See [the shared numeric preset repair](../host/numeric-preset-fit.md). No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `8213d681e4f1cc83216489f4f4409dac585b7cd408372465b811f8868de24397`.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
