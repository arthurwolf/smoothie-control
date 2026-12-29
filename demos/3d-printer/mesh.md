# Bed mesh — screen design history

**Source:** [mesh.yaml](mesh.yaml) · ID `mesh` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4652f48f6f64127dfaa33319c3f44777842d0b6b767477b2c6ab7a8ff790f906` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo view of a bed leveling mesh.

- Root kind: `container`.
- Component/node kinds in current source: `container` (66), `navigate` (58), `text` (44), `button` (40), `menu_link` (28), `back` (20), `set_state` (20), `icon` (9), `table` (7), `divider` (4), `definition_list` (1).
- Current visible labels from authored roots (sample, not a render): `grid dots`, `Bed mesh`, `DEMO · No machine commands`, `mm`, `Left`, `Mid`, `Right`, `Example bed heights in millimetres, rear row first`, `Simulate mesh accepted`, `Manual leveling`, `Printer controls`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Bed leveling] Bed leveling > [Example mesh] Bed mesh
- Printer status > [Prepare] Prepare > [Bed leveling] Bed leveling > [Rear left] Adjust bed corner > [Example mesh] Bed mesh

Outgoing authored navigation targets (sample): `leveling.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (2, not a reachability claim): [level-point.md](level-point.md), [leveling.md](leveling.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+510/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+377/−131).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+76/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+296/−42).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: demos/3d-printer/mesh.yaml:488: - {kind: "menu_link", text: "Paused", icon: "icons/player-pause.png", variant: "normal", events: {activate: [{kind: "navigate", target: "paused.yaml", mode: "replace"}]}, id: "wide-15_paused", visible_when: "(session.demo_print...
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; rg -n "query_kind: ?homing|\"query_kind\": ?\"|'query_kind'" examples/interface-sets/*.py examples/shared-screens/author.py | cut -c1-220 | head -20; rg -n -A14 "status_refresh_delivery" examples/interface-sets/printer/job.yaml | head -60 | cut -c1-200; rg -n "demo_job|demo_progress|demo_file" demos/3d-printer/paused.yaml | head -5 | cut -c1-250; rg -n "corner_" demos/3d-printer/mesh.yaml | head -4 | cut -c1-250
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: Files /media/arthur/tmp/smoothie-control-shift-fixes/demo_before23/mesh.yaml and demos/3d-printer/mesh.yaml differ

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 16. The 800×480 and 360 views already provide a meaningful nine-cell signed table. At 256×144 and 640×172 the loose text rows lose explicit column headers and the middle row's identity; the 144p view also hides the acceptance gate. These are fixed example values, independent of the four simulated corner checks. The numeric table remains the primary evidence. Proposal 1: table · accept | demo_bed_mesh | Replace loose compact-15/16/17 text rows where possible with the small striped table, rows rear/middle/front and columns mm, Left, Mid, Right. Keep exact signed strings, end alignment and window=auto inside any outer viewport. Use the existing named definition fallback where a tested four-column layout fails. | Eliminates position ambiguity from proportional spacing and the unlabeled middle row. Proposal 2: leveling_heatmap · revise | demo_bed_mesh | Keep the table alone until the heatmap legend, readout spacing and input-neutral empty selection are verified or corrected. For a roomy comparison use the specified numeric series in a screen state mesh_key, 3×3, top_down, decimals 2, mm and range 0.03. Disable the misleading legend and provide explicit orientation outside the canvas. Keep selection local with no acceptance or corner-write action; reject the addition if exact readouts overlap. | The heatmap is the strongest historical match for this example, but the current expansion prints positive legend labels at the top while its color sequence starts with the negative color. The readout and extrema are only four view-box units apart, and its initial prompt says Tap a point even without touch. Its built-in selection can also fire on an invalid press. Proposal 3: label · accept | leveling_confirmation | Render a foreground n/4 corners checked label from the existing four booleans, separate from the disabled Accept demo mesh action. Preserve the all-four and not-confirmed guard and accepted state. Keep the action nonrepeatable after success. | Makes a blocked decision readable without relying on dim disabled text. Proposal 4: panel · accept | standard-20 | Use a plain split at 640×172: matrix left, prerequisite and actions right. At 800 remove the unrelated Printer controls area to accommodate the optional heatmap. Keep the round action row ahead of the table. For return_path=corner leave Manual leveling hidden and retain Back to the corner. | Exposes the next corrective route while preserving caller-specific navigation. Proposal 5: scroll_area · accept | compact-14 | Use one labeled vertical reading viewport for the nine named pairs or compact matrix when content overflows, keeping the gate and exits outside where feasible. Avoid nested table scrolling. | Makes the full mesh and gate reachable without arbitrary pages. Checks/uncertainties: Check the complete ordered matrix: rear +0.02/+0.01/+0.03, middle 0.00/−0.01/+0.01, front −0.02/0.00/+0.02 mm. Preserve signed strings, aligned columns and an explicit accessible table or definition-list name. | At 640×172 budget at least four 28 px table rows before padding. At 256×144 use one continuous reading viewport when the table or named pairs exceed remaining height; audit nested table overflow. | Check every corner combination, the all-four and not-confirmed predicate, one local simulated acceptance, durable accepted state and no requests. | Menu Back replaces leveling.yaml, history and corner Back pop. Manual leveling must remain hidden for corner entry. Check focus and scroll restoration with touch and physical controls. | No accepted or populated heatmap view is supplied. Native canvas text spacing, legend correctness and whether a table can retain auto height inside the available viewport are unresolved.

### Historical comparison or proposal — component-adoption-gallery.html #mesh-definition_list
Source: [component-adoption-gallery.html](../../docs/component-adoption-gallery.html#mesh-definition_list). Historic evidence; reconcile actual current revision before acting.

Find a bed point on a narrow panel: Earlier version. The screen source has changed since this capture. Each position has a full name beside its signed height. The operator can distinguish the middle point from the front and rear readings without counting spaces. Matched renders on 20 presets. All nine heights use the original demo rows. Navigation, confirmation guard and simulated actions match the prior definitions.

### Historical comparison or proposal — component-adoption-gallery.html #mesh-table
Source: [component-adoption-gallery.html](../../docs/component-adoption-gallery.html#mesh-table). Historic evidence; reconcile actual current revision before acting.

Compare example bed heights: The labeled columns align the three heights in each row. Both actions now fit below the mesh. Matched renders on 20 presets. All nine heights use the original demo rows. Navigation, confirmation guard and simulated actions match the prior definitions.

### Existing Markdown review (recorded at earlier revision) — mesh.md
Source: [mesh.md](../../docs/research/screen-reviews/demo/mesh.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Mesh Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/mesh.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `a8d0ba34a7a15ac2d07176b02a6b268a482b405d0387d0dba445c7d160cfda62`. The 3 × 3 example grid and captions fit. The wrapped simulate action stays readable. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The last row of the mesh is clipped. The indicator overlaps the values at the right edge. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `4a7b31390953ce6c7461b9f8c0c64f58ba5b244d39d8a5768081095ef13e8784`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M192–M195 corner and mesh demo
Current native focused test 20 pass / 10 fail: corner state persists but whole mesh screen fails compile due to hyphenated definition-list state IDs in compact variants. Isolated six ID edits preserve all values, layout and events; 30/30 rerun passes, early mesh acceptance disabled until four checks. Rear above Front in all ten layouts, nine mesh values visible in 6/10. Clipping and actual pixel review remain open; current owner source not changed. [Evidence and exact proposal](../../docs/research/shift-notes-iris-20261224/M192-M195-DEMO-MESH-ROUTE-20261229.json).

### 2026-12-29 · M194 superseding compact grid proposal
The earlier ID-only proposal opened mesh but data clipping remained. V1 labelled compact grid improves all nine values visible from 6/10 to 9/10; V2 shorter wide grid rows complete 10/10. All nine values and explicit mm/row/column axes visible; Front below Rear. Original menu unchanged; early acceptance unavailable, all four checks unlock, focus-visible acceptance and one-shot disabled state pass 30/30 expanded tests. Preexisting Back/Home clip remains in both 1800-wide sizes even after focus. [Evidence and superseding patch](../../docs/research/shift-notes-iris-20261224/M194-DEMO-MESH-GRID-20261229.json). No source adoption; compositor visual marking still open.

Correction to footer caveat: the two wide variants differ in clipped height by 1/64 pixel only, not meaningful visible clipping. No separate footer fix warranted. Exact geometry retained.
