# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `cnc-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a1fc1866e8435e36ba1f8d9162a5f1fc954b134f05c13b3a37fbb5895106e9c4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Check the selected file and machine readiness before starting the job.

- Root kind: `container`.
- Component/node kinds in current source: `text` (74), `button` (72), `container` (62), `navigate` (48), `back` (24), `machine_request` (16), `job_start` (8), `refresh_status` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Review job`, `Choose file`, `No file selected`, `Reported job state`, `File selected · verify setup.`, `Machining readiness`, `Reported tool · Unavailable`, `Work system · Unavailable`, `Fixture · Tool · Datum`, `Tool selection`, `Work system`, `Choose another file`, `Current job`, `Refresh`, `Refresh job status`, `Back`.
- Addressable binding references (sample): `(screen.start_path ?? "") != "" ? text(screen.start_path) : "Review job"`, `concat("Reported tool · ", (machine.tool.validity ?? "") == "known" ? text(machine.tool.value ?? "No reading") : "No reading")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- CNC operating modes > [Files] Files > [Review] Review job
- CNC operating modes > [Job] Job > [Review before start] Review job
- CNC operating modes > [Job] Job > [Machining monitor] Machining monitor > [Review before start] Review job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/file-browser.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/motion/coordinate-systems.yaml`, `job.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1158/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+30/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+8/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3427/−375).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+79/−250).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+808/−493).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/interface-sets/cnc/job-review.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 71. At 800×480 Choose file is visible, but No file selected is repeated and Work system meets the scrolling edge. The circle repeats the missing state and displays Fixture · Tool · Datum without actual fixture evidence. The 256×144 title baseline appears cut, and the 640×172 layout puts disabled Start above review context. Existing start_context and start_changed protect a particular selection; the review must never become a direct launch shortcut. A readiness checklist, progress_steps or wizard would imply verified steps the controller does not establish. Proposal 1: empty_state · revise | review-choose-first-file | Use a small no-file instance only for both paths empty and confirmed idle, with action_text: Choose file and conditional events.action preserving the existing new_list push or file_list Back. At 144p retain a compact explicit button and one short no-file state if the expanded block hides job evidence. Keep disabled Start and correction routes. | empty_state's wide padding, centered growth and 44 px minimum action can consume most of 144p. Its action must retain the caller-dependent behavior. Proposal 2: label · revise | n4/n7/n17 | Keep the stable Review job heading, reserving measured line height and retaining rotated text on the bar. Replace filename-only title behavior with separate Reviewed file and, when different, Reported captions above unrestricted character-wrapped mono path text. Remove n17 and generic verify-setup advice; retain actual tool/work reports, explicit blockers and any verified consequential confirmation. | A fixture/tool/datum instruction is a preparation checklist, not observed readiness. A label cannot guarantee full character wrapping or replace rotated text. Proposal 3: key_value · accept | n15/n16 | Use direct foreground value pairs for Reported tool and Work system. Preserve known tool zero, offset integral 1–9 validation and G54–G59.3 mapping. Treat stale separately from No reading. Use compact inline pairs or stacked narrow alternatives. | Improves setup verification without introducing an unreliable readiness score. Proposal 4: panel · accept | Machining readiness | Use a plain stretching panel with two related columns on wide roots, pairing tool and work-system reports with their existing navigation actions. On compact roots show both facts before secondary routes. Reduce passive internal padding before reducing action gaps. Position Start after the review context on short bars while preserving fixed Stop. | Makes the prerequisites easier to inspect before commitment and exposes more complete content. Proposal 5: scroll_area · accept | Choose another file | Use a single vertical viewport for full character-wrapped file identity, readiness and supporting routes, with focus reveal. Keep the Start guard/status and exits outside when practical; never put scrolling inside a button. | Lets physical users inspect all identity and setup details rather than only focus the last action. Proposal 6: alert · accept | n11 | Use a nonclosable local warning/error for selection change, mismatch, unavailable launch or uncertain Start. Evaluate delivery separately from machine readiness so running or nonidle text cannot erase pending/uncertain outcomes. Show pending, not sent and acknowledged distinctly; route correction through existing controls. | Makes blocked and unresolved launches understandable and prevents blind retry. Proposal 7: slide_to_confirm · revise | review-start | Retain the existing explicit guarded Start as baseline. Consider a deliberate second confirmation only after proving context invalidation, permission and physical fallback. If trialing the slide, use a named armed key, timeout and events.confirm only, recheck the complete existing gate and reviewed start_path identity, and discard the armed instance on detour/context change. Do not restore an armed state or offer competing launch paths. | The slide's private position survives an external bind reset, and disabled hides rather than disarms its keys. No lifecycle or input evidence proves safe reset across selection changes, and it adds 56 px plus confirmation complexity. Checks/uncertainties: Simulate both return_to values, selected paths with and without /sd/, controller-only choices, changed path/state/session/epoch, matching and changed local session path, and empty captured context. | Verify pending, uncertain and acknowledged block Start even if other state messages change. Only eligible explicit confirmation can issue job_start with captured screen.start_path; Refresh issues refresh_status only. | Check touch and physical reading of full file identity and offscreen correction routes, return with focus intact, disabled states and fixed exits on all four geometries. | No selected/eligible view or full lifecycle, host authorization or confirmation contract is supplied. The compact title defect needs actual geometry and font inspection.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/job-review.yaml 6 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/job-review.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/job-review.yaml 8 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/job-review.yaml 5 6.9 x 3.7

