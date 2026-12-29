# Configuration — screen design history

**Source:** [configuration.yaml](configuration.yaml) · ID `marlin-configuration` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d611814e8c178b85bffd78e6158e866fcdf0cd9b3abc5d60965c0779826f6fa6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Marlin-style configuration menu leading to advanced settings, machine detection, interface preferences and extra controls.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (38), `navigate` (35), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Configuration`, `Advanced settings`, `Machine detection`, `UI preferences`, `More controls`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Configuration] Configuration

Outgoing authored navigation targets (sample): `advanced.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/extensions.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [main.md](main.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+606/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1417/−213).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+53/−168).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+146/−106).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−8).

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

Catalogue case 181. The existing four-choice Configuration layout is already an effective regression control. At 800×480 the large two-by-two grid has complete centered icon-caption units and a good title gap. At 360 four inline rows fit cleanly within the circle. At 256×144 the stacked compact grid keeps all four labels, and 640×172 uses two inline rows without moving the rail. The visible weakness is that Advanced settings and UI preferences share the same sliders icon even though they lead to different tasks. Replacing working geometry solely for component adoption would add risk without a demonstrated gain. Proposal 1: panel · revise | n6–n9 | Retain the existing variant-specific button geometry and shell. Give n8 a distinct packaged preferences/display symbol matched to the actual destination, preserving n6's adjustments, n7's search and n9's extensions icon. Refit the four peers together only where the changed symbol requires it. Use a themed edge only where an actual theme comparison shows insufficient surface distinction. | The duplicate icon deserves correction, but panel adds a padded outer and growing inner container and defaults to overflow clip. The present grid and circular list do not show a spacing or overflow problem. Adding padding or borders everywhere could reduce the already tight 144p fit. Checks/uncertainties: Compare the new icon at 256×144, both edge rows of the 360 circle, 640×172 and 800×480, including focus hints, both themes and long translations. Preserve all four complete destinations and the original exit sizes. | Verify ordered n6–n9 pushes to advanced.yaml, shared connection/discovery.yaml, preferences.yaml and extensions.yaml. Check the full destination symbol and title at arrival; no detection query or settings change should be fired by the launcher itself. | Exercise touch edges, encoder, two-button, joystick and keyboard traversal and Back to the same grid focus. Check that a variable-width host crossing a layout boundary retains its current task and fixed Stop route. | The exact admitted alternative icon and destination rendering are not supplied. Heading semantics in the expanded runtime accessibility tree cannot be inferred from a screenshot.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/configuration.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/configuration.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/configuration.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-random-check.html #s21
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s21). Historic evidence; reconcile actual current revision before acting.

Configuration: Layout · 25,633 pixels changed (11.13%) Four full-width rows become a two-by-two grid. Each target is taller and narrower, with its icon above its label. All four were already visible.

### Historical comparison or proposal — astra-screen-design.html #configuration-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#configuration-0-5). Historic evidence; reconcile actual current revision before acting.

Four destinations, one balanced grid: Layout changes · gap, height, icon stack, text align Center stacked icons and labels on the large configuration tiles so each destination is identifiable at a glance. Apply the same treatment to the tall, narrow portrait buttons, where ample height can relieve horizontal crowding. On the 256 × 144 display, stacking frees label width and separates the Advanced settings hint from its text. Give the tiny header and footer slightly more breathing room. Keep the square grid, round list, short landscape rail and unpictured compact rectangular variant unchanged. The portrait title lacks a symbol and needs a source-level fix. Verify hint clearance and label fit after rendering, especially on the smallest display. The largest and unpictured sizes remain visually unverified.

### Historical comparison or proposal — astra-screen-design.html #configuration-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#configuration-0-2). Historic evidence; reconcile actual current revision before acting.

Four destinations, one balanced grid: Layout changes · gap, icon stack, text align Center stacked icons and labels on the large configuration tiles so each destination is identifiable at a glance. Apply the same treatment to the tall, narrow portrait buttons, where ample height can relieve horizontal crowding. On the 256 × 144 display, stacking frees label width and separates the Advanced settings hint from its text. Give the tiny header and footer slightly more breathing room. Keep the square grid, round list, short landscape rail and unpictured compact rectangular variant unchanged. The portrait title lacks a symbol and needs a source-level fix. Verify hint clearance and label fit after rendering, especially on the smallest display. The largest and unpictured sizes remain visually unverified.

