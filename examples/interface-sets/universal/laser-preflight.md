# Laser preparation — screen design history

**Source:** [laser-preflight.yaml](laser-preflight.yaml) · ID `universal-laser-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0e1911a388c29bd38b96f39e5829207dd8c799d5a59b927382ca3e260daf3c69` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a laser job, covering material, focus, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `navigate` (40), `container` (36), `text` (16), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Laser preparation`, `Machine type not detected`, `Detect machine`, `Enclosure status`, `Focus`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Laser prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Laser preparation
- Machine dashboard > [Tasks] Choose operation > [Laser] Laser preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Laser preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `laser-material.yaml`, `laser-focus.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1536/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2587/−674).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+294/−2052).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+24/−21).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−15).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+353/−49).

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

Catalogue case 482. Three equal centered strips on 800×480 already communicate Enclosure status, Focus and Choose file. At 360 and 256×144 Focus is conspicuously lighter than the adjacent labels. The 640×172 upper pair and full-width file strip are very small and left-aligned relative to their surfaces. This is an independent task launcher with a last_preparation visit write, not proof of readiness. A historical wizard, checkboxes or progress steps would invent preparation completion. Neither the enclosure nor focus route authorizes a test fire. Proposal 1: alert · revise | prepare-machine-unknown / prepare-detect | Use one status-specific, nonclosable small warning with events.action pushing discovery.yaml where the 16-character action limit and touch bounds allow. Retain the separately sized Detect machine button when compact fit or localization requires it. Keep the existing laser flags independent of detection and preserve file selection. | The warning supports one action, but it lays that action below the message rather than alongside it. Small alerts do not guarantee a full-sized action, and non-ready may mean waiting or a read error. Proposal 2: panel · revise | n6–n8 | Preserve good roots; collapse the whole filtered pair where appropriate, and center a bounded file-only destination. Consider bypass only at an audited stable entry that faithfully preserves the existing visit write, meaningful explanation and Back history. Use a single scrolling body if detection plus translations overflow. | The demonstrated full-width 800 and round rows are already balanced. The two laser-specific links have the same predicate, and a switch to ready nonlaser leaves a session-owning file-only route rather than an automatically disposable page. Proposal 3: stack · revise | Enclosure status / Focus / Choose file | Use two measured row stacks at 640 with equal row heights and centered button contents, maintaining the full-width picker below. Refit Focus with all eligible peers on round and micro, adjusting only offending pins and roles. Retain the enclosure and focus destination symbols and full accessible names. | A stack controls sibling placement, not the drawing of each button's icon and caption; physical fit also depends on the pinned Focus extensions. Checks/uncertainties: Check ready laser, hybrid, ready-other, loading, error and unknown profiles via every caller and after a profile change. Preserve laser:session_id:connection_epoch as visit context only. | Verify laser-material.yaml, laser-focus.yaml and shared controller-files.yaml with file_mode:pick; no fire, profile mutation or job start on entry or navigation. | Measure all four layouts, long captions, touch, arrows, rotary, joystick, two-button traversal and Back restoration. | The source of the light Focus typography, non-ready geometry, singleton lifecycle semantics and actual discovery action hit size are not shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/laser-preflight.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/laser-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/laser-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #laser-preflight-0-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-preflight-0-7). Historic evidence; reconcile actual current revision before acting.

Three preparation stations and a compact job readout: Material / enclosure · 260 × 76 → 312 × 76 px Make Material / enclosure, Focus and Artwork read as three equally important preparation steps. Center their icon-label groups on spacious tiles, stacking icons on the exceptionally tall portrait bar to recover horizontal room for the longest label. On the 640 × 172 bar, give the longer first action more width and center Artwork across the second row while preserving the exit rail. On Universal Large, place the progress value alongside its percentage label and tighten the status groups to reveal more navigation without shrinking the preparation actions. Keep the filename on its own line. Preserve the compact 144p layout and round layouts where edge clearance and physical hints constrain alignment. The unpictured short rectangular variant receives only the wider first action and centered Artwork. The unpictured small round variant remains unchanged pending evidence of label clearance and the missing title symbol. The narrow portrait title also lacks a symbol, which presentation edits cannot add. Verify the unpictured Large fallback, long filenames, populated states, focus reveal and rail movement with companion frames. Check Universal Large eligibility against the requested above-800 × 600 threshold separately. No selector, binding, route or safety behavior changes.

### Historical comparison or proposal — astra-screen-design.html #laser-preflight-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-preflight-0-3). Historic evidence; reconcile actual current revision before acting.

Three preparation stations and a compact job readout: Layout changes · icon stack, text align Make Material / enclosure, Focus and Artwork read as three equally important preparation steps. Center their icon-label groups on spacious tiles, stacking icons on the exceptionally tall portrait bar to recover horizontal room for the longest label. On the 640 × 172 bar, give the longer first action more width and center Artwork across the second row while preserving the exit rail. On Universal Large, place the progress value alongside its percentage label and tighten the status groups to reveal more navigation without shrinking the preparation actions. Keep the filename on its own line. Preserve the compact 144p layout and round layouts where edge clearance and physical hints constrain alignment. The unpictured short rectangular variant receives only the wider first action and centered Artwork. The unpictured small round variant remains unchanged pending evidence of label clearance and the missing title symbol. The narrow portrait title also lacks a symbol, which presentation edits cannot add. Verify the unpictured Large fallback, long filenames, populated states, focus reveal and rail movement with companion frames. Check Universal Large eligibility against the requested above-800 × 600 threshold separately. No selector, binding, route or safety behavior changes.

### Historical comparison or proposal — astra-screen-design.html #laser-preflight-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-preflight-0-0). Historic evidence; reconcile actual current revision before acting.

Three preparation stations and a compact job readout: Layout changes · text align Make Material / enclosure, Focus and Artwork read as three equally important preparation steps. Center their icon-label groups on spacious tiles, stacking icons on the exceptionally tall portrait bar to recover horizontal room for the longest label. On the 640 × 172 bar, give the longer first action more width and center Artwork across the second row while preserving the exit rail. On Universal Large, place the progress value alongside its percentage label and tighten the status groups to reveal more navigation without shrinking the preparation actions. Keep the filename on its own line. Preserve the compact 144p layout and round layouts where edge clearance and physical hints constrain alignment. The unpictured short rectangular variant receives only the wider first action and centered Artwork. The unpictured small round variant remains unchanged pending evidence of label clearance and the missing title symbol. The narrow portrait title also lacks a symbol, which presentation edits cannot add. Verify the unpictured Large fallback, long filenames, populated states, focus reveal and rail movement with companion frames. Check Universal Large eligibility against the requested above-800 × 600 threshold separately. No selector, binding, route or safety behavior changes.

### Existing Markdown review (recorded at earlier revision) — laser-preflight.md
Source: [laser-preflight.md](../../../docs/research/screen-reviews/universal/laser-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Laser preflight Source is `examples/interface-sets/universal/laser-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `8eda9922fd033f3848a457927eb8b6ae4c8c883fde42a8b72f49b6a3fcc9dc41`). The initial preparation and Material cards fit. Enclosure starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `a3d9938977fb62b73918be28877ee24ef429198c287740bea4d4eee6cabaa234`. Historical heading repeats. The material step fits. Historical desktop Universal browser replay JPEG SHA-256 `89e2cdfa632e833901b720fb15a9daf0c35588ff1c6fd6f1ea3c6954a7138a5e`. Three preparation cards and four related actions fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
