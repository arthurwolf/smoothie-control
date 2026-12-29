# Info — screen design history

**Source:** [info.yaml](info.yaml) · ID `prusa-info` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `337859139f6a507d4ada0148711b0ee8a4dc1a2df142f069f740ec668f026317` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Prusa-style information menu leading to sensor readings and the machine profile.

- Root kind: `container`.
- Component/node kinds in current source: `button` (28), `container` (28), `navigate` (21), `back` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Info`, `Sensor info`, `Machine profile`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Info] Info

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+546/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+943/−150).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+40/−119).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+21/−14).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+17/−10).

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

Catalogue case 263. The Info chooser already works particularly well at 800×480: two large distinct centered tiles with a diagnostic symbol and magnifying glass. On the 360 circle the vertically stacked targets remain well centered. At 256×144 two full inline rows use the height efficiently. At 640×172 the left-aligned groups occupy only a small part of each full-width strip, leaving room to compare a two-tile layout. Both choices navigate; neither requests an observation or changes a configuration. Proposal 1: stack · accept | Machine profile | Use a stretched row of two equal flexible peers on the 640×172 bar when measured captions fit, keeping the existing 800 row, 360 column and compact 256 inline column. Center each icon/caption group as one unit on tall targets, retain full labels, and refit peers together. Align the n7 caption and symbol with the verified discovery destination and the Settings entry to the same target; do not rename by filename alone. | Uses the bar's horizontal room for balanced targets and makes the profile-versus-detection distinction clearer without creating a new page. Checks/uncertainties: Compare the 640×172 equal-grow, zero-basis pair with the current two rows between fixed rails. Measure the longest translated Machine profile caption, icon gap, physical key gutters, normal borders and touch separation; retain the column if the pair is less readable. | Keep the 800 side-by-side treatment and 360 central column. Check the upper and lower circle chords, 256 inline labels and the variants with pinned 16/32 sizing. Refit both entries together without shrinking the hit rectangles. | Trace n6 to shared/machine-v1/diagnostics/overview.yaml and n7 to shared/machine-v1/connection/discovery.yaml. Compare the arrival titles and symbols with the Settings links Diagnostics and Detect machine before deciding whether Sensor info or Machine profile is misleading. | Verify touch, arrows, wheel, encoder, joystick and two-button navigation and Back restoration to the originating tile, including direct entry, resize, light/dark and mirrored layout. Stop remains a push, not a command. | The destination renderings and physical target behavior are absent. There is no evidence that the profile page is read-only or that discovery runs automatically. The current two links do not justify an accordion, tabs, drawer, carousel, machine status widget or configuration editor.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/info.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/info.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-random-check.html #s17
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s17). Historic evidence; reconcile actual current revision before acting.

Info: Identical · 0 pixels changed (0.00%) The same two tall buttons fill the available space.

### Historical comparison or proposal — astra-screen-design.html #info-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#info-0-2). Historic evidence; reconcile actual current revision before acting.

Two destinations, one glance: Sensor info · 778 × 164 → 385 × 346 px Place Sensor info and Machine profile side by side on larger displays, matching the footer columns and reducing the distance between choices on wide screens. The shared large layout also covers portrait displays, where the tradeoff is taller tiles. Center stacked icons and labels on the round display to use its generous tile height and keep content away from the curved edges. Retain the existing square, narrow, short and rail layouts, including the unpictured short rectangular variant. The generic Info title and potentially ambiguous arrow hints need separate wording and physical-key review. Unpictured sizes and focus behavior remain unverified.

### Historical comparison or proposal — astra-screen-design.html #info-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#info-0-3). Historic evidence; reconcile actual current revision before acting.

Two destinations, one glance: Layout changes · icon stack, text align Place Sensor info and Machine profile side by side on larger displays, matching the footer columns and reducing the distance between choices on wide screens. The shared large layout also covers portrait displays, where the tradeoff is taller tiles. Center stacked icons and labels on the round display to use its generous tile height and keep content away from the curved edges. Retain the existing square, narrow, short and rail layouts, including the unpictured short rectangular variant. The generic Info title and potentially ambiguous arrow hints need separate wording and physical-key review. Unpictured sizes and focus behavior remain unverified.

### Existing Markdown review (recorded at earlier revision) — info.md
Source: [info.md](../../../docs/research/screen-reviews/prusa/info.md). Historic evidence; reconcile actual current revision before acting.

# Info Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0fd951a043496e0630584a2e66cd956c160788263f619e26c37e05b47fb3b770`). All three links fit. The focus hint clears Sensor info and Version / provenance fits on one line. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `be852043dff4a53d08224897f8ee0543b2c60d57a7ac7d6479e540455de40ff4` for prusa. Sensor info, Machine profile and Version / provenance fit. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `8812118e2672e82999beffebda73444c6112c78985897f03fc4ba78720acf9db` for prusa. Sensor info, Machine profile and Version / provenance fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S15 actual operator navigation
Read-only synthetic printer, esp-round; staged YAML SHA-256 337859139f6a507d4ada0148711b0ee8a4dc1a2df142f069f740ec668f026317. R14-S15-F2: Info offers two clearly distinct large destinations.; R14-S15-F4: Back highlights Sensor info.. See docs/research/shift-notes.html#ref-R14-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S12 actual operator navigation
Read-only synthetic printer, esp-square; staged YAML SHA-256 337859139f6a507d4ada0148711b0ee8a4dc1a2df142f069f740ec668f026317. R15-S12-F2: Info distinguishes Sensor info and Machine profile.. See docs/research/shift-notes.html#ref-R15-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S25 actual operator navigation
Read-only synthetic printer, esp-square; staged YAML SHA-256 337859139f6a507d4ada0148711b0ee8a4dc1a2df142f069f740ec668f026317. R15-S25-F2: Info shows Sensor info and Machine profile.; R15-S25-F6: Back highlights Sensor info.. See docs/research/shift-notes.html#ref-R15-S25, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S8 actual operator navigation
Synthetic read-only browser preview printer, esp-square; staged YAML SHA-256 337859139f6a507d4ada0148711b0ee8a4dc1a2df142f069f740ec668f026317. R25-S8-F2: Info shows Sensor info and Machine profile; Stop clipped.; R25-S8-F5: Back restores Sensor info.. See docs/research/shift-notes.html#ref-R25-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S15 actual operator navigation
Synthetic read-only browser preview printer, 1080p; staged YAML SHA-256 337859139f6a507d4ada0148711b0ee8a4dc1a2df142f069f740ec668f026317. R25-S15-F2: Info has two huge cards, Machine profile visible.; R25-S15-F5: Back restores Machine profile.. See docs/research/shift-notes.html#ref-R25-S15, exact trace and actual capture. No production change or physical qualification.