### Historical comparison or proposal — astra-screen-design.html #job-review-2-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#job-review-2-7). Historic evidence; reconcile actual current revision before acting.

One glance from filename to state: Now fully in view — Reported tool · Unavailable, Reported work system index · 1 Job review should make the reported file, its state and the reason Start is disabled immediately legible, with Back always readable. On wide panels and short landscape bars, put the filename and reported state in one balanced row, giving the filename the flexible space. On 144-pixel displays, reclaim vertical space inside the summary and readiness cards without shrinking controls. On narrow portrait displays, give the state its own line so the label no longer breaks awkwardly beside the value. Use the already legible compact footer typography on both Universal round-capable defaults, where Back and Start visibly split across lines. Keep the existing specialized round footers and unpictured miniature round layouts unchanged. Bring Progress and its value together in the large navigation rail. The horizontal summaries trade some filename width for earlier access to readiness controls, so verify long filenames, unavailable states, conditional file selection and focus reveal. The large panel also shows Idle beside a reported paused job, which needs an observation and refresh consistency check. Request companion destination frames to check rail stability, populated device and alarm fixtures, and a Universal Large size-policy check against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum. Unpictured sizes and states remain unverified.

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../docs/research/screen-reviews/cnc/job-review.md). Historic evidence; reconcile actual current revision before acting.

# CNC Job Review Reviewed the default-theme initial browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact frames are resized to target dimensions from the harness JPEG. Round and landscape were reviewed in scaled previews. Reproduction and exact scene hashes are in the [browser capture matrix](browser-capture-matrix.md). The no-file state and unknown job status are visible. The compact marker intersects the machining-readiness advisory. Round also overlays the bottom visible inspection line. Landscape shows the full checklist and actions. See [shared findings](../shared-causes.md) for round headings and scroll indicator placement. Alternate themes, focus, scrolled and native states remain open where applicable.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R29 astra-70-6: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 3/3 matching static pairs. Start blocker remains fully visible in compact strip with higher text contrast but smaller type; filename truncation remains, readiness gains a little room. Start remains visually disabled. Same blocker fully visible, more compact area exposes reported tool; smaller text may be harder to read. Start still disabled. Neutral strip distinguishes reason from readiness; original already legible. No separate delivery status; keep caution about button-like strip. No production change or workflow approval. Baseline `a1fc1866e8435e36ba1f8d9162a5f1fc954b134f05c13b3a37fbb5895106e9c4`; draft `d207988086bf4727eea3bf7a817f7553da6da05ade69e3cec2f8179eab2bd7c7`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-70-6).

### 2026-12-25 R30 astra-70-2: isolated comparison
Passive path reading only: character wrapping with 3–4 line allowance and existing themed filename role, retaining ellipsis on overflow. Exact original path expressions including reported vs captured distinctions, all guards, labels, title, typed events, node IDs and authored layout retained. No new actions or source provenance semantics; no navigation/production change. 6/6 matching static pairs. The full long Reported path now fits across four lines; File not chosen here stays visible and Start disabled. Readiness lower down now partially clipped. Pixel-identical short-path control: Reported /sd/part.nc remains visible, File not chosen here and disabled Start unchanged. Supplemental. Complete reported path fits in three lines; File not chosen here and disabled Start visible, readiness moves below viewport. Pixel-identical short-path control: Reported /sd/part.nc remains visible, File not chosen here and disabled Start unchanged. Supplemental. Complete reported path fits two lines where original ellipsized; sibling reported state, warning, readiness and exits retained at entry. Good wide candidate. Pixel-identical short-path control: Reported /sd/part.nc remains visible, File not chosen here and disabled Start unchanged. Supplemental. No production change or workflow approval. Baseline `a1fc1866e8435e36ba1f8d9162a5f1fc954b134f05c13b3a37fbb5895106e9c4`; draft `a8bbf12ee1e7db85712bfe0b16b2d121e7b3f53eacc7d21bdbe6b4887d210f7b`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r30-astra-70-2).
