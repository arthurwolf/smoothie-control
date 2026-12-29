# Home axes — screen design history

**Source:** [homing.yaml](homing.yaml) · ID `homing` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f1d0c7eb76b535d1e1d6bd781a7e30e290fea186017ce73be2ca56f14b1db24f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer screen for homing axes.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (140), `button` (70), `container` (63), `navigate` (58), `text` (42), `menu_link` (28), `back` (10), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `focus 2`, `Home axes`, `DEMO · No machine commands`, `This demo records local status only.`, `session.last_reference ?? "No simulated reference yet"`, `Home all axes`, `Simulate reference X Y Z`, `Home X`, `Simulate reference X`, `Home Y`, `Simulate reference Y`, `Home Z`, `Simulate reference Z`, `Move axes`, `Back`, `Home`.
- Addressable binding references (sample): `session.last_reference ?? "No simulated reference yet"`.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Home axes] Home axes
- Printer status > [Prepare] Prepare > [Move axes] Move axes > [Home axes] Home axes

Outgoing authored navigation targets (sample): `move.yaml`, `prepare.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (2, not a reachability claim): [move.md](move.md), [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+662/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+220/−120).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+268/−27).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+90/−43).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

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

Catalogue case 12. The 800×480 body shows all four simulated homing actions but leaves Move axes as an unmatched fifth tile. The round layout cuts Home Z at a scroll boundary and hides Move axes; the short panels show only one or two complete actions. The last reference, not a real homing observation, is the useful feedback. There is no need for multi-axis selection, a hold control or an actuating machine widget. Proposal 1: button_group · revise | standard-17 | Use selectable: false, a named bind key and fixed x/y/z items. Prefer full Home X, Home Y and Home Z captions; when using shorter labels provide a visible Home one axis label and descriptive accessible context. Branch events.select on the stored key to perform exactly the corresponding coordinate, status and last_reference assignments. Keep Home all axes a separate primitive button. | Button_group is suitable for three local actions, but its label is accessible only and is never drawn. A bare X/Y/Z row would be ambiguous next to Move axes and Home navigation. Proposal 2: label · accept | binding-2c5df1a3abd6f681 | Use foreground body text for Last simulated reference, compacting to Last: X/Y/Z or Last: XYZ from the known session result on short roots. Show No reference yet when absent, not a fabricated homed state. | Provides persistent feedback even when a coordinate was already zero. Proposal 3: panel · accept | standard-16 | Give All a separate unmistakable full-scope action, the individual group its own row and Move axes a differentiated navigation surface. At 640×172 place scope actions side by side with a short right-hand exit region; at 360 keep them within the broad middle chord. Retain the house icon and navigation semantics of Home. | Reduces accidental scope confusion and avoids the orphan 800 cell. Proposal 4: scroll_area · accept | compact-19 | Use a single bounded continuous action area if needed at 256×144, leaving reference state and exits outside. Give each action its measured minimum height and reveal the complete group on focus. | Preserves access to the navigation action without shrinking all home targets. Checks/uncertainties: At 800×480 compare a centered All action, an equally sized three-cell individual row and a separated navigation link against the current five tiles. Measure group cells at 640×172 and circle chords; use a vertical alternative if labels do not fit. | Derive compact last-reference text only from the known simulated reference values, including the reset string No simulated reference yet. Do not derive it from a coordinate being zero. | Exercise X, Y, Z and All from nonzero session values; repeated presses must retain the correct reference and leave unrelated coordinates unchanged. | Reach Move axes by touch, keyboard, wheel, encoder, joystick and buttons. Verify replace move.yaml, menu Back replace prepare.yaml, history Back pop, Home replace home.yaml, and no machine requests. | No post-homing view, actual physical target measurements or alternative layout is supplied. Replacement navigation cannot be assumed to restore a previous scrolled screen instance.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Distinguish zero from a reference event: The simulated axes are at zero. No reference action has taken place. Compare the axis symbols with the Home button.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Read the last reference at the point of action: The same zero coordinates now have an X reference event. Look above the axis buttons.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../docs/research/screen-reviews/demo/homing.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Homing Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/homing.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `f148cd035c39663ffd67dcf8e0ed6affbf8ecd6ad8b2e02c8c69f0d91c7300dd`. The advisory is fully visible above the five actions. The stacked actions and footer retain even gaps. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame Only the advisory fits initially. The first action requires scrolling. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `16886fcd6a228cedec7a08fa553c4da580f5ad0e504f7071326a6c5758a63e58`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
