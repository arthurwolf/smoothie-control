# Move axes — screen design history

**Source:** [move.yaml](move.yaml) · ID `move` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a1b88f679df9da8aff2917431fd926650b2992db07f7345f2ff1411bac0b7068` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer jog screen with a simulated XY wheel and Z buttons.

- Root kind: `container`.
- Component/node kinds in current source: `button` (123), `navigate` (121), `container` (114), `text` (104), `set_state` (90), `ring` (60), `menu_link` (28), `back` (11), `icon` (10), `canvas` (5), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `arrows move`, `Move axes`, `DEMO · No machine commands`, `XY position`, `Simulated XY jog wheel`, `+0.1`, `-0.1`, `+1`, `-1`, `+10`, `-10`, `Z position`, `concat("Z ", fmt((session.z ?? 0), 2), " mm")`, `0.1 mm`, `−0.1 mm`, `+0.1 mm`.
- Addressable binding references (sample): `concat("X ", fmt(session.x ?? 0, 2), "  Y ", fmt(session.y ?? 0, 2), " mm")`, `concat("Z ", fmt((session.z ?? 0), 2), " mm")`.
- Current variant roots: 10 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 600}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 25, "max_height": 419}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Move axes] Move axes
- Printer status > [Prepare] Prepare > [Home axes] Home axes > [Move axes] Move axes
- Printer status > [Settings] Printer settings > [Motion settings] Motion settings > [Move axes] Move axes

Outgoing authored navigation targets (sample): `demo-move-axis.yaml`, `homing.yaml`, `filament.yaml`, `absolute-move.yaml`, `prepare.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (5, not a reachability claim): [absolute-move.md](absolute-move.md), [demo-move-axis.md](demo-move-axis.md), [homing.md](homing.md), [motion.md](motion.md), [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+462/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+24/−24).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1546/−142).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+443/−41).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+90/−63).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d=yaml.safe_load(open('demos/3d-printer/move.yaml'))
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 165626 demos/3d-printer/move.yaml
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 170539 demos/3d-printer/move.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 18. At 800×480 the simulated XY ring is usable in principle, but X/Y positions are much smaller than Z, the wheel labels are tiny and the adjacent navigation column leaves spare height. The circle presents a clean route-only layout. The 256×144 view shows X/Y/Z but cuts the next group and Map, while the bar exposes Home axes with a shallow Map strip. The wheel uses press-driven session changes, not an actuating axis_pad. Proposal 1: stat · accept | binding-9a75a48bb4fca866 | Show X/Y/Z together as equal centered position stats with two decimals and mm, each bound to its corresponding initialized session key. Place immediately above their matching controls at 800 and above compact axis links elsewhere. Use a compact text fallback where three stats cannot fit; indicate unknown axes rather than coercing missing positions. | Makes the resulting position as conspicuous as the jog distance. Proposal 2: button_group · revise | compact-15 | Retain the existing three keyed buttons in a row stack with equal grow, basis 0, measured minima and explicit accessible Move X/Y/Z names. Preserve each push with the original axis, history argument and default entry, and retain Exact and Map separately wherever authored. | The existing compact X/Y/Z buttons are already equal-width direct destinations with individual IDs and, on round, distinguishing icons. Button_group would add dispatch state and remove those original focus identities without a demonstrated gain. Proposal 3: panel · accept | demo_xy_wheel | At 800 allocate a larger square wheel beside the six equally sized Z controls and a measured navigation column. Align wheel drawn segments, labels and press hit tests in the same view-box coordinates, excluding gaps, center and letterboxing. Verify whether ring radius is outer or centered before adjusting thresholds. Keep local clamping X/Y 0–220 and Z 0–250. On 640 use a compact two-column navigation layout with Map fully exposed. | Reduces ambiguous wheel hits without substituting a request-emitting machine component. Proposal 4: label · revise | binding-cd46b236a81d617d | Identify XY and Z in mm, retaining the signed step icons and names. Keep the existing clamps and distinguish a reached limit from a partial simulated displacement. If a no-op is marked unavailable, ensure display and press predicates agree, and review any change to partial-step behavior separately. | A missing full step currently results in a clamped local change, not necessarily an unavailable action. The proposed limit wording must agree with the actual resulting displacement. Proposal 5: scroll_area · accept | filament-setup | Use one continuous setup-link viewport on constrained roots, leaving the axis row, Map and exits fixed when measured room permits. Ensure Home axes and Filament setup each reveal fully on focus; avoid wrapping the press-driven wheel in a competing scroll gesture. | Restores access to offscreen options without making the jog wheel trigger during a swipe. Checks/uncertainties: Compare the drawn radii 27.25/37.25/47.25 and thickness 8.5 against the hit intervals 18–28, 28–38 and 38–48. Verify normalization under fit: meet and ignore visual sector gaps, hub and margins. | Use nonzero synthetic coordinates to verify each signed 0.1/1/10 mapping, Y inversion, X/Y 0–220 and Z 0–250. No scroll gesture may cause a step. | Check routes to axis editors, Exact X, absolute-move, homing and filament, all with their existing arguments. Verify menu Back to Prepare and history Back to Motion settings. | Check all physical alternatives, round position fit, restoration and zero machine requests. | The ring draw-radius convention, pointer coordinates in letterboxed canvases and non-touch activation behavior require interactive evidence.

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-30
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-30). Historic evidence; reconcile actual current revision before acting.

Move axes: The printer demo exposes its movement wheel with a direct Precise move route. Routine and exact movements belong to the same simulated workflow. Session transcript line 95516. The printer demonstration offers direct simulated exact-position entry from its movement wheel, with axis selection and return to the wheel. Before route demos/3d-printer/move.yaml · source SHA-256 0523d6e030dc41d09bac0c0164cf9f2e7ad529a1d5ca35b9f078452f172cba31 After route demos/3d-printer/move.yaml · source SHA-256 66d6a8f4bfd4c9a0de0a27d7fbfddf52048d6b1f2a52855ab2c449409eef1f9e

### Existing Markdown review (recorded at earlier revision) — move.md
Source: [move.md](../../docs/research/screen-reviews/demo/move.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Move Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/move.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `e12af37f5f7978485b3840e6aa3d00ed9976a527a63edeff7a818e204de001ac`. The units caption wraps cleanly and all four actions fit. This is a native software preview of the geometry. The current browser and navigation checks below extend this geometry sample. Native builds, live states and physical input remain pending. ## Initial 256×144 native software frame The first axis action fits and the next is clipped. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `66e01d705d79c818c426b723992ecf085ca9e8d8894a35ba21d347cde8d52fb4`. ## Current Move axes return The current browser capture is unchanged at 256×144. At 360×360 round, the visible Filament setup shortcut fits alongside the existing axis and footer actions. Simulated navigation opened Filament setup and returned to Move axes with focus on the same shortcut in all 20 named presets. None of the journeys emitted a machine request. The compact and round catalogue records the current source and both capture digests.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
