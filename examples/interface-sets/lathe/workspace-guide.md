# All tasks — screen design history

**Source:** [workspace-guide.yaml](workspace-guide.yaml) · ID `lathe-workspace-guide` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fba530a1fdfb8cd05d4acf0145562702742b0052b8a78f9386d165f84518707b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Index of the main task areas (preparation, jobs, health, motion, observations).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (40), `back` (8), `text` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `All tasks`, `Preparation library`, `Job workflow`, `Machine health`, `Motion and coordinates`, `Readings and controls`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Lathe operating modes > [Settings] Settings and information > [All tasks] All tasks
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All tasks] All tasks

Outgoing authored navigation targets (sample): `turning-preflight.yaml`, `shared/machine-v1/jobs/workflow.yaml`, `shared/machine-v1/diagnostics/health.yaml`, `coordinate-center.yaml`, `shared/machine-v1/information/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1146/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1563/−550).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+67/−213).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+60/−60).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+47/−57).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 173. At 800×480 the first four choices share a surface but Job workflow is indented and heavier; the separate Readings and controls strip is cut by the scroll boundary. At 360 and 256×144 all five captions fit, although the fifth still reads as a separate group. The 640×172 bar shows four choices and an overflow cue. All five are independent pushes, so no selection state, accordion, tabs or pagination is needed. Preparation library is particularly weak because it opens the specific Turning preparation route. Proposal 1: menu_link · revise | n9–n13 | Trial normal menu_link on wide list-style roots with the exact existing events.activate pushes and themed surface treatment. Use Turning preparation for n9. On 640 prefer the measured two-pair grid with ordinary centered buttons if the marker prevents full captions. Retain compact primitive buttons on 256 and 360, with consistent leading inset, complete accessible names and no special treatment of n13. | menu_link is only a fit where its fixed 48 px row, leading 24 px symbol, 10 px marker and horizontal insets leave enough label width. It uses a nonwrapping ellipsized label, a transparent normal surface and a separate overlay hit button. Five such rows would consume at least 240 px before gaps, losing the successful micro layout and likely the round layout. Proposal 2: stack · accept | Job workflow, Readings and controls | Place all five peers in one uniformly spaced layout instead of a separately inset fifth block. On 800 and 640 trial two equal pairs with a final full-width link, fitting the longest common caption and icons before adopting the grid. Keep a consistent inline style on short rows, and remove selective sizing pins that cause differing visual weights. | Uses the wide panel for a fully visible fifth target instead of promoting Job workflow through mismatched type. Proposal 3: scroll_area · accept | All tasks body | Keep a single vertical fill viewport with a clear trailing affordance when the measured links overflow; make every focused link fully reveal above the shell and keep no internal button scrollbar. | Supports long translations and usable physical targets rather than forcing tiny menu rows or arbitrary pagination. Checks/uncertainties: Count five complete hit targets against the current 800/640 first folds. Check that the final full-width choice has the same visual weight as the other four and that page-wide fitting accounts for all captions, not only the selectively pinned ones. | Check 360 top/bottom chords, 144p accessible hits, long translated Motion and coordinates and Readings and controls, mirrored placement and normal/focused contrast. | Use swipe, wheel, arrows, encoder, joystick and two buttons to reveal and open the final item. Verify ordered pushes to turning-preflight.yaml, workflow.yaml, health.yaml, coordinate-center.yaml and overview.yaml. Preserve both callers' focus and scroll, history Back and Stop navigation. | The excerpts do not show the existing container rules responsible for the indentation or whether a measured menu_link trial improves the grid. Native marker and accessibility behavior are unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/workspace-guide.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/workspace-guide.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/workspace-guide.yaml 7 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/workspace-guide.yaml 6 10.7 x 3.7

### Historical comparison or proposal — panel-random-check.html #s24
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s24). Historic evidence; reconcile actual current revision before acting.

Workspace guide: Detail · 418 pixels changed (0.18%) A list icon replaces tools in the heading, suggesting a directory of topics.

### Existing Markdown review (recorded at earlier revision) — workspace-guide.md
Source: [workspace-guide.md](../../../docs/research/screen-reviews/lathe/workspace-guide.md). Historic evidence; reconcile actual current revision before acting.

# Workspace guide The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `4ef3ab6ff3f3062bbbd82e0cfe3b7f8a1f08cae5438003871ff76e2489c279b4` | [Reviewed frame](../universal-large/workspace-guide.md) | Historical compact Lathe browser replay JPEG SHA-256 `65b1f83ad5972b6ff424afdbdc40f7bb093da76af4f6d23414a03353e8ce408b`. Opening guidance and two destinations fit. Historical desktop Lathe browser replay JPEG SHA-256 `64ca6ae3e8a9f38a116f25fbdfb9eaa2d92ef6b91025cd3b387c4e94bd0cae6b`. The guidance card and seven destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R21 R21-S14 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 fba530a1fdfb8cd05d4acf0145562702742b0052b8a78f9386d165f84518707b. R21-S14-F3: All tasks.; R21-S14-F8: All tasks.. See docs/research/shift-notes.html#ref-R21-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S16 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 fba530a1fdfb8cd05d4acf0145562702742b0052b8a78f9386d165f84518707b. R22-S16-F3: All tasks.; R22-S16-F10: All tasks.. See docs/research/shift-notes.html#ref-R22-S16, exact trace and actual capture. No production change or physical qualification.
