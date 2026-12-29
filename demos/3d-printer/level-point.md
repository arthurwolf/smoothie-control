# Adjust bed corner — screen design history

**Source:** [level-point.yaml](level-point.yaml) · ID `level-point` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9781c681a475b3dc3bd30a631d83b65be06e5444a481ff463336829e0294fc97` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo screen for adjusting one bed corner during manual leveling.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (68), `container` (63), `set_state` (60), `button` (50), `text` (46), `menu_link` (28), `back` (20), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `circle dot`, `Adjust bed corner`, `DEMO · No machine commands`, `Selected corner`, `session.corner ?? "Front left"`, `Mark corner checked`, `Choose next corner`, `Example mesh`, `View mesh`, `Printer controls`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`.
- Addressable binding references (sample): `session.corner ?? "Front left"`, `concat(session.corner ?? "Front left", " · Paper should drag lightly")`.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Bed leveling] Bed leveling > [Rear left] Adjust bed corner

Outgoing authored navigation targets (sample): `leveling.yaml`, `mesh.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (1, not a reachability claim): [leveling.md](leveling.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+508/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+346/−131).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+126/−14).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+557/−76).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: demos/3d-printer/level-point.yaml:606: - {kind: "menu_link", text: "Paused", icon: "icons/player-pause.png", variant: "normal", events: {activate: [{kind: "navigate", target: "paused.yaml", mode: "replace"}]}, id: "wide-15_paused", visible_when: "(session.demo_print ?? \"idle\") == \"paused\""}

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 13. The wide and round views identify Front left, although the documented example entry is Rear left, so the sample cannot prove selection forwarding. At 800×480 the Example mesh link dominates a row and Printer controls wastes height. The circle's three centered controls work well. Both short panels retain unnecessary paper advice; 256×144 shows only Check corner. This is recording a simulated check, not adjusting bed height. Proposal 1: heading · accept | binding-e4245bc72c64daa8 | Bind a foreground corner heading to a validated session.corner, keeping Adjust bed corner as the task name. Remove procedural paper advice from the constrained work area and retain the demo marker. At 256 use a short title plus the complete corner name. | Prevents a small instruction line from obscuring what is being confirmed. Proposal 2: tag · revise | leveling_confirmation | Use a small read-only tag bound to the matching checked flag and display explicit Checked or Not checked alongside the validated corner. Keep the existing per-corner OR-preserving writes and status update on valid activation. If single-use behavior is required, gate both enablement and action on that corner's flag, and establish the intended repeat semantics before changing it. Avoid two redundant Checked captions. | The current control is idempotent with respect to flags but still rewrites status and confirmed on repeat. Disabling it after success is a behavior change; the status must derive from the selected corner's session flag, not a generic confirmation bit. Proposal 3: empty_state · accept | binding-e4245bc72c64daa8 | When corner is missing or outside the four authored values, show No corner selected with a Choose corner action using the same leveling/menu or history return as standard-17. Hide or disable confirmation and never write a guessed corner. | Prevents accidental credit for Front left on invalid direct entry. Proposal 4: panel · accept | standard-17 | Use a plain responsive region: centered primary Check action, then equal Choose next corner and Example mesh navigation peers. At 640 lay them out across the width, at 360 retain full chord-safe rows; remove Printer controls filler. Preserve mesh push with return_path=corner and both return branches. | Keeps checking primary and makes the next step easier to find. Proposal 5: scroll_area · accept | compact-17 | On 256 use one continuous action viewport below the corner identity with fixed exits. Reveal complete focused links rather than compressing the bottom of the button. | Keeps every route available to non-touch users. Checks/uncertainties: Check all four selected values against the corresponding session.checked_* key, initially missing flags, previously checked corners and a changed or invalid session.corner. | Ensure no fallback to Front left is credited unless deliberately initialized. The invalid state must not set status or confirmed; expose the existing selection return without disabling Back. | Retain mesh.yaml push with return_path=corner. Choose next corner and Back replace leveling.yaml for menu or pop for history; Home replaces home.yaml. | On 256×144 verify complete focus reveal of the last link, long translated corner names, visible demo identity and no accidental state change during a swipe. | Confirm no heatmap is generated from boolean checks and no machine request occurs. | Source initialization, validity on direct entry, repeated-check intent and post-confirmation focus are not shown.

### Existing Markdown review (recorded at earlier revision) — level-point.md
Source: [level-point.md](../../docs/research/screen-reviews/demo/level-point.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Level point Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/level-point.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `22228fa2514825edad05b349773c26932b9c5e2ceed04e0ab31892c0e8299b94`. Mark corner checked stacks its icon above the label and leaves little bottom padding. Choose next corner nearly fills the width. Other choices fit. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The first instruction fits and the next is clipped. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `257d7ee0166bd15c1fa0b1920cc2f06b7c22cacf8efa7002658d2d86407845a5`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
