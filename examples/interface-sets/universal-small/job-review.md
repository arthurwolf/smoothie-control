# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `universal-small-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7a7b6b3617a913855d0d99d44bcb38ef276956dba6642a3909d763d29266c497` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Check the selected file and machine readiness before starting the job.

- Root kind: `container`.
- Component/node kinds in current source: `text` (163), `button` (119), `navigate` (98), `container` (90), `back` (21), `machine_request` (14), `job_start` (7), `refresh_status` (7), `status_led` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Review job`, `Choose file`, `No file selected`, `Reported job state`, `File selected · verify setup.`, `Print readiness`, `Surface · Material · Heat`, `Thermal controls`, `Print monitor`, `Machining readiness`, `Reported tool · Unavailable`, `Work system · Unavailable`, `Fixture · Tool · Datum`, `Tool selection`, `Work system`, `Laser readiness`.
- Addressable binding references (sample): `(screen.start_path ?? "") != "" ? text(screen.start_path) : "Review job"`, `concat("Reported tool · ", (machine.tool.validity ?? "") == "known" ? text(machine.tool.value ?? "No reading") : "No reading")`, `(machine.door ?? "") == "open"`, `concat("Reported door · ", text(machine.door ?? "No reading"))`.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Machine dashboard > [Files] Files > [Review] Review job
- Machine dashboard > [Job] Job > [Review before start] Review job
- Machine dashboard > [Job] Job > [Turning monitor] Turning monitor > [Review before start] Review job

Outgoing authored navigation targets (sample): `jobs.yaml`, `temperature.yaml`, `run-printer.yaml`, `tools.yaml`, `coordinate-systems.yaml`, `laser-material.yaml`, `laser-setup.yaml`, `media.yaml`, `pen.yaml`, `turning.yaml`, `job.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job-center.md](job-center.md), [job.md](job.md), [jobs.md](jobs.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2538/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+48/−15).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+8/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3977/−873).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+99/−348).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+6/−6).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+43/−29).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+46/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4168/−5463).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d=yaml.load(open('examples/interface-sets/universal-small/job-review.yaml'),yaml.CSafeLoader)

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 405. The simulated no-file view duplicates its status on 800×480 and 360; 256×144 appears to cut the lower part of the title and shows little more than Choose file and the state before the scrolling boundary. The 640×172 root puts disabled Start above the evidence and uses a rotated title. The clipped lower readiness content is not itself a defect if focus reveals it. The important issue is whether the operator sees the captured file, current report, blocker and request outcome before commitment. The visible collection of different process groups needs a populated hybrid fixture. Checklists, wizard stages and visit-based completion indicators would misrepresent readiness. Proposal 1: heading · accept | Review job | Keep the task title and review symbol stable. Move screen.start_path out of the one-line title into the review body. Check the 144p title's measured line box and top inset; retain the rotated short-bar heading. | Avoids losing both orientation and a filename suffix to ellipsis. Proposal 2: empty_state · revise | review-choose-first-file | Use a small empty_state with action_text Choose file and events.action only for genuinely idle, empty, unchanged review on roomy roots. On micro retain review-choose-first-file and one concise empty line. Preserve new_list pick push versus file_list Back, and retain independent job and outstanding delivery facts. | empty_state adds wide padding, an 8 px gap and a minimum 44 px action. It will not necessarily free space on 144p. An absent path during an active or changed review is not an idle empty state. Proposal 3: label · revise | n7 / n11 | Use label for literal Reviewed file and Reported file captions only, then wrap:char mono text with the existing captured and reported paths independently. Preserve start_context, sticky start_changed and normalized session comparison. Separate request delivery from machine state, including acknowledged but not observed. | The display label is capped at 120 characters and cannot provide unrestricted path wrapping. Proposal 4: alert · revise | n11 | Keep an independent nonclosable warning for unresolved Start and a separate short blocker based on the full eligibility expression. Use existing selection and Refresh controls rather than duplicating actions. Keep the critical reason near Start, using compact text on 144p if the alert's minimum height displaces it. | A single alert selected by the current n11 precedence could hide an uncertain Start when another prerequisite changes. Proposal 5: section · accept | Print readiness / Machining readiness / Laser readiness / Drawing readiness / Turning readiness | Use compact noncollapsible sections under the original mode visibility conditions. Keep immediate setup facts and matching correction links together. Show last viewed only as a secondary subtitle when the original session/epoch token matches. | Improves scanning without hiding hybrid checks or suggesting that visiting a page completed a check. Proposal 6: key_value · revise | Reported tool / Work system / Reported job state | Use inline or stacked key_value with bindings.value for bounded reported facts, preserving zero and explicit stale/no-reading states. Keep the validated integral 1–9 mapping. Author the lamp binding as quoted 'on' and retain known open/closed visibility, warning tone, accessible name and text. Remove unverified preparation checklist fragments; retain real observations and correction links. | key_value has a fixed label and no selectable compact size. The door binding shown as true is not the documented on property. Proposal 7: stack · accept | Thermal controls / Tool selection / Work system | At 800×480 use two stretched side-by-side readiness groups where measured widths permit, retaining logical order. Fit pairs of closely related correction links with consistent gaps; stack on narrower roots. | Exposes more readiness information before scrolling without compressing the compact layouts. Proposal 8: scroll_area · accept | Current job / Refresh | Keep all applicable readiness sections and additional routes in one continuously scrollable task body. Keep critical Start context and navigation outside where practical; provide a readable path view within the same continuous flow. | Maintains access to later corrections and Refresh without pagination. Checks/uncertainties: Trace both return_to values, each profile and hybrids; check selected, changed-away-and-back, lost path, stale context, pending, not_sent, uncertain, acknowledged, starting and running. | With machine-disabled request capture, require Idle, job.start, nonempty matching captured path and unchanged epoch/session/context. Only deliberate eligible activation may request job_start with screen.start_path; preserve all delivery exclusions and host checks. | Check measured title bounds, full path reading, focus and scroll restoration by touch, keyboard, encoder, joystick and buttons. Keep Back/Home/Stop reachable; Stop only pushes stop.yaml. | Only the empty simulation is rendered. Parent visibility, actual freshness, host confirmation and context lifecycle are incompletely evidenced; inspect the apparent door-key decoding issue at source.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/job-review.yaml 14 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/job-review.yaml 16 15.8 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/job-review.yaml 16 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/job-review.yaml 13 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/job-review.yaml 13 35.5 x 3.8

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../docs/research/screen-reviews/universal-small/job-review.md). Historic evidence; reconcile actual current revision before acting.

