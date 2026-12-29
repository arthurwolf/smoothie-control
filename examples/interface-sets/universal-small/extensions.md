# More controls — screen design history

**Source:** [extensions.yaml](extensions.yaml) · ID `universal-small-extensions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f0099ead8457d82756ae29640088e159e628f211d0816054b2c97e177a6131da` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Catch-all menu of other tasks (status, jobs, preparation, motion, peripherals, tuning, settings).

- Root kind: `container`.
- Component/node kinds in current source: `button` (70), `navigate` (63), `container` (47), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `More controls`, `All tasks`, `Status`, `Files`, `Files on the controller`, `All preparation`, `Motion / offsets`, `Installed peripherals`, `Tune`, `Settings`, `Back`, `Stop`, `Peripherals`, `Tools`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 240}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls
- Machine dashboard > [Hotend] Heater presets > [Available tools] More controls
- Machine dashboard > [Hotend] Heater presets > [Numeric setpoint] Output setpoint > [Available tools] More controls

Outgoing authored navigation targets (sample): `workspace-guide.yaml`, `status.yaml`, `jobs.yaml`, `prepare.yaml`, `motion.yaml`, `peripherals.yaml`, `tune.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (7, not a reachability claim): [fan.md](fan.md), [heater-presets.md](heater-presets.md), [operation-center.md](operation-center.md), [override-adjust.md](override-adjust.md), [override-overview.md](override-overview.md), [override-presets.md](override-presets.md), [preflight-center.md](preflight-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+906/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2641/−422).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+74/−642).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+16/−15).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+38/−20).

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

Catalogue case 393. More controls already exposes eight destinations at every supplied size. The 800×480 and 256×144 layouts use two columns across four rows, and 640×172 uses 3+3+2 between vertical rails. All eight fit in the 360 circle, but Settings is very close to the lower exit controls. The bar has small left-biased contents despite ample tile area. Operators can arrive from an unavailable heater or numeric setpoint; preserving the caller's valid draft is essential. Proposal 1: stack · accept | n6–n13 | Preserve the 2×4 grid on 800 and micro and the 3+3+2 bar grid. Give peers equal growth, a zero basis and usable minimum width; center each bar symbol/name unit and refit the shared text role against the widest translated entry. Use the existing compact Peripherals label where needed. Preserve all eight typed pushes, including variant-specific node IDs. | Improves bar legibility without losing the already complete first view or introducing a submenu. Proposal 2: scroll_area · accept | More controls | Use a single vertical body viewport for genuine overflow between title and persistent exits. On round maintain a visible edge gap after Settings and give the list safe chord insets. Retain full row/cell hit areas instead of shrinking to fit longer text. | Ensures all eight destinations remain reachable when translations exceed the current tight fit. Proposal 3: heading · revise | n4 | Retain the successful header and rotated bar primitive. Review the alternate Tools root and the Available tools entry labels against the actual destinations, then use More controls consistently where it fits. If a header is genuinely deficient, trial a centered h3 heading with the verified destination icon, no subtitle or rule, preserving the full task name and accessible context. | The existing centered heading and four-square symbol already identify More controls in all pictured views. heading expands to a row with a fixed icon size and an optional two-line title; replacing every title is not justified. The alternate Tools title and caller naming inconsistency need route-specific treatment. Checks/uncertainties: Resolve each root's stable IDs, especially the Peripherals entry that changes from n11 to n10. Verify the eight original pushes to workspace-guide.yaml, status.yaml, jobs.yaml, prepare.yaml, motion.yaml, peripherals.yaml, tune.yaml and settings.yaml. | Check the bar's longest translated All preparation and Motion / offsets labels with centered icon-caption groups, common page fitting and physical badge gutters. Preserve the 800 grid's existing legibility and compact Peripherals wording where needed. | Measure round lower chord and Settings clearance, including a long translation that genuinely overflows. Ensure a single scroll owner reveals full focus by keyboard, encoder, joystick and two buttons and a swipe does not activate a destination. | Return from Tune, Settings, heater presets and numeric setpoint with valid draft, selection, focus and scroll restored. No command dispatch or automatic menu selection. | The actual alternate Tools selector, other Available tools callers and physical minimum hit areas are not shown. Historical FAB/extension and speed-dial/Home proposals would conceal existing direct links or overlay them without a unique primary action.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/extensions.yaml 8 22.7 x 6.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/extensions.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/extensions.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/universal-small/extensions.md). Historic evidence; reconcile actual current revision before acting.

# Extended Smoothie controls Historical compact browser first frame at 256×144 (JPEG `33c099d3e781d162d531f5a44c939af75211ac1189de45ef87534c7806349832`). Task library, Status, Jobs and All preparation fit. The old scroll marker crosses the clipped Motion / offsets link; see the [shared scroll-indicator repair](../host/shared-scroll-indicator.md). Historical round browser first frame at 360×360 (JPEG `3598f8de7e059071909519df678bc5074d8f6d61126f0e8fe817c9d9c3649b03`). The heading reduces to “Extended…”. Eight link captions fit through Settings, whose bottom meets the historical marker. Back and Stop remain separately visible. Interaction was not invoked in this capture. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3598f8de7e059071909519df678bc5074d8f6d61126f0e8fe817c9d9c3649b03`). The historical title truncates to Extended…, but the denser layout exposes the destinations through Settings. The remaining destination needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The destination now uses the same More controls title as its navigation link. The matched browser replay serves complete regenerated YAML in the candidate. The complete caption fits at all three sizes. The Marlin round baseline cut off the word controls even with a two-line header. Universal Small used two lines; the new title uses one and reveals Settings in the first round frame. | Browser viewport | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | 256×144 | `eaf567f6c7c9666610ceeb17e7337434aeb688967a3bd6bfb2e9bcbcb5817a90` | `9d9faef9f62670c0a1abc3ec582590cc82903cbb40d34f7724f765db32881428` | | 360×360 round | `2443b209d6a60a7d0fd7c2dc196da5fdb03f81f6c98761e2da3dc4dae66b6cd9` | `89d918c52dee0538ea44a3082bb35f73166f61448ef8457fecd45088cbca7b5f` | | 1280×720 | `9382fd7a1575bf4c55acd604d9665e3f28fae9f0b92441aeb1cab51a97150c49` | `9a9c38a3bb4bb0481dfe4c4f5a699fc1e72df3a3aa0595f48dc4b3f4252d7acb` | ### Historical desktop initial viewport Browser replay JPEG SHA-256 `43cf99c08578b928a8c2b715467d5d04c4acf2f35765a5a46a3133e1d78d8231` for universal-small. All destinations fit. The historical body and footer both offer Stop. See the shared repair in the route note. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
