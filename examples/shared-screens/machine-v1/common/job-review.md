# Review job — screen design history

**Source:** [job-review.yaml](job-review.yaml) · ID `machine-v1-common-job-review` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0b1bc228d7bcc25c1738bbe0a6aaebfe01c665ffae53ed6e4e1ca6b8244a8572` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Check the selected file and machine readiness before starting the job.

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `container` (62), `text` (58), `navigate` (48), `back` (24), `machine_request` (16), `job_start` (8), `refresh_status` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Review job`, `Choose file`, `No file selected`, `Reported job state`, `File selected · verify setup.`, `Print readiness`, `Surface · Material · Heat`, `Thermal controls`, `Print monitor`, `Choose another file`, `Current job`, `Refresh`, `Refresh job status`, `Back`, `Start`, `Start selected job`.
- Addressable binding references (sample): `(screen.start_path ?? "") != "" ? text(screen.start_path) : "Review job"`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Prusa: Home > [Choose file] Files > [Review] Review job
- Prusa: Home > [Job] Job > [Review before start] Review job
- Prusa: Home > [Job] Job > [Print monitor] Print monitor > [Review before start] Review job

Outgoing authored navigation targets (sample): `shared/machine-v1/jobs/controller-files.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/printing/playback.yaml`, `shared/machine-v1/common/job.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

Shared body for 3 explicit aliases: [marlin/job-review.yaml](../../../interface-sets/marlin/job-review.md), [prusa/job-review.yaml](../../../interface-sets/prusa/job-review.md), [smoothie-glcd/job-review.yaml](../../../interface-sets/smoothie-glcd/job-review.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3805/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+34/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+729/−445).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d=yaml.safe_load(open('examples/shared-screens/machine-v1/common/job-review.yaml')) if __import__('os').path.exists('examples/shared-screens/machine-v1/common/job-review.yaml') else None
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/job-review.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 191. The 800×480 review repeats No file selected and spends the remaining scroll area on Print readiness and Surface · Material · Heat. The 360 view also repeats the absence and wraps Reported job state awkwardly. At 256×144 the title appears vertically cut and little beyond Choose file is visible. The 640×172 bar puts disabled Start above the chooser. This is a guarded review shared by three families, not a checklist or automatic file-selection redirect. Proposal 1: empty_state · revise | review-choose-first-file / n7 / n11 | Use a small, title-only empty_state with action_text:Choose file and events.action carrying the two original conditional actions where measured to fit. Otherwise retain the folder button and one compact absence line. Only collapse duplicates for genuinely idle, uncaptured, unreported files. | empty_state reserves wide padding and a minimum 44 px action, potentially consuming the micro review body. Its action cannot retain the folder icon. Proposal 2: heading · accept | n4 | Keep Review job as the stable heading on regular roots, reduce to a measured smaller heading on 144p with complete glyph height; preserve the rotated bar title. Display full file identity in the body rather than the heading. | Avoids losing task identity to long paths and fixes compact clipping. Proposal 3: key_value · accept | n9 / n10 | Use an inline Reported / job-state pair where it fits, stacked on narrow round cells; use foreground value and explicit Not reported. Keep machine-state prerequisites separate. | Prevents the current ambiguous wrapped label/value combination. Proposal 4: alert · revise | n11 / n13 | Separate a persistent start-delivery line from readiness. Use nonclosable warning/error alerts for changed selection, not_sent and uncertain outcomes, with distinct ordinary sending and accepted-awaiting-observation text. Keep the existing parameter-aware file correction controls and a compact wrapping fallback. | The existing first-match expression can conceal delivery behind machine/job state; not_sent does not establish refusal. Proposal 5: panel · revise | n13 / n15 / n16 / n17 / n18 / n19 / n20 | Remove the checklist-like line and verify whether its heading still names useful content. On wide roots place captured/reported evidence beside the conditional thermal link, monitor, chooser, current job and refresh. Preserve all pushes and put selection before Start on the bar. | Manual setup reminders are prohibited interface copy; the supplied Surface · Material · Heat line contains no verified results. Proposal 6: scroll_area · accept | n7 / n9 | Use a single vertical review viewport with full character-wrapped captured path, clearly distinguish any different reported path, retain complete focus reveal for offscreen links and keep final controls outside. Never silently replace the captured path. | Makes similarly named files distinguishable without increasing fixed header height. Proposal 7: slide_to_confirm · revise | review-start | Retain the existing guarded Start as the baseline. Trial a deliberate confirmation only with verified physical adjustment, explicit cancellation and reliable invalidation on detour, context change and recovery. Recheck the entire original predicate plus nonempty matching captured path at dispatch; preserve host confirmation and authorization. No parallel unguarded Start. | The slide has a 120 px minimum width, 56 px medium height and no disarm-on-disable behavior. Its timeout emits neither cancel nor confirm; two-button adjustment and lifecycle invalidation are unproven. Checks/uncertainties: Exercise new_list push with file_mode:pick and file_list Back on Marlin, Prusa and GLCD, including real entry from monitor and file list. | Compare normalized /sd/ identity, capture-once context, start_changed latch, epoch/session changes, capability loss and all delivery states. Only an explicit eligible commitment may produce one job_start with screen.start_path. | Check refresh_status separately, scroll to long path suffixes and return by touch and physical inputs. Verify no command from choice, navigation or recovery. | Selected and armed states, delivery correlation, omitted parameter defaults, physical slide support and actual title bounds are unseen.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-review.yaml: 3.49-inch bar, landscape marlin/job-review.yaml 6 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-review.yaml: 3.49-inch bar, landscape prusa/job-review.yaml 6 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-review.yaml: 3.49-inch bar, landscape smoothie-glcd/job-review.yaml 5 67.1 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-review.yaml: 2.41-inch marlin/job-review.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-review.yaml: 2.41-inch prusa/job-review.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-review.yaml: 2.41-inch smoothie-glcd/job-review.yaml 7 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-review.yaml: 1.85-inch round marlin/job-review.yaml 8 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-review.yaml: 1.85-inch round prusa/job-review.yaml 8 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-review.yaml: 1.85-inch round smoothie-glcd/job-review.yaml 7 6.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-review.yaml: 3.49-inch bar, portrait marlin/job-review.yaml 5 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-review.yaml: 3.49-inch bar, portrait prusa/job-review.yaml 5 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-review.yaml: 3.49-inch bar, portrait smoothie-glcd/job-review.yaml 4 6.9 x 3.7

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../../docs/research/screen-reviews/marlin/job-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/job-review.yaml: # Review job Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7dacae567aa04ac53932e66df75153db4997da256b02e8e51a1f2cedcf8b6666`). The empty selection and unknown state are readable. The readiness checklist continues below the scroll edge, where the historical marker touches the text. Compare the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/job-review.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `22628f4c1c276d36094651dc025762bf2e1f009291dba7e578f943716bb85e37`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `5bf1098ee3b792928529dabb27afdeda1cfcc81cb776b44619a13cd7a32fedf2` for marlin. The empty file card fits, but the reported state is rendered as “unknow” in the historical compact frame. The readiness explanation continues below the scroll edge. Back and Stop are visible. No control was activated.

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../../docs/research/screen-reviews/prusa/job-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/job-review.yaml: # Review job Historical round browser first frame at 360×360 with the synthetic profile (JPEG `92073b996bd086d785359facae6c2753ed9b71c07ffa60cc87bd5b96e4133709`). The empty selection and unknown state are readable. The readiness checklist continues below the scroll edge, where the historical marker touches the text. Compare the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/job-review.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `22628f4c1c276d36094651dc025762bf2e1f009291dba7e578f943716bb85e37`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `a0f14b3e5ee82c7c387d94c1d7d1a2225352582d89664bd1d669a78826a1eaae` for prusa. The empty file card fits, but the reported state is rendered as “unknow” in the historical compact frame. The readiness explanation continues below the scroll edge. Back and Stop are visible. No control was activated.