### Historical comparison or proposal — astra-screen-design.html #configuration-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#configuration-0-4). Historic evidence; reconcile actual current revision before acting.

Four destinations, one balanced grid: Layout changes · icon stack, text align Center stacked icons and labels on the large configuration tiles so each destination is identifiable at a glance. Apply the same treatment to the tall, narrow portrait buttons, where ample height can relieve horizontal crowding. On the 256 × 144 display, stacking frees label width and separates the Advanced settings hint from its text. Give the tiny header and footer slightly more breathing room. Keep the square grid, round list, short landscape rail and unpictured compact rectangular variant unchanged. The portrait title lacks a symbol and needs a source-level fix. Verify hint clearance and label fit after rendering, especially on the smallest display. The largest and unpictured sizes remain visually unverified.

### Existing Markdown review (recorded at earlier revision) — configuration.md
Source: [configuration.md](../../../docs/research/screen-reviews/marlin/configuration.md). Historic evidence; reconcile actual current revision before acting.

# Marlin Configuration The shared More controls navigation caption and its accessible name fit at 256×144, 360×360 round and 1280×720. The disconnected browser replay focused the link and checked the same button bounds before and after. The canonical route still targets `extensions.yaml` and passed all five pack modes. See the [shared menu caption comparison](../prusa/home.md) for the round image hashes and canonical source trace. Other controls and states on this menu are open. Round browser initial frame at 360×360 (JPEG `f21d1ab31341f3cad091047a7453051622feb76eb4f157f4ff203939c1289073`). The title is shortened to Configurati…. Advanced settings, Machine detection and UI preferences fit above the footer. This capture predates the shared title and scroll-indicator repairs. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c02999f7a2df74d424fff961bdf41c2cd0bb11d676942b4855cc65338f756605` for marlin. All four configuration destinations fit. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `bf25f360384eedadaaf0471533255aa93e50a48cc68d2c1216b4498ff1649efd` for marlin. Four configuration destinations and the footer fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S14 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 d611814e8c178b85bffd78e6158e866fcdf0cd9b3abc5d60965c0779826f6fa6. R14-S14-F3: Configuration fits four destinations.; R14-S14-F7: Back highlights Advanced settings.. See docs/research/shift-notes.html#ref-R14-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S17 actual operator navigation
Read-only synthetic printer, pi-touch; staged YAML SHA-256 d611814e8c178b85bffd78e6158e866fcdf0cd9b3abc5d60965c0779826f6fa6. R14-S17-F3: Configuration displays Advanced, detection, UI preferences and More controls.; R14-S17-F5: Back highlights UI preferences.. See docs/research/shift-notes.html#ref-R14-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S19 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 d611814e8c178b85bffd78e6158e866fcdf0cd9b3abc5d60965c0779826f6fa6. R14-S19-F3: Configuration shows four options.; R14-S19-F7: Back restores Advanced settings.. See docs/research/shift-notes.html#ref-R14-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S20 actual operator navigation
Read-only synthetic printer, pi-touch; staged YAML SHA-256 d611814e8c178b85bffd78e6158e866fcdf0cd9b3abc5d60965c0779826f6fa6. R14-S20-F3: Configuration contains UI preferences.; R14-S20-F5: Back highlights UI preferences.. See docs/research/shift-notes.html#ref-R14-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S11 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 d611814e8c178b85bffd78e6158e866fcdf0cd9b3abc5d60965c0779826f6fa6. R15-S11-F3: Configuration offers Advanced settings.. See docs/research/shift-notes.html#ref-R15-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S24 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 d611814e8c178b85bffd78e6158e866fcdf0cd9b3abc5d60965c0779826f6fa6. R15-S24-F3: Configuration shows Advanced settings.; R15-S24-F9: Back highlights Advanced settings.. See docs/research/shift-notes.html#ref-R15-S24, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S9 actual operator navigation
Synthetic read-only browser preview printer, panel-landscape; staged YAML SHA-256 d611814e8c178b85bffd78e6158e866fcdf0cd9b3abc5d60965c0779826f6fa6. R25-S9-F3: Configuration has Advanced settings.; R25-S9-F8: Back restores Advanced settings.. See docs/research/shift-notes.html#ref-R25-S9, exact trace and actual capture. No production change or physical qualification.
