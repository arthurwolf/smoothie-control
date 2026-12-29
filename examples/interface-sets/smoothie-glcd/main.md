# Main menu — screen design history

**Source:** [main.yaml](main.yaml) · ID `smoothie-glcd-main` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `38f35231e384ef5fdabe7d8f92e4948eff71a1d618410cc8169ed4f0f02bf25e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The main menu reached from the idle screen, mirroring the original controller's menu order.

- Root kind: `container`.
- Component/node kinds in current source: `button` (77), `navigate` (63), `container` (54), `back` (14), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Main menu`, `Watch`, `Files`, `Jog`, `Prepare`, `Extruder`, `Custom · empty`, `Configure`, `Probe`, `More controls`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `jog-increment.yaml`, `shared/machine-v1/common/prepare.yaml`, `shared/machine-v1/common/filament.yaml`, `custom.yaml`, `settings.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/extensions.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+906/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2473/−387).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+109/−312).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+88/−79).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−9).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+27/−29).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; git log --oneline -3 -- examples/interface-sets/marlin/main.yaml; git diff --stat -- examples/interface-sets/marlin/main.yaml examples/interface-sets/marlin/home.yaml examples/interface-sets/smoothie-glcd/main.yaml; ls scripts packages/core/src | head -60; grep -n '"screens:\|"test\|"components\|"check' package.json | cut -c1-220; ls -la --time-style=+%H:%M packages/core/generated; ls -la --time-style='+%d %H:%M' examples/interface-sets/{generate,design_system,controller_files}.py

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 280. The 800×480 Main menu has nine well-sized tiles, but Files and Custom · empty are left-aligned inline while most peers are centered stacks. The circle fits nine comparatively shallow rows; the micro grid fits ten potential cells with More controls spanning the end. The 640×172 3×3 arrangement is clear but Custom · empty is close to its right edge. Watch is a history Back operation, not a new Watch push. The empty Custom item needs a workflow decision before refitting the grid. Proposal 1: stack · revise | n6–n14 | Verify custom.yaml and all callers/compatibility requirements. Omit the empty Custom destination for the static package, preserving configured versions with meaningful content. Reflow the remaining ordered buttons using stretched rows with equal grow/basis and measured minima. Center Files with its peers on 800, use consistent inline 640 targets and preserve compact scan order, Watch's back action, and the extruder/probe gates. | The proposal preserves a link to a static prose-only Custom page. Current project rules require eliminating that detour where the package has no commands. The remaining links should not inherit a hole or arbitrary priority. Proposal 2: scroll_area · accept | Main menu | Use one labeled vertical viewport between the existing title and fixed exits when minimum physical row heights exceed the available body. Keep the current full-fit presentation where usable; allow overflow rather than shrinking rows further. Retain focus and offset by stable link identity. | Protects round and micro usability without paginating or hiding More controls. Checks/uncertainties: Test all four combinations of extruder and probe availability with and without a genuine custom configuration. Check the final row, long More controls caption, translated labels and page-wide fit including any 16/23 overrides. | Verify Watch and footer Back retain their original history semantics. Files must open controller-files.yaml, Jog must open jog-increment.yaml, Prepare, Extruder, Configure, Probe and More controls retain the supplied pushes. No navigation actuates a machine. | Check the circle's upper/lower chord hits, physical height of the dense micro and round rows, bar gutters, contrast and focus. If minima exceed space, use one labeled natural-height continuous viewport, not a carousel, tabs or pagination. | Use swipe, wheel, arrows, rotary, joystick and two-button movement through initially offscreen choices; select and return after resizing and profile change, without accidental activation. | No populated Custom package, caller dependency inventory, physical touch sizes or actual conditional grid rerender is provided.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/main.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/main.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/main.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/main.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #main-1-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#main-1-4). Historic evidence; reconcile actual current revision before acting.

Turn narrow menus into full-width destination lists: Watch · 81 × 60 → 166 × 61 px Both main menus should make choosing a destination immediate while keeping Back and Stop accessible. On the 172 × 640 portrait bar, convert paired tiles into single-column groups with twice the growth of the final singleton. This gives each destination comparable height, restores room for Marlin’s truncated labels and uses Smoothie’s empty lower half. Tighten Smoothie’s square grid so More controls fits, and use slightly shorter rows on the round and 256 × 144 displays to expose the final destination while retaining scrolling. Center icon-label groups on spacious rectangular tiles and retain inline alignment on compact lists. The unpictured 180–240 px variants receive smaller headers and footers to recover menu space without forcing all rows into inadequate heights. Leave the existing landscape action rails and Marlin’s readable compact layouts alone. The tradeoff is modestly smaller Smoothie compact targets. Verify focus reveal, round-edge clearance, physical key hints, portrait row allocation and unpictured sizes after rendering. Companion destination frames are needed to assess rail movement. Marlin’s generic Main title and redundant Info screen wording, plus the missing Smoothie portrait title symbol, require separate content or structural review.

### Historical comparison or proposal — astra-screen-design.html #main-1-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#main-1-5). Historic evidence; reconcile actual current revision before acting.

Turn narrow menus into full-width destination lists: Now fully in view — Configure, Probe, More controls Both main menus should make choosing a destination immediate while keeping Back and Stop accessible. On the 172 × 640 portrait bar, convert paired tiles into single-column groups with twice the growth of the final singleton. This gives each destination comparable height, restores room for Marlin’s truncated labels and uses Smoothie’s empty lower half. Tighten Smoothie’s square grid so More controls fits, and use slightly shorter rows on the round and 256 × 144 displays to expose the final destination while retaining scrolling. Center icon-label groups on spacious rectangular tiles and retain inline alignment on compact lists. The unpictured 180–240 px variants receive smaller headers and footers to recover menu space without forcing all rows into inadequate heights. Leave the existing landscape action rails and Marlin’s readable compact layouts alone. The tradeoff is modestly smaller Smoothie compact targets. Verify focus reveal, round-edge clearance, physical key hints, portrait row allocation and unpictured sizes after rendering. Companion destination frames are needed to assess rail movement. Marlin’s generic Main title and redundant Info screen wording, plus the missing Smoothie portrait title symbol, require separate content or structural review.

### Historical comparison or proposal — astra-screen-design.html #main-1-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#main-1-3). Historic evidence; reconcile actual current revision before acting.

Turn narrow menus into full-width destination lists: Now fully in view — Probe, More controls Both main menus should make choosing a destination immediate while keeping Back and Stop accessible. On the 172 × 640 portrait bar, convert paired tiles into single-column groups with twice the growth of the final singleton. This gives each destination comparable height, restores room for Marlin’s truncated labels and uses Smoothie’s empty lower half. Tighten Smoothie’s square grid so More controls fits, and use slightly shorter rows on the round and 256 × 144 displays to expose the final destination while retaining scrolling. Center icon-label groups on spacious rectangular tiles and retain inline alignment on compact lists. The unpictured 180–240 px variants receive smaller headers and footers to recover menu space without forcing all rows into inadequate heights. Leave the existing landscape action rails and Marlin’s readable compact layouts alone. The tradeoff is modestly smaller Smoothie compact targets. Verify focus reveal, round-edge clearance, physical key hints, portrait row allocation and unpictured sizes after rendering. Companion destination frames are needed to assess rail movement. Marlin’s generic Main title and redundant Info screen wording, plus the missing Smoothie portrait title symbol, require separate content or structural review.

### Existing Markdown review (recorded at earlier revision) — main.md
Source: [main.md](../../../docs/research/screen-reviews/smoothie-glcd/main.md). Historic evidence; reconcile actual current revision before acting.

# Smoothieware GLCD Main menu The shared More controls navigation caption and its accessible name fit at 256×144, 360×360 round and 1280×720. The disconnected browser replay focused the link and checked the same button bounds before and after. The canonical route still targets `extensions.yaml` and passed all five pack modes. See the [shared menu caption comparison](../prusa/home.md) for the round image hashes and canonical source trace. Other controls and states on this menu are open. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d519483f9e17883c12238ca1aaa6207f10172fca673db12c1703fd8764257f0b`). The full Main menu heading fits with Watch, Play and Jog. Additional destinations continue below the scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `b62baa2161ef5219a6d5c3ea6d7139aa2bc6ecbe2a625621ef745ede9eab3ee5` for smoothie-glcd. All nine links fit, including Extended controls. Back and Stop are fully visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `6669d66b71af69fb5086a7099723c178a66bddc5d55641ba5c0810c02402c94c` for smoothie-glcd. Four menu links fit. Extruder starts at the lower scroll edge above the fixed footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S10 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 38f35231e384ef5fdabe7d8f92e4948eff71a1d618410cc8169ed4f0f02bf25e. R13-S10-F3: Main menu fits Watch, Files, Jog, Prepare, Custom · empty, Configure and More controls.; R13-S10-F5: Back returns to Main and restores Custom selection.; R13-S10-F6: Both Watch and Back are visible routes for returning; harness stops on selector ambiguity without clicking either.; R13-S10-F7: Recorded blocked endpoint is the same Main menu; no app failure or mutation observed.. See docs/research/shift-notes.html#ref-R13-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R13 R13-S11 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 38f35231e384ef5fdabe7d8f92e4948eff71a1d618410cc8169ed4f0f02bf25e. R13-S11-F3: Main menu is readable at this size; Custom · empty is explicit.; R13-S11-F5: Back restores the Custom selection in Main.. See docs/research/shift-notes.html#ref-R13-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S11 actual operator navigation
Read-only synthetic cnc, long-bar-portrait; staged YAML SHA-256 38f35231e384ef5fdabe7d8f92e4948eff71a1d618410cc8169ed4f0f02bf25e. R14-S11-F2: Main menu fits all actions but Custom · empty is truncated.; R14-S11-F4: Back restores More controls focus.; R14-S11-F5: Both Watch and Back are visible; harness intentionally did not choose arbitrarily.; R14-S11-F6: Same Main endpoint is preserved.. See docs/research/shift-notes.html#ref-R14-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S18 actual operator navigation
Read-only synthetic cnc, long-bar-portrait; staged YAML SHA-256 38f35231e384ef5fdabe7d8f92e4948eff71a1d618410cc8169ed4f0f02bf25e. R14-S18-F2: Main menu still truncates Custom · empty.; R14-S18-F4: Back restores More controls.. See docs/research/shift-notes.html#ref-R14-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S12 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 38f35231e384ef5fdabe7d8f92e4948eff71a1d618410cc8169ed4f0f02bf25e. R16-S12-F2: Main menu.; R16-S12-F13: Main restored.. See docs/research/shift-notes.html#ref-R16-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S4 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 38f35231e384ef5fdabe7d8f92e4948eff71a1d618410cc8169ed4f0f02bf25e. R25-S4-F2: Main offers Custom · empty.; R25-S4-F5: Back restores custom focus.. See docs/research/shift-notes.html#ref-R25-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-portrait; staged YAML SHA-256 38f35231e384ef5fdabe7d8f92e4948eff71a1d618410cc8169ed4f0f02bf25e. R25-S7-F2: Main menu Prepare visible.; R25-S7-F11: Back restores Prepare focus.. See docs/research/shift-notes.html#ref-R25-S7, exact trace and actual capture. No production change or physical qualification.
