# Advanced settings — screen design history

**Source:** [advanced.yaml](advanced.yaml) · ID `marlin-advanced` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5f922da278e1aa186001b15252d13cb6c1dbe73918cc4ace221f6d1b63520250` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Marlin-style menu for deeper settings, leading to machine configuration, work coordinates and diagnostics.

- Root kind: `container`.
- Component/node kinds in current source: `button` (35), `container` (32), `navigate` (28), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Advanced settings`, `Tools and coordinates`, `Work system`, `Diagnostics`, `Back`, `Stop`, `Tools`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Configuration] Configuration > [Advanced settings] Advanced settings

Outgoing authored navigation targets (sample): `shared/machine-v1/machine-settings.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [configuration.md](configuration.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+546/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1124/−100).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+46/−143).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+31/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−9).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+19/−21).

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

Catalogue case 179. This is a compact three-route Marlin settings menu. At 800×480 all three large controls fit but Tools and coordinates uses a centered inline symbol while Work system and Diagnostics stack their symbols. The round 360 view reverses that inconsistency: the longest caption is small and centered under its icon, while the others are larger and leading-aligned. At 256×144 all three simple inline rows are complete. At 640×172 the first control loses the coordinates scope and says only Tools, although the lower Diagnostics strip spans the full body. A consistent layout is more useful than adopting an additional navigation component. Proposal 1: stack · accept | n6 Tools and coordinates, n7 Work system, n8 Diagnostics | Use a stretched column stack with equal-growth peers, common gaps and edge insets on 800/360. Compare centered inline units for all three at 800 against three stacked units that preserve the longest caption; on round use a common fitted text role and consistent centered units, wrapping the first caption when necessary. Preserve the successful 256 inline arrangement. At 640 put full Tools and coordinates in a full-width row followed by equal Work system and Diagnostics peers, or retain the original grid if full wording fits with required padding. Remove conflicting selective font/icon pins and apply page-wide measured fitting to the three task buttons; keep original shell exit sizes and positions. | Makes equivalent navigation targets visually consistent and restores the coordinates scope lost in the bar's Tools label, without introducing a further settings level or sacrificing direct access. Checks/uncertainties: Compare the two wide treatments using actual icon and glyph rectangles, the longest translated Tools and coordinates caption, physical-key gutters, mirrored layout and nearest native font. Retain a common safe peer size without shrinking touch targets. Check that the 29/42 selective pins do not survive unintentionally on only two tasks. | On 360 verify all three complete labels and vertical centering of the icon-caption unit within the usable chords. At 256×144 preserve the working list. At 640×172 compare the full-width first route plus two peers against the current Tools shortcut and ensure fixed rail positions. | Trace n6 to shared/machine-v1/machine-settings.yaml, n7 to motion/work-offset.yaml and n8 to diagnostics/overview.yaml; all are pushes, not setting changes. Check touch, arrows, rotary, joystick and two-button focus order, return from each route and one Back to Configuration. | Use a single continuous overflow viewport only for measured translation or size-boundary failure; verify no inaccessible final row or internal button scrollbar. | No translated, focused or alternate-theme views are supplied. The actual native font metrics and benefit of three stacked versus three inline controls remain comparison questions. The historical accordion, fieldset and menu_link patterns offer no demonstrated advantage for three direct links.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/advanced.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/advanced.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/advanced.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #advanced-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#advanced-0-4). Historic evidence; reconcile actual current revision before acting.

Give the narrow panel a usable exit strip: Stop · 80 × 28 → 80 × 48 px Advanced settings is a three-way navigation choice. On the 172 × 640 portrait panel, the first destination crowds its disclosure indicator while Back and Stop occupy a disproportionately thin strip. Stack the destination icons explicitly, use smaller labels for clearance, and give both exits 48 px of height. On square and large rectangular layouts, match the separation above the footer more closely to the spacing between destinations. On the 144 px-high panel, reclaim a few pixels from the generously sized destination rows for the title and exits. Preserve the round layout and landscape action rail. The unpictured 180–240 px-high variant retains its inline rows because stacking risks clipping. The portrait title lacks a symbol, which requires a structural change outside this patch. Verify disclosure clearance, physical key hints, the unpictured variant, and rail continuity across destinations in companion renders.

### Historical comparison or proposal — astra-screen-design.html #advanced-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#advanced-0-5). Historic evidence; reconcile actual current revision before acting.

Give the narrow panel a usable exit strip: Stop · 124 × 18 → 124 × 24 px Advanced settings is a three-way navigation choice. On the 172 × 640 portrait panel, the first destination crowds its disclosure indicator while Back and Stop occupy a disproportionately thin strip. Stack the destination icons explicitly, use smaller labels for clearance, and give both exits 48 px of height. On square and large rectangular layouts, match the separation above the footer more closely to the spacing between destinations. On the 144 px-high panel, reclaim a few pixels from the generously sized destination rows for the title and exits. Preserve the round layout and landscape action rail. The unpictured 180–240 px-high variant retains its inline rows because stacking risks clipping. The portrait title lacks a symbol, which requires a structural change outside this patch. Verify disclosure clearance, physical key hints, the unpictured variant, and rail continuity across destinations in companion renders.

### Historical comparison or proposal — astra-screen-design.html #advanced-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#advanced-0-0). Historic evidence; reconcile actual current revision before acting.

Give the narrow panel a usable exit strip: Layout changes · gap Advanced settings is a three-way navigation choice. On the 172 × 640 portrait panel, the first destination crowds its disclosure indicator while Back and Stop occupy a disproportionately thin strip. Stack the destination icons explicitly, use smaller labels for clearance, and give both exits 48 px of height. On square and large rectangular layouts, match the separation above the footer more closely to the spacing between destinations. On the 144 px-high panel, reclaim a few pixels from the generously sized destination rows for the title and exits. Preserve the round layout and landscape action rail. The unpictured 180–240 px-high variant retains its inline rows because stacking risks clipping. The portrait title lacks a symbol, which requires a structural change outside this patch. Verify disclosure clearance, physical key hints, the unpictured variant, and rail continuity across destinations in companion renders.

### Historical comparison or proposal — astra-screen-design.html #advanced-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#advanced-0-2). Historic evidence; reconcile actual current revision before acting.

Give the narrow panel a usable exit strip: Layout changes · gap Advanced settings is a three-way navigation choice. On the 172 × 640 portrait panel, the first destination crowds its disclosure indicator while Back and Stop occupy a disproportionately thin strip. Stack the destination icons explicitly, use smaller labels for clearance, and give both exits 48 px of height. On square and large rectangular layouts, match the separation above the footer more closely to the spacing between destinations. On the 144 px-high panel, reclaim a few pixels from the generously sized destination rows for the title and exits. Preserve the round layout and landscape action rail. The unpictured 180–240 px-high variant retains its inline rows because stacking risks clipping. The portrait title lacks a symbol, which requires a structural change outside this patch. Verify disclosure clearance, physical key hints, the unpictured variant, and rail continuity across destinations in companion renders.

### Historical comparison or proposal — screen-layout-trials.html #saved42
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved42). Historic evidence; reconcile actual current revision before acting.

Advanced settings: Three short choices left most of each target empty on one side. Center the icon over its label.

### Existing Markdown review (recorded at earlier revision) — advanced.md
Source: [advanced.md](../../../docs/research/screen-reviews/marlin/advanced.md). Historic evidence; reconcile actual current revision before acting.

# Advanced Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Round browser initial frame at 360×360 (JPEG `73506e06d032141bda7b208b48d85dd8c52dfa9af64b26f629e8722796b6c02f`). The title is shortened to Advanced…. Machine parameters, Work coordinates and Diagnostics fit above the footer. This capture predates the shared title and scroll-indicator repairs. ### Historical compact initial viewport Browser replay JPEG SHA-256 `fe9a86fdf79eb8215f59a15552ea097b9169aa7c5888526e4720a2fb5536b668` for marlin. Machine parameters, Work coordinates and Diagnostics fit above the fixed footer. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4c298faae33d8a647ea9a90127e25c6e161cde0b46ab11b7ea4a9bec16b9b1cb` for marlin. Machine parameters, Work coordinates and Diagnostics fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S14 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 5f922da278e1aa186001b15252d13cb6c1dbe73918cc4ace221f6d1b63520250. R14-S14-F4: Advanced settings fits Tools, Work system and Diagnostics.; R14-S14-F6: Back highlights Diagnostics.. See docs/research/shift-notes.html#ref-R14-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S19 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 5f922da278e1aa186001b15252d13cb6c1dbe73918cc4ace221f6d1b63520250. R14-S19-F4: Advanced settings exposes Diagnostics.; R14-S19-F6: Back restores Diagnostics.. See docs/research/shift-notes.html#ref-R14-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S11 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 5f922da278e1aa186001b15252d13cb6c1dbe73918cc4ace221f6d1b63520250. R15-S11-F4: Advanced settings shows Diagnostics.. See docs/research/shift-notes.html#ref-R15-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S24 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 5f922da278e1aa186001b15252d13cb6c1dbe73918cc4ace221f6d1b63520250. R15-S24-F4: Advanced settings displays Diagnostics.; R15-S24-F8: Back highlights Diagnostics.. See docs/research/shift-notes.html#ref-R15-S24, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S9 actual operator navigation
Synthetic read-only browser preview printer, panel-landscape; staged YAML SHA-256 5f922da278e1aa186001b15252d13cb6c1dbe73918cc4ace221f6d1b63520250. R25-S9-F4: Advanced settings displays Tools and coordinates, Work system, Diagnostics.; R25-S9-F7: Back restores Diagnostics.. See docs/research/shift-notes.html#ref-R25-S9, exact trace and actual capture. No production change or physical qualification.
