# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `plotter-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a1ca5a839b807efd4e6e8bd0212566afc7d46916905a313e5a92a4a099f81ed3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Check the selected file and machine readiness before starting the job.

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `text` (66), `container` (62), `navigate` (48), `back` (24), `machine_request` (16), `job_start` (8), `refresh_status` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Review job`, `Choose file`, `No file selected`, `Reported job state`, `File selected · verify setup.`, `Drawing readiness`, `Work system · Unavailable`, `Media · Pen · Drawing`, `Media setup`, `Pen / origin`, `Choose another file`, `Current job`, `Refresh`, `Refresh job status`, `Back`, `Start`.
- Addressable binding references (sample): `(screen.start_path ?? "") != "" ? text(screen.start_path) : "Review job"`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Plot workflow > [Files] Files > [Review] Review job
- Plot workflow > [Job] Job > [Review before start] Review job
- Plot workflow > [Job] Job > [Drawing monitor] Drawing monitor > [Review before start] Review job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `media.yaml`, `pen.yaml`, `job.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1158/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+30/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+8/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3318/−402).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+79/−250).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+784/−469).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-08 · Session input (authorship unverified), Claude agent-a2f2cb7c65ffd2f59 item 2d12f6c8-c2ff-4651-9cf8-f155f21b4fbd: Baseline for this delta: $S/next (full generator output of the state before this fork's edits; tree matches it for previously applied files). Earlier semantic-diff list between tree and generator output: $S/differ.sem (55 files differ semantically due to others' work, incl. plotter/job-review.yaml, universal-large/media-load.yaml); $S/sem.py is a semantic compare script; recheck tree vs $S/next for every file in the next→new delta before overwriting.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 223. Plotter Review job repeats No file selected at 800×480 and 360 and spends space on Drawing readiness plus a generic Media · Pen · Drawing line. The work-system observation is useful; the checklist is not. At 256×144 the title appears vertically clipped; at 640×172 disabled Start precedes Choose file. Captured start_path can replace the task title in regular variants, obscuring the review's purpose. Preserve the plotter-specific media and pen detours. Proposal 1: empty_state · revise | review-choose-first-file / n7 | Collapse repeated absence only for the verified idle, no-path branch without unresolved delivery. Use compact empty_state and events.action where measured, otherwise one absence line and the existing chooser. Retain both parameter branches, reported status and Start's guarded placement; never turn omission of a disabled strip into a change to eligibility or focus safety. | No paths alone does not prove idle; an unresolved Start or a running job without a path must remain visible. empty_state's 44 px action and wide padding can crowd the 144p body. Proposal 2: key_value · accept | n9 / n10 / n15 | Use compact inline Job state and Work system pairs, stacked only when needed. Preserve all reported job state mappings and offset integer validation. Keep Review job as title; place the captured path once in full readable text, naming a conflicting reported path separately. | Clarifies reported versus reviewed state and saves the wrapped round label. Proposal 3: alert · revise | n11 / n13 | Separate start-delivery status from machine/job readiness and selection-change warnings. Use a nonclosable compact alert for actual blockers, not_sent or uncertainty. Preserve the original review-start predicate, captured-path validation and start_changed latch. Add a pending guard to the manual refresh action after verifying its delivery channel; keep Refresh distinct from Start. Remove the generic verify-setup prompt while retaining the immediate consequence. | The evidence shows n21's feedback binding but no pending enable guard. The readiness ternary can mask delivery, and acknowledgement does not establish successful drawing. Proposal 4: stack · accept | n17 / n18 / n19 / n20 / n21 | At 800 put file/state and setup groups side by side, with equal-growth Media setup and Pen/origin peers where they fit. On the bar put selection/context before Start in reading and focus order. Remove the redundant generic Media · Pen · Drawing line if it carries no verified result; keep the actual work system and named corrective buttons. | Reveals setup choices sooner without fabricating a checklist. Proposal 5: scroll_area · accept | Drawing readiness | Use one growing vertical review viewport with full-path character wrapping and a clear overflow cue. Keep Start and Back/Home/Stop outside where practical, with a distinct disabled border and target context available at commitment. | Permits complete inspection without shrinking buttons or duplicating the file title. Checks/uncertainties: Test return_to:new_list pushes controller-files with file_mode:pick and file_list returns via Back; check real entry from Files, Job and Drawing monitor. | Compare absent, reported-only, selected and changed paths, normalized /sd/ prefix, screen.start_context containing epoch/session/path/state/session path, and unchanged capture through detours. | Verify only an explicit eligible Start requests job_start for screen.start_path once. Pending, uncertain and acknowledged forbid duplicates; test host refusal, late running observation, session replacement and no replay. | Inspect validated work offsets 1–9, stale and missing frames, long filenames and scroll reveal on each size. Media setup pushes media.yaml, Pen/origin pushes pen.yaml and Current job pushes job.yaml. | No selected fixture or delivery lifecycle is shown. There is no evidence that media, pen or work-frame readiness is a start interlock. A wizard, stepper or checkbox would invent such verification.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Drawing readiness is a partially clipped card immediately behind sticky Start; no selected file appears twice. recommendation: Keep readiness summary visible above the footer and deduplicate file empty state. Test scrolling before saying any item is inaccessible.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/job-review.yaml 6 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/job-review.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/job-review.yaml 8 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/job-review.yaml 5 6.9 x 3.7

