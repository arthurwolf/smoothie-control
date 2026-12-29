# Milling preparation — screen design history

**Source:** [milling-preflight.yaml](milling-preflight.yaml) · ID `universal-milling-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0939457e813ae9e5574aed70159b9fa3ecf8ec94a3b578e0bedc4bd33a15609f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a milling or routing job, covering homing, origin, tool and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `navigate` (40), `container` (36), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Milling preparation`, `Machine type not detected`, `Detect machine`, `Reference`, `Select work system`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Mill prep`, `Milling prep`, `Work system`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation
- Machine dashboard > [Tasks] Choose operation > [Milling / routing] Milling preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Milling preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1530/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2578/−675).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+302/−2062).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−18).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+31/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+354/−45).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: for f in ('examples/shared-screens/machine-v1/common/z-offset.yaml','examples/interface-sets/cnc/probe.yaml','examples/interface-sets/universal/milling-preflight.yaml','examples/interface-sets/universal/operation-center.yaml'):
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ## examples/interface-sets/universal/milling-preflight.yaml [('smoothie:button-fit', 'page')]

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

Catalogue case 487. The current milling launcher has three visible destinations. At 800×480 Reference alone has its icon stacked while the two other rows are inline. The 360 list is already balanced with centered stacked symbols. At 256×144 all three fit, and on 640×172 a small centered Reference sits beside a left-aligned Work system above a very wide Choose file strip. These are navigation routes, not an ordered procedure; historical homing dropdown/multiselect proposals or a preparation wizard would change the decision. The screen notes mention tools but provide no tool action here. Proposal 1: alert · revise | prepare-machine-unknown / prepare-detect | Use a short loading, unavailable or failed-profile reason under the existing guard with one nonclosable alert and events.action pushing discovery.yaml only where its 16-character limit and expanded action hit are adequate. Otherwise retain the existing full-sized Detect machine button beside the reason, with no duplicate action and no automatic query. | The non-ready predicate covers unknown, loading and error, and the small alert's action is below the message with a caption-sized text role. Replacing a separate button does not guarantee equivalent usability. Proposal 2: panel · accept | Reference / Select work system / Choose file | Use a plain growing action panel. On 640×172 try three equal-width, centered actions in one row with Work system as the compact label; preserve the right rail. Use the three existing vertical peers on 360 and 256. At 800 use the available height for equivalent full hits, not a special Reference treatment. | Makes all three routes equally legible and removes the oversized file strip on the bar. Proposal 3: stack · accept | n6 / n7 / n8 | Group the buttons with equal growth, basis zero and consistent gaps. Remeasure Reference's pinned font/icon with page peers; use common inline placement in short rows and centered stacked placement where all fit. Keep homing, work-offset and controller-files(file_mode:pick) pushes intact. | Distinguishes the tasks by symbol and name rather than accidental typography. Proposal 4: scroll_area · accept | Milling preparation | Use a single body viewport when the detection warning or translated rows overflow, retaining fixed exits and focus reveal. | Avoids dropping the last file action or shrinking targets during profile detection. Checks/uncertainties: Compare the 640 three-peer trial with the 2+1 baseline, especially Work system translations, longest label, icon clearance and actual tile heights. Preserve 360 chords, 256 usable hits and stable bar rails; measure the 800 Reference override against common page sizing. | Exercise every entry path, unknown/error/ready profile transitions, and Back after detection. Verify the original cnc:session_id:connection_epoch visit write and trigger without marking readiness complete. | Check touch, wheel, keyboard, joystick, rotary and two-button traversal through Choose file when content overflows. Restore focus/offset on Back and resize without moving the surrounding shell. | Verify Reference opens shared homing, work-system opens shared work-offset, file picker receives file_mode:pick and Stop opens its confirmation; none should home, zero or start on navigation. | The reason for the absent tool destination and the non-ready branch's rendered height are not established. A three-column bar needs measurement, not an assumption that it improves the existing usable targets.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/milling-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/milling-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/milling-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #milling-preflight-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#milling-preflight-0-4). Historic evidence; reconcile actual current revision before acting.

Give the coordinate step room to breathe: Stop · 124 × 18 → 124 × 24 px Milling preparation is a three-way choice between referencing, setting work coordinates and selecting a program. Keep Back and Stop immediately accessible. On the narrow portrait bar, stack the icons and use smaller labels to address the visibly truncated coordinate name. On the landscape bar, center the three action groups within their existing rows while retaining the exit rail. Give the shortest panel a clearer title gap and taller exits. Add separation on the compact square and unpictured compact round layouts. On Universal Large, center the machine state and pair Progress with its reading horizontally to reclaim space for navigation. Preserve the clean standard panels and full-size round layout. The narrow label fit, unpictured roots and larger resolutions need rendered verification. Check the missing title symbols on narrow portrait and compact round, physical hint overlap on round Stop, and rail continuity with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No wording, bindings, routes or safety behavior changed.

### Historical comparison or proposal — astra-screen-design.html #milling-preflight-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#milling-preflight-0-3). Historic evidence; reconcile actual current revision before acting.

Give the coordinate step room to breathe: Layout changes · icon stack, text role Milling preparation is a three-way choice between referencing, setting work coordinates and selecting a program. Keep Back and Stop immediately accessible. On the narrow portrait bar, stack the icons and use smaller labels to address the visibly truncated coordinate name. On the landscape bar, center the three action groups within their existing rows while retaining the exit rail. Give the shortest panel a clearer title gap and taller exits. Add separation on the compact square and unpictured compact round layouts. On Universal Large, center the machine state and pair Progress with its reading horizontally to reclaim space for navigation. Preserve the clean standard panels and full-size round layout. The narrow label fit, unpictured roots and larger resolutions need rendered verification. Check the missing title symbols on narrow portrait and compact round, physical hint overlap on round Stop, and rail continuity with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No wording, bindings, routes or safety behavior changed.

### Existing Markdown review (recorded at earlier revision) — milling-preflight.md
Source: [milling-preflight.md](../../../docs/research/screen-reviews/universal/milling-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Milling preflight Source is `examples/interface-sets/universal/milling-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `385c1648421c3a61cb23386953eaafe3acc05c54c3050fea46d1b8c2d6f79775`). Setup and Workholding fit. Reference begins at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `eb8ee7d3780c0791210feebc2f3aed8a9dbfce6191f257aac60dae312f99cedb`. Historical title repeats. The workholding step fits. Historical desktop Universal browser replay JPEG SHA-256 `bd2e1fb52fb4d1ce5ddc0f3b697e41c4211cab59eec81f4c73a27ef6c0d56411`. Three preparation cards and four related destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R24 astra-486-3: isolated comparison
Only existing presentation properties: alignment, icon stacking, text role and named font/icon pins. Exact ordered nodes, layouts, events, targets, arguments, bindings, guards, labels and other values unchanged. Not navigation or complete proposal qualification. 3/3 matching static pairs. Pixel-identical before/after: the fitted renderer already used the same layout. Neutral evidence, not a new visual improvement. Reference now matches other centered stacks, but all captions/icons are too small for the large areas; reject as a final fit improvement. Reference matches the inline work-system and file choices. Full text visible without changing layout or route. No production change or workflow approval. Baseline `0939457e813ae9e5574aed70159b9fa3ecf8ec94a3b578e0bedc4bd33a15609f`; draft `6b90e6802cabb2ca09b1ab4a4fadc7c8b558ce8f7b8ce2fd3cc342913a5dbd3d`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r24-astra-486-3).
