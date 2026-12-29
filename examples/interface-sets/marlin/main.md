# Main — screen design history

**Source:** [main.yaml](main.yaml) · ID `marlin-main` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The main menu reached from the idle screen, mirroring the original controller's menu order.

- Root kind: `container`.
- Component/node kinds in current source: `button` (63), `container` (51), `navigate` (49), `back` (14), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Main`, `Files`, `Temperature`, `Tune`, `Filament settings`, `Motion`, `Info screen`, `Configuration`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/common/tune-alt.yaml`, `shared/machine-v1/common/filament.yaml`, `shared/machine-v1/common/motion-alt.yaml`, `configuration.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+846/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2106/−352).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+103/−275).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−27).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+8/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+30/−32).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; git log --oneline -3 -- examples/interface-sets/marlin/main.yaml; git diff --stat -- examples/interface-sets/marlin/main.yaml examples/interface-sets/marlin/home.yaml examples/interface-sets/smoothie-glcd/main.yaml; ls scripts packages/core/src | head -60; grep -n '"screens:\|"test\|"components\|"check' package.json | cut -c1-220; ls -la --time-style=+%H:%M packages/core/generated; ls -la --time-style='+%d %H:%M' examples/interface-sets/{generate,design_system,controller_files}.py
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: rlin/. $S/sc/marlin/src/marlin/; cp -r examples/interface-sets/smoothie-glcd/. $S/sc/marlin/src/smoothie-glcd/; cp -r examples/shared-screens/. $S/sc/marlin/src/shared/; for p in marlin/home.yaml smoothie-glcd/home.yaml marlin/main.yaml; do TMPDIR=$S background-run bun tools/screens-compile.ts --src $S/sc/marlin --out $S/sc/marlin/out --target rect-480x480 --only $p --jsonl 2>&1 | cut -c1-700 | tail -4; done [/external_agent_tool_call]

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 194. Files already leads the Marlin menu. The 800×480 grid fits seven entries but Files is start-aligned while most peers are centered; Configuration spans the last row. The 360 round list is orderly and fully visible. The 256×144 grid fits with very shallow targets. On 640×172 the three-column arrangement brings Filament settings close to the cell edges, while Configuration receives an entire row. Preserve the familiar logical sequence and Info screen's history Back action. Proposal 1: panel · revise | n6–n12 | Author variant-specific row stacks or a wrapping panel with measured column widths and minimums that include gaps. Use grow:1,basis:0 within established peer rows. Reflow conditional Temperature and Filament links without empty wrappers; preserve a peer-height final Configuration row. Use a verified short Filament caption with full accessible name or fewer columns on the bar. | A wrapping panel with all children at zero basis does not by itself enforce two or three columns or redistribute an orphan row reliably. The panel's inner wrapper also defaults to shrinking content. Proposal 2: stack · accept | n6 / n7 / n8 / n9 / n10 / n11 / n12 | Use equal growing peer rows with a small consistent gap. Center each icon and caption as a unit on the roomy grid; keep all inline and start-aligned on the circle and short roots. Refit the complete peer group, retaining the destination-specific symbols and original exits. | Removes inconsistent alignment and preserves letter spacing around Filament settings. Proposal 3: scroll_area · accept | n6–n12 | Use a single vertical viewport around the menu with no pagination when measured minimum targets overflow. Keep fixed shell navigation outside, preserve current item by ID and restore the list position after returning. | Maintains usable physical targets instead of forcing seven miniature rows into every translation. Checks/uncertainties: Exercise extruder-only, bed-only, both and neither; Temperature follows either flag and Filament only extruder. Preserve Files, Temperature, Tune, Filament, Motion, Info and Configuration traversal order after filtering. | Check Files retains its original unparameterized browser push, not file_mode:pick; Info screen invokes back rather than pushing Home. Verify Configuration and Stop remain navigation. | Measure key gutters and actual hits at 256×144 and 640×172, long translated captions, both themes, mirrored layout and adjacent size cutovers. | If overflow occurs, check touch drag versus tap, wheel and sequential physical focus through Configuration and Back restoration. | No filtered or translated views, minimum physical dimensions or navigation-history traces are supplied. A menu_link would introduce fixed 48 px rows and ellipsis, while bottom_nav and navigation_rail accommodate only six static destinations and cannot implement the mixed Back/push semantics cleanly.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/main.yaml 7 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/main.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/main.yaml 9 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/main.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #main-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#main-0-4). Historic evidence; reconcile actual current revision before acting.

Turn narrow menus into full-width destination lists: Tune · 81 × 142 → 166 × 79 px Both main menus should make choosing a destination immediate while keeping Back and Stop accessible. On the 172 × 640 portrait bar, convert paired tiles into single-column groups with twice the growth of the final singleton. This gives each destination comparable height, restores room for Marlin’s truncated labels and uses Smoothie’s empty lower half. Tighten Smoothie’s square grid so More controls fits, and use slightly shorter rows on the round and 256 × 144 displays to expose the final destination while retaining scrolling. Center icon-label groups on spacious rectangular tiles and retain inline alignment on compact lists. The unpictured 180–240 px variants receive smaller headers and footers to recover menu space without forcing all rows into inadequate heights. Leave the existing landscape action rails and Marlin’s readable compact layouts alone. The tradeoff is modestly smaller Smoothie compact targets. Verify focus reveal, round-edge clearance, physical key hints, portrait row allocation and unpictured sizes after rendering. Companion destination frames are needed to assess rail movement. Marlin’s generic Main title and redundant Info screen wording, plus the missing Smoothie portrait title symbol, require separate content or structural review.

### Existing Markdown review (recorded at earlier revision) — main.md
Source: [main.md](../../../docs/research/screen-reviews/marlin/main.md). Historic evidence; reconcile actual current revision before acting.

# Main navigation Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c0fd03c9ce09fcdb5e8c0b2c56b18ba542c7ee987df980ce8641dc849897299b`). The heading and the first three destinations, Info screen, Motion and Temperature, fit. A lower marker indicates additional destinations. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `27a0decd2ad9bf66cff6068734632359634388ee470d319eb8bb706f37de554d` for marlin. All eight main menu links and both footer actions fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `174f5c28bbee8d7423c071c4b368f5b79478b8de64a9a5b9e270ff2f58179c85` for marlin. Four menu links fit. Configuration starts at the lower scroll edge above the fixed footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S14 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8. R14-S14-F2: Main offers Files, Tune, Motion, Info screen and Configuration.; R14-S14-F8: Back highlights Configuration.; R14-S14-F9: Both Info screen and Back match the intended back action; no arbitrary click.; R14-S14-F10: Same Main endpoint preserved.. See docs/research/shift-notes.html#ref-R14-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S17 actual operator navigation
Read-only synthetic printer, pi-touch; staged YAML SHA-256 52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8. R14-S17-F2: Main menu navigation fits across several broad rows.; R14-S17-F6: Back highlights Configuration.; R14-S17-F7: Both Info screen and Back offer return; no arbitrary click.; R14-S17-F8: Same blocked Main endpoint preserved.. See docs/research/shift-notes.html#ref-R14-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S19 actual operator navigation
Read-only synthetic printer, long-bar-landscape; staged YAML SHA-256 52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8. R14-S19-F2: Main fits five options and fixed footer.; R14-S19-F8: Back restores Configuration.. See docs/research/shift-notes.html#ref-R14-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S20 actual operator navigation
Read-only synthetic printer, pi-touch; staged YAML SHA-256 52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8. R14-S20-F2: Main displays broad navigation controls.; R14-S20-F6: Back highlights Configuration.. See docs/research/shift-notes.html#ref-R14-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S11 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8. R15-S11-F2: Main shows Configuration.. See docs/research/shift-notes.html#ref-R15-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S24 actual operator navigation
Read-only synthetic printer, panel-portrait; staged YAML SHA-256 52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8. R15-S24-F2: Main menu displays Configuration.; R15-S24-F10: Back restores Configuration.. See docs/research/shift-notes.html#ref-R15-S24, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S10 actual operator navigation
Read-only synthetic printer, small-panel; staged YAML SHA-256 52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8. R16-S10-F2: Main menu, Files first.; R16-S10-F9: Main menu restored.. See docs/research/shift-notes.html#ref-R16-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S3 actual operator navigation
Synthetic read-only browser preview printer, esp-square; staged YAML SHA-256 52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8. R25-S3-F2: Main shows Temperature.; R25-S3-F8: Back to Main Temperature focus.. See docs/research/shift-notes.html#ref-R25-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S9 actual operator navigation
Synthetic read-only browser preview printer, panel-landscape; staged YAML SHA-256 52655d840eb1ff42243b116cfef444bb31f4dd760aa083b18ed9306591ce42a8. R25-S9-F2: Main shows Configuration.; R25-S9-F9: Back restores Configuration.. See docs/research/shift-notes.html#ref-R25-S9, exact trace and actual capture. No production change or physical qualification.
