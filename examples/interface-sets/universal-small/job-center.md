# Job workflow — screen design history

**Source:** [job-center.yaml](job-center.yaml) · ID `universal-small-job-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `06c1ca45fc78286d00f29e7128a1952db69179d8b4013af94e0697808c54e44b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for the job lifecycle (files, review, running job, cancel, recovery).

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `navigate` (42), `container` (36), `back` (7), `text` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Job workflow`, `Choose file`, `Choose file and return`, `Review job`, `Current job`, `Review cancellation`, `Job recovery`, `Back`, `Stop`, `Review cancel`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 27}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 29}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Job workflow] Job workflow

Outgoing authored navigation targets (sample): `jobs.yaml`, `job-review.yaml`, `job.yaml`, `cancel-confirm.yaml`, `job-recovery.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+726/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1770/−196).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+50/−476).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+33/−33).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+46/−15).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+131/−105).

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

Catalogue case 403. This is a conditional destination menu, not an ordered job procedure. At 800×480 the three centered, roughly 136 px tall strips are easy to acquire but inefficient. At 360 the three approximately 46 px rows occupy only the upper part of the body. At 256×144 all three fit, with inconsistent alignment; at 640×172 the first two share a row above a disproportionately wide Recovery tile. Neither Review job nor Review cancellation is evidenced in the renders. The three unconditional links rule out a singleton bypass. Neither a wizard nor progress_steps represents these independent routes; static button_group items cannot reproduce their live visibility. Proposal 1: status_bar · revise | Job workflow | Use a small text-variant status_bar with a region label and bindings.text on 800 and where measured space permits on round. Use a compact existing text line or combine short reported status with the stable title on short roots. Map the actual state vocabulary, including idle and requested transitions; distinguish selected without a path and unknown or stale reports. Do not change route guards. | A permanent extra 22 px minimum status_bar is a significant cost on 144p, and its small text is micro-sized. A job-state string alone does not establish freshness or file identity. Proposal 2: stack · accept | Choose file / Current job / Job recovery | Use two equal peers in the first wide row and a remaining full-width row for three actions; use two equal rows when a fourth becomes visible, retaining logical order and distinguishing cancellation review. For 360 center the complete short action group vertically and grow actual rows equally; for 144p and 640×172 align icon/caption units consistently and refit page-wide text. | Reduces the 800×480 oversized strips and round blank band while retaining all labels rather than hiding options. Proposal 3: scroll_area · revise | Review cancellation / Job recovery | Use the existing scroll owner if present; otherwise one labeled vertical scroll_area for overflowing roots, with measured row minima and a clear trailing cue or fade:false where necessary. Keep the centered growing arrangement for short lists and start overflowing content at the top. Reserve the existing exit shell. | A fill scroll_area expands to an unshrinking content column; it does not itself distribute surplus height among menu rows. Its default 20 px fade can cover the last target. Checks/uncertainties: Compare all four geometries with idle, selected with and without a path, running, paused, suspended, pause_requested, resume_requested, failed and unknown reports. Check row reflow and focus when eligibility changes. | Verify jobs.yaml receives file_mode pick; review, current job, cancellation review and recovery only push their respective destinations. Stop pushes stop.yaml; Back pops once. | Check touch drag versus activation, keyboard, encoder, directional and two-button traversal, offscreen reveal, return and resizing with retained context. | Only the simulated three-link state is visible. Parent sizing, freshness policy, runtime-supplied Home and the effective scroll owner are not fully shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/job-center.yaml 7 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/job-center.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/job-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/job-center.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — job-center.md
Source: [job-center.md](../../../docs/research/screen-reviews/universal-small/job-center.md). Historic evidence; reconcile actual current revision before acting.

# Job lifecycle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c5813b5e2fde0e80ad3110179d7648e0d82e6b8ab8c7d833eb09cbb7dc833da9`). All six destinations fit above the footer, including Recover after interruption. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `cfcf1aad9b3f246c8e2759e9d7c26c9b9c134106d8e4c1989c306ae2dbbeed64` for universal-small. All six job links fit in the full-width body, with Back and Stop in the fixed footer. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `246c50cac0ae5284de0074e0ab77e8c6f079cf358fc6f7f3a05cb5b8eac91d8a` for universal-small. The first four job links fit. Cancel is clipped at the lower scroll edge above the visible fixed Back and Stop actions. No control was activated. The [current job workflow evidence](../inventory/job-workflows.md#job-guides-and-workflow-menu) records the shared repair, applicable consumer checks and remaining verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
