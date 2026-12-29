# Tune job — screen design history

**Source:** [tune.yaml](tune.yaml) · ID `universal-small-tune` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f4fe99d75d5291978e83c7486f2d05584bc4b5676064c6c75162673746fb6b49` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Adjust a running job (feed, flow or laser overrides, temperatures, fan, live Z).

- Root kind: `container`.
- Component/node kinds in current source: `button` (91), `navigate` (84), `container` (70), `text` (28), `back` (7), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Tune job`, `Laser power`, `Adjust laser %`, `Presets`, `Flow`, `Adjust flow %`, `Feed`, `Adjust feed %`, `Temperatures`, `Fan`, `Fans`, `Switches`, `Live Z adjustment`, `Back`, `Stop`, `Tune`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Tune] Tune job
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Tune] Tune job

Outgoing authored navigation targets (sample): `override-adjust.yaml`, `override-presets.yaml`, `temperature.yaml`, `fan.yaml`, `fans.yaml`, `switches.yaml`, `babystep.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [extensions.md](extensions.md), [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4083/−440).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+255/−980).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+379/−315).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+115/−139).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+22/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+64/−64).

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

Catalogue case 455. At 800×480 the Laser power, Flow and Feed groups already exist visually, but Edit and Presets merge into each white surface. The 360 and 256×144 views legitimately show the start of overflow; the short bar exposes the Feed heading without its actions. These are navigation links rather than direct overrides. The historical Tune slider, knob and bottom-sheet proposals conflict with the current dedicated exact editor and preset routes. Live Z is separately guarded; it is not a generic Z jog. The laser label and speed argument need verification before calling this power. Proposal 1: card · revise | Laser power | Retain the original whole-group visibility, use small-padding filled cards only where the existing surface needs replacement and place a key_value and stretch row of explicitly bordered buttons in children. Give Edit and Presets equal grow and zero basis with measured minima, full target-specific accessible names and original push arguments. Verify speed semantics before naming the laser parameter; never substitute feed. | Card styling alone leaves child buttons visually merged. Its title is static and its actions slot naturally right-aligns rather than evenly distributing two actions. Compact roots may already have a tighter grouping. Proposal 2: key_value · accept | n19 | Use one inline foreground reading per override with its stable parameter name and a bound percentage only for a verified known non-null percentage observation. Display Stale or No reading otherwise; keep Edit reachable under existing eligibility. Remove the repeated parameter from the visual action caption but retain full accessible action identity. | Shows actual values independently of editing, and stops long changing numbers pushing Presets off a small row. Proposal 3: panel · revise | Temperatures | At 800 compare a plain row with two measured columns and one vertical overflow owner against the existing six-row view. At 640 trial the split only if it reveals more complete actionable groups; otherwise keep the continuous single column. Preserve all individual profile guards and mutually exclusive fan branches, fit all peers together and keep the fixed shell. | A row panel's main-axis overflow is horizontal; it does not automatically provide two usable, vertically scrolling columns. At 640×172 an extra card line and padding can defeat the proposed benefit. Proposal 4: scroll_area · accept | Feed | Use one continuous vertical fill viewport for overflowing content, with visible affordance and no same-axis nesting. Keep header and Back/Home/Stop fixed. Retain independent stable focus and scroll for the resolved route and last parameter. | Ensures Feed and Live Z remain reachable without reducing touch height to fit every row. Checks/uncertainties: Check speed, feed and flow independently with primary profile flags off/on, hybrid, ordinary lathe and no optional peripherals. Trace the selected variant's typed actions because n9/n14/n19 can identify different controls. | Verify reported zero, fractional and stale readings, target units and accessible identity for every Presets action. No draft or request should change on navigation. | Traverse to Feed, Switches and Live Z with swipe, wheel and physical focus, then return, resize and check retained draft/offset. Inspect contrast without focus and measure button separation. | The fixture shows no valid overrides. The speed-to-laser mapping, incoming editor context, actual scroll behavior and populated multiple-fan branch are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/tune.yaml 10 33.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/tune.yaml 11 23.3 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/tune.yaml 12 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/tune.yaml 8 9.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/tune.yaml 8 52.4 x 3.8

### Historical comparison or proposal — screen-layout-trials.html #trial9
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#trial9). Historic evidence; reconcile actual current revision before acting.

Tune job: My assessment Good keep. Larger type hides Edit on several rows. Reading the action matters more here than increasing the size of the percentage. Kilo Image 1 preserves complete caption/value pairs with readable “Edit” after Laser, Flow, and Feed; image 2 truncates them to “E…” and “…”, losing useful words.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../docs/research/screen-reviews/universal-small/tune.md). Historic evidence; reconcile actual current revision before acting.

# Tune Historical round browser first frame at 360×360 with the synthetic profile (JPEG `de917decfca5e99548e8544e269513d8feae5ff645b0f84c12c9a189f86415a7`). The historical frame repeats feed, laser and extrusion labels. See the current label repair in [Shared causes](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `deee645ddb9298d85fb513b84cf7118ced520baf02fb74e2101441e6a080d8c3` for universal-small. The historical menu repeats captions for different destinations. See the [shared Running adjustments repair](../cnc/tune.md). The fixed footer fits. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `9ed2e9b9886a32c6fd14b3e7b4c526e5981c3b09e29c9792037ab1c96a34349b` for universal-small. The running adjustments menu repeats labels in its historical capture. The next route starts at the scroll edge above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