# Review job Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8a7bf56b726f0f864c67e1d4b9f2eeae54d3d34daef788d4254aeeb5fd96e766`). The empty selection and unknown state are readable. Two Print readiness checks fit before the lower marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview. The empty selection and unknown reported job state are explicit. Print, machining and laser guidance are visible above the Drawing readiness section. A scroll cue sits above the fixed footer. The remaining guidance and enabled selection state need separate evidence. No control was activated. JPEG SHA-256 `d0b17b6a8eb0bd0a3f07f26b76c03fc71ac5992e64f9132dd3b9c5983c220c7a`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `d808b4ad01db93307a3ad1d0f78aa6dafef7ee027d4d378fb88b5c88bb6819c2` for universal-small. The empty-file card shows “unknow” for the reported state. The readiness explanation continues below the scroll edge. The [shared finding](../shared-causes.md#compact-review-job-reported-state) records the current reproduction. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R30 astra-404-3: isolated comparison
Passive path reading only: character wrapping with 3–4 line allowance and existing themed filename role, retaining ellipsis on overflow. Exact original path expressions including reported vs captured distinctions, all guards, labels, title, typed events, node IDs and authored layout retained. No new actions or source provenance semantics; no navigation/production change. 3/3 matching static pairs. Full reported path visible, but thermal readiness controls pushed below fold. File not chosen here and disabled Start stay visible. Full reported path visible in three lines; readiness header partly below fold. Pixel-identical, long reported path already fits one line. Supplemental. No production change or workflow approval. Baseline `7a7b6b3617a913855d0d99d44bcb38ef276956dba6642a3909d763d29266c497`; draft `46c1b524e89d3b2201c3724d21dd314de810fa11f5b65722d08361a8010fdfa5`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r30-astra-404-3).
