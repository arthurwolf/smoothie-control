# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `universal-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `cb62c3414bc187fc25823195e695c05d00e6c14a7b30d019270bb7db42a417a3` (working-tree version; may differ from Git).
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

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `run-printer.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/motion/coordinate-systems.yaml`, `laser-material.yaml`, `laser-setup.yaml`, `media.yaml`, `pen.yaml`, `turning.yaml`, `job.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2538/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+48/−15).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+8/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3980/−876).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+111/−360).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+6/−6).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+42/−28).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+44/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4165/−5460).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d=yaml.safe_load(open('examples/interface-sets/universal/job-review.yaml'));o=[];texts(d['root'],o);[print(x) for x in o[:40]]

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 478. The idle views duplicate No file selected and show generic preparation reminders even without a reviewed program. At 800×480 a large Print readiness group leaves other material below the scroll boundary; the circle wraps Reported job state awkwardly. At 256×144 the Review job title is vertically cut, not an ordinary list edge. At 640×172 Start precedes the evidence. The historical job-review wizard, stepper, progress_steps, checkbox, chip and badge proposals cannot turn last-viewed context into verified readiness. Autocomplete, browser tables and pagination are also inappropriate for a captured start target. Proposal 1: empty_state · revise | review-choose-first-file / n7 / n11 | Use a compact title-only state and one separately bounded Choose file button on constrained roots, or a measured empty_state action elsewhere, never both. Preserve both-paths-empty visibility, new_list picker push with file_mode:pick versus file_list Back, and independent reported job and delivery conditions. | The small empty_state still has wide padding and a 44 px action; it can consume most of a 144p review region. Unknown job state must not be hidden by the no-file branch. Proposal 2: alert · accept | n11 / review-start | Render selection changed, not-sent, uncertain and denied conditions as nonclosable local alerts where applicable. Keep Start delivery separate from reported machine/job state so earlier branches cannot obscure a pending or uncertain request. Require fresh review when captured context changes; do not present acknowledgment as running. | Prevents blind resubmission or starting a replaced program. Proposal 3: footer · revise | review-start | Keep the existing isolated Start button after the viewport on 144p, round and bar unless a measured footer improves it. At 800 trial a labeled footer with the single guarded button and a short outcome only if it fits. Keep Start distinct from Back/Home/Stop and preserve all captured path/context, capability and delivery checks. | The footer action slot is a nonshrinking right-aligned group; a small footer adds 36 px plus padding and does not automatically produce a wide safe Start hit. A second band can consume the micro review area. Proposal 4: section · revise | n13 / n19 / n27 / n35 / n42 | Use noncollapsible small-gap groups only when verified profile-specific content remains. Remove checklist-only lines, keep actual tool, frame and door readings and original correction routes, rename Enclosure / material to Enclosure status, and show last viewed separately only for matching session/epoch if useful. Retain urgent door state independently. | section.title is literal, and binding an empty subtitle still creates a text node. The existing Surface · Material · Heat and similar strings are preparation checklists, not observations. Last viewed is not a passed check. Proposal 5: status_led · accept | n29_door_light / n29 | Bind on to the explicit open comparison only; show the warning LED for known open/closed states alongside Reported door text. Give absent or unrecognized data a No reading alternative, never a closed indication. | Provides redundant warning without implying the panel has proven enclosure safety. Proposal 6: key_value · accept | n9 / n10 / n21 / n22 | Use inline bound key/value pairs where wide, stacked on narrow roots, with foreground reported state, tool and validated work-system value. Keep missing data explicit and do not infer tool selection from the last route visited. | Avoids the awkward wrapped job-state caption on the circle and separates reported from reviewed facts. Proposal 7: panel · accept | n4 / n7 / Print readiness | At 800×480 use a plain two-column body for selected file/status and applicable readiness, without splitting a group. Retain Review job as a stable title; show the complete reviewed path once in a character-wrapped reading region and identify a differing reported path. Give the micro heading sufficient measured height. | Replaces redundant or truncated path headings with a reviewable target and uses wide space for actual prerequisites. Proposal 8: scroll_area · accept | Thermal controls / Current job / Refresh | Use one continuous vertical body viewport for overflowing groups and long file text; preserve focus reveal, accessible reading and a visible affordance. Keep fixed commitment and exits outside. | Ensures lower correction routes remain accessible without pagination or hiding critical command feedback. Checks/uncertainties: Validate captured screen.start_path against the selected normalized /sd/ session path, job state selected, Idle, unchanged nonempty start_context, path, connection_epoch and session_id, job.start authority and all delivery exclusions. A change must latch start_changed and require renewed review. | Test both return modes, machine-only and mismatching paths, identical filenames in different directories, all profiles, unknown and transitional jobs, pending, denied, uncertain, acknowledged and actual running. One authorized activation sends job_start with the reviewed path only. | Check full character-wrapped mono paths, readable title, static door LED on binding, scrolling through Refresh and all correction links with every supported input, focus restoration and no starting on selection/reconnect. | Only the no-file idle branch is visible. Capture trigger timing, authorization reporting, correlated outcomes and populated hybrid review height are not evidenced.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/job-review.yaml 14 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/job-review.yaml 16 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/job-review.yaml 16 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/job-review.yaml 13 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/job-review.yaml 16 35.0 x 5.4

### Historical comparison or proposal — astra-screen-design.html #job-review-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#job-review-0-5). Historic evidence; reconcile actual current revision before acting.

One glance from filename to state: Now fully in view — Thermal controls Job review should make the reported file, its state and the reason Start is disabled immediately legible, with Back always readable. On wide panels and short landscape bars, put the filename and reported state in one balanced row, giving the filename the flexible space. On 144-pixel displays, reclaim vertical space inside the summary and readiness cards without shrinking controls. On narrow portrait displays, give the state its own line so the label no longer breaks awkwardly beside the value. Use the already legible compact footer typography on both Universal round-capable defaults, where Back and Start visibly split across lines. Keep the existing specialized round footers and unpictured miniature round layouts unchanged. Bring Progress and its value together in the large navigation rail. The horizontal summaries trade some filename width for earlier access to readiness controls, so verify long filenames, unavailable states, conditional file selection and focus reveal. The large panel also shows Idle beside a reported paused job, which needs an observation and refresh consistency check. Request companion destination frames to check rail stability, populated device and alarm fixtures, and a Universal Large size-policy check against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum. Unpictured sizes and states remain unverified.

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../docs/research/screen-reviews/universal/job-review.md). Historic evidence; reconcile actual current revision before acting.

# Job review Source is `examples/interface-sets/universal/job-review.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `0c2e3e895e40b4565514378578a7f1cc690098b29ede204f59150444156150b9`). The empty-file and readiness cards fit. The first inspection step reaches the bottom of the scroll region. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `9ff2756d588f11d62c37410b35c8602c3e8f11443a2823132af8b6104c4011ce`. The historical reported state clips the final letter of ‘unknown’. See the shared browser text-width repair. Historical desktop Universal browser replay JPEG SHA-256 `8266a23e52b298dd113ebf5d8c1bd4df51d1fccb22a0d659fe190fea822bf5b5`. Print and machining readiness sections fit through their related links; more continues below the scroll cue.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R30 astra-477-7: isolated comparison
Passive path reading only: character wrapping with 3–4 line allowance and existing themed filename role, retaining ellipsis on overflow. Exact original path expressions including reported vs captured distinctions, all guards, labels, title, typed events, node IDs and authored layout retained. No new actions or source provenance semantics; no navigation/production change. 3/3 matching static pairs. Complete reported path fits four lines, File not chosen here and disabled Start visible; thermal links below entry. Full reported path visible, readiness clipped further. No two-column structure tested. Pixel-identical, complete path already visible in one line. Supplemental; no two-column layout change. No production change or workflow approval. Baseline `cb62c3414bc187fc25823195e695c05d00e6c14a7b30d019270bb7db42a417a3`; draft `63fbcd417e49a865a6fdaaf44394de898a0761b45103c2f018f73e8e93cc0b61`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r30-astra-477-7).