### Historical comparison or proposal — astra-screen-design.html #job-review-3-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#job-review-3-7). Historic evidence; reconcile actual current revision before acting.

One glance from filename to state: Now fully in view — Reported work system index · 1 Job review should make the reported file, its state and the reason Start is disabled immediately legible, with Back always readable. On wide panels and short landscape bars, put the filename and reported state in one balanced row, giving the filename the flexible space. On 144-pixel displays, reclaim vertical space inside the summary and readiness cards without shrinking controls. On narrow portrait displays, give the state its own line so the label no longer breaks awkwardly beside the value. Use the already legible compact footer typography on both Universal round-capable defaults, where Back and Start visibly split across lines. Keep the existing specialized round footers and unpictured miniature round layouts unchanged. Bring Progress and its value together in the large navigation rail. The horizontal summaries trade some filename width for earlier access to readiness controls, so verify long filenames, unavailable states, conditional file selection and focus reveal. The large panel also shows Idle beside a reported paused job, which needs an observation and refresh consistency check. Request companion destination frames to check rail stability, populated device and alarm fixtures, and a Universal Large size-policy check against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum. Unpictured sizes and states remain unverified.

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../docs/research/screen-reviews/plotter/job-review.md). Historic evidence; reconcile actual current revision before acting.

# Review job Historical round browser first frame at 360×360 with the synthetic profile (JPEG `35bacf24ec71fc2ff0633ba3e1591c234d4a57fe3a4f931d4da8e780951cb32e`). The empty and unknown states fit. The Drawing readiness card shows the media alignment, feed and clamp clearance check at the lower scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e316381da408482c726a238da24e913052c9eeeec63aba0bffca131c442193c8` for plotter. The empty file status and all three Drawing readiness checks fit. Start selected job is visibly filled despite the empty selection. Its styling warrants comparison against the current [disabled accent qualification](../shared-causes.md). No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `d4b6055c53528d088f1a1aff9583d95fbeab544ac02ba5859bcfd2ae74049a3b` for plotter. The empty file card fits, but the reported state is rendered as “unknow” in the historical compact frame. The readiness explanation continues below the scroll edge. Back and Stop are visible. No control was activated. ### Current source with a missing reported state The headless interface redesign harness served the checkout's Plotter Review job YAML in place of the bundled route asset. At 256×144 with no connected fixture the render model includes “Reported job state”, but the visible caption ends at “Reported job”. The dash for the missing observation is visible. Unlike the historical initial frame, the current frame shows the complete Drawing readiness explanation above the scroll cue. PNG SHA-256 `6986af6056ea8a9dd05eb207abdf23093b3127d09b371ccb34bb69f993754d24`. No control was activated. ### Rebuilt compact reported-state text The rebuilt headless browser with the connected loopback fixture paints “Reported job state” and “unknown” on one line each. The DOM text matches the frame text for both nodes, and the PNG visibly retains both endings. Their assigned widths increased from 78.140625 and 39.390625 px to 78.15625 and 39.40625 px. Before PNG SHA-256 `8376f773aee0f2a94a6346b6c83387f5efe42c97b6d19541aeb30745e3ed6de2`. Rebuilt PNG SHA-256 `b5c89e185958b04b5849fdb6eeb53175135b2b64c54026b3a691ce6cfb26a3d8`. The rebuilt bundle includes other workspace changes, and the vertical geometry differs. The evidence qualifies the two caption endings, with a source-controlled comparison and other consumer replays still open. No control was activated. ### Isolated browser measurement comparison Both runs served the same qualification bundle and the same checkout Plotter YAML with the connected loopback fixture. The baseline replaced the single rounded-width expression in the served JavaScript with the original intrinsic width expression. At 256×144 the baseline DOM breaks both strings onto hidden second lines. The repaired DOM retains each string on one line. At 360×360 round and 1280×720 both strings fit in both runs. The desktop screenshots are byte-identical. | Size | Baseline PNG SHA-256 | Repaired PNG SHA-256 | | --- | --- | --- | | 256×144 | `7eacf2d42e7694795d216a8472742623f736c53a5ca0d57bf5f23a1bc630314d` | `79a98cccbbe5c036d6eeaa15fafbeffa2c1911cc3f47dd98088d29011c1732fc` | | 360×360 round | `68021773ef89627b27d7c3497d307853865f5d952bac8d3b304c306c051440cf` | `e385b71aefb8af9afaff6da480973fab29343eebe05b9cb51b2709a64e22f5d4` | | 1280×720 | `22c4f7a34e0c3ff8fea7d3041592b202dadbd00905e12ccee42c4e9def7ab292` | `22c4f7a34e0c3ff8fea7d3041592b202dadbd00905e12ccee42c4e9def7ab292` | No control was activated. Unrelated consumers and the native desktop shell still need separate verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R29 astra-222-3: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 3/3 matching static pairs. High-contrast compact strip exposes more media setup, original bigger blocker text preferable for safety emphasis. Compact strip exposes work-system line; full reason remains visible and Start disabled. Original reason already visible; white strip is minor separation only, not an error. Authentic light theme preserved. No production change or workflow approval. Baseline `a1ca5a839b807efd4e6e8bd0212566afc7d46916905a313e5a92a4a099f81ed3`; draft `4be0a7bc2a82174f286016a49f8fb8a4a7768ec91f344097326ed2f002efd4f7`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-222-3).

### 2026-12-25 R30 astra-222-2: isolated comparison
Passive path reading only: character wrapping with 3–4 line allowance and existing themed filename role, retaining ellipsis on overflow. Exact original path expressions including reported vs captured distinctions, all guards, labels, title, typed events, node IDs and authored layout retained. No new actions or source provenance semantics; no navigation/production change. 3/3 matching static pairs. Full reported path becomes visible; File not chosen here and disabled Start preserved, drawing readiness partially obscured. Authentic light theme kept. Complete reported path visible; drawing readiness largely goes below entry. Start remains disabled. Complete reported path now visible in two lines rather than truncated; unchanged reported state and disabled Start. Good wide candidate. No production change or workflow approval. Baseline `a1ca5a839b807efd4e6e8bd0212566afc7d46916905a313e5a92a4a099f81ed3`; draft `4f1d90716d115cb6130d8a3c34bc551ea102ca94714206202f7bf7d5b0603a1c`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r30-astra-222-2).