### Existing Markdown review (recorded at earlier revision) — job-review.md
Source: [job-review.md](../../../../docs/research/screen-reviews/smoothie-glcd/job-review.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/job-review.yaml: # Review job Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4bd13a4b77c9a1da2ad41d1e66bf56cf9e8bfa30454beb077c1d8778f59c16d9`). The empty selection and unknown state are readable. The readiness checklist continues below the scroll edge, where the historical marker touches the text. Compare the [shared scroll indicator repair](../host/shared-scroll-indicator.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. No file selected and the readiness checklist fit. The historical Start selected job control still has an accent fill. See the [shared disabled-control findings](../shared-causes.md). No control was activated. JPEG SHA-256 `22628f4c1c276d36094651dc025762bf2e1f009291dba7e578f943716bb85e37`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `019f93d57316b61742bd7ef744c2b9c3b0e9ba1b4d75041a8ad2f377374f0ab6` for smoothie-glcd. The empty file card fits, but the reported state is rendered as “unknow” in the historical compact frame. The readiness explanation continues below the scroll edge. Back and Stop are visible. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R29 astra-190-4: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 3/3 matching static pairs. Compact high-contrast reason gives print monitor some visible room; unchanged disabled Start and missing filename suffix. Blocker remains visible; more of readiness line exposed. Subtle neutral strip only, original already legible. No delivery-specific indicator or readiness logic changed. No production change or workflow approval. Baseline `0b1bc228d7bcc25c1738bbe0a6aaebfe01c665ffae53ed6e4e1ca6b8244a8572`; draft `4972a99703ccc1194315279b095f75c6fafa5c182ffd3d39606ee5cec30a27b6`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-190-4).
