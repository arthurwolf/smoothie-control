# Focus setup — screen design history

**Source:** [laser-focus.yaml](laser-focus.yaml) · ID `universal-small-laser-focus` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bc025146c798943c332bb0fd831eefc9fec6055571b964542c16ad3f58973f08` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set up laser focus by jogging Z and zeroing it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `navigate` (66), `container` (24), `text` (12), `back` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Focus setup`, `Autofocus and framing unavailable`, `Jog focus Z`, `Set G54 Z origin…`, `Set G55 Z origin…`, `Set G56 Z origin…`, `Set G57 Z origin…`, `Set G58 Z origin…`, `Set G59 Z origin…`, `Set G59.1 Z origin…`, `Set G59.2 Z origin…`, `Set G59.3 Z origin…`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup
- Machine dashboard > [Files] Files > [Review] Review job > [Focus / origin] Laser setup > [Focus / Z] Focus setup

Outgoing authored navigation targets (sample): `jog-axis.yaml`, `zero-confirm.yaml`, `zero-work-origin.yaml`, `zero-g59-1.yaml`, `zero-g59-2.yaml`, `zero-g59-3.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [laser-preflight.md](laser-preflight.md), [laser-setup.md](laser-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1065/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2409/−255).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+204/−2257).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+44/−38).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+17/−10).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1931/−266).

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

Catalogue case 409. The four samples show a manual Jog focus Z link and an automation-unavailable message, with no origin link. At 800×480 the 96 px action is followed by a large empty body; at 360 the action is near the upper chord, while 256×144 and 640×172 leave useful space below it. The missing origin route is more consequential than the blank space. The source allows one of nine origin destinations independently of the axis-presence test. This is a setup/navigation screen, not an embedded z_control, a hold-to-fire workflow or evidence that autofocus exists. Proposal 1: key_value · accept | Set G54 Z origin… / Set G59.3 Z origin… | Add an Active frame pair immediately before the applicable origin route, bound to the original known integral work_offset mapping 1–9. Use inline on rectangles and stacked in the round safe area. Keep all nine existing target and scope/system arguments unchanged. | Lets the operator identify the frame that would be affected before entering confirmation, rather than guessing from a missing link. Proposal 2: alert · revise | Autofocus and framing unavailable | Insert a titleless small warning alert with closable:false only where the invalid frame prevents identifying the origin route, using Stale where the source reports it. Keep the separate automation fact and the eligible Z link. On 144p use concise wrapping text if the alert's 36 px minimum plus padding prevents a usable target. | An unknown work system is not equivalent to unavailable autofocus, and an alert must not replace the useful automation limitation. Missing and stale frames need distinguishable evidence. Proposal 3: label · revise | n6 / Jog focus Z | Use a short neutral label for unavailable automation after the actionable task. Distinguish a confirmed absent mapping from waiting or missing Z telemetry. Preserve the original mapped existence predicate for n7 and its push to jog-axis.yaml with axis z only. Do not introduce an entry argument or an immediate motion action. | A failed lookup in machine.axes does not prove that Z is not configured. The reported profile and position evidence must be evaluated independently. Proposal 4: stack · accept | Jog focus Z | Center the compact status/action group when it fits; stretch and grow only visible actions with a consistent inset and gap. At 800 and 640 trial two balanced peers for jog and origin when both captions fit. Keep one-column layout on 360 and 144p, with overflow from the top if needed. | Uses the blank space more effectively while preserving a meaningful one-link fallback and its missing-frame explanation. Proposal 5: empty_state · accept | Focus setup | For a genuinely empty filtered task region, show a centered small empty state explaining the unavailable Z/manual origin context, while retaining Focus setup and existing exits. Do not auto-follow the remaining jog link when frame information is meaningful. | Replaces an otherwise inexplicable blank area without introducing new commands. Checks/uncertainties: Test valid integral work_offset values 1–9, stale, null, fractional and out-of-range values with and without a mapped Z. Verify exactly one eligible origin link: G54 uses zero-confirm.yaml, G55–G59 use zero-work-origin.yaml with system, and G59.1–G59.3 retain their individual aliases, all with scope z. | Check frame changes while focused and on return from jogging. Require review at the destination if controlling context changes; no zero or jog request here. | Compare one/two/zero-target layouts, full G59.3 caption, 360 chords, 144p and bar exits, touch, encoder, directional, keyboard and two-button access. Back must restore the actual caller. | The shown missing frame may be a fixture limitation. No valid-offset views or destination confirmation contracts are supplied. The historical laser-focus hold_button proposal is incompatible with the available task and safety evidence.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/laser-focus.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/laser-focus.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/laser-focus.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/laser-focus.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/laser-focus.yaml 2 53.6 x 3.8

### Historical comparison or proposal — screen-layout-trials.html #trial7
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#trial7). Historic evidence; reconcile actual current revision before acting.

Focus setup: My assessment Missed improvement. Labels keeps both long rows left aligned and makes the action text substantially larger at both sizes. The availability note remains visible. Kilo The left-aligned 'Jog focus Z' row scans better as a list than the centered tile layout, and no version adds missing values or improves legibility.

### Existing Markdown review (recorded at earlier revision) — laser-focus.md
Source: [laser-focus.md](../../../docs/research/screen-reviews/universal-small/laser-focus.md). Historic evidence; reconcile actual current revision before acting.

# Laser focus Source is `examples/interface-sets/universal-small/laser-focus.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `f3bff8e8a85d0b57be4433c326e9997bffca1712686e359b8d2ea55959b4df11`). Both links, the disabled control and the unavailable routine explanation fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview. The two manual setup actions and the automatic-focus limitation are visible in the initial overview. This records the capability-limited state. No control was activated. JPEG SHA-256 `0b96df6d53735c547facc0bd7db559b3d7d0c8e18a0b5d5aeb03a21c31d23272`. ## Historical compact controls batch 4 256×144 engine viewport, 384×216 retained image, synthetic fixture. Byte-identical to the [inspected initial frame](../universal-large/laser-focus.md#historical-compact-controls-batch-4). No control was activated. JPEG SHA-256 `a77f266a3f2d1526871314a810be15a17b7fc4ebed29e2ccac814c354ee53cea`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-408-3: isolated comparison
Shorten passive status; preserve the same unavailable functions and all existing guarded controls. 3/3 matching static pairs. Both versions fit in one line. Slash saves little; existing Jog focus Z route remains as before. Prefer plain-language original. Both fit; no row saved. Short slash is less natural than and. No material gain, so retain original wording; separate actual telemetry conditions remain untested. No production change or workflow approval. Baseline `bc025146c798943c332bb0fd831eefc9fec6055571b964542c16ad3f58973f08`; draft `874955ed8dda3424b6e5c8906e7509605fa5bf248bcd722afbcfdf1ee3986cf3`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-408-3).

### 2026-12-25 R17 astra-408-4: isolated comparison
Center the short group at default, round and bar sizes; keep a single column in this slice and retain all guard conditions. 3/3 matching static pairs. Centered short group preserves original note and action. No second route is eligible in this fixture. Centering brings the current action into the middle beside the rail. Font remains small; no new capability or route. Current visible action remains left-aligned inside the tall centered group; no interaction proof or current-frame alternative shown. No production change or workflow approval. Baseline `bc025146c798943c332bb0fd831eefc9fec6055571b964542c16ad3f58973f08`; draft `ac2ec7f766d5773c33d8894f7543233d3b9268971394f0cf04b708fae422dfe8`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-408-4).
