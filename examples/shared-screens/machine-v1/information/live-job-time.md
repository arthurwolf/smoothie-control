# Job timing — screen design history

**Source:** [live-job-time.yaml](live-job-time.yaml) · ID `machine-v1-information-live-job-time` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f1865054eb3bbea44f651faa8d5e6f6a88623942eecfd00787cbbbfaa9366cbd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Elapsed, remaining and processed amounts for the running job.

- Root kind: `container`.
- Component/node kinds in current source: `container` (80), `text` (59), `button` (21), `back` (7), `machine_request` (7), `navigate` (7), `refresh_status` (7), `icon` (6), `card` (4), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Job timing`, `Elapsed`, `Est. left`, `Processed`, `Total`, `Refresh`, `Refresh observations`, `Back`, `Stop`, `Estimated time left`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Detailed timing] Job timing
- Prusa: Home > [Job] Job > [Detailed timing] Job timing

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (7, not a reachability claim): [job.md](../../../interface-sets/cnc/job.md), [job.md](../../../interface-sets/laser/job.md), [job.md](../../../interface-sets/lathe/job.md), [job.md](../../../interface-sets/plotter/job.md), [job.md](../../../interface-sets/printer/job.md), [job.md](../../../interface-sets/universal/job.md), [job.md](../common/job.md).

Shared body for 9 explicit aliases: [cnc/live-job-time.yaml](../../../interface-sets/cnc/live-job-time.md), [laser/live-job-time.yaml](../../../interface-sets/laser/live-job-time.md), [lathe/live-job-time.yaml](../../../interface-sets/lathe/live-job-time.md), [marlin/live-job-time.yaml](../../../interface-sets/marlin/live-job-time.md), [plotter/live-job-time.yaml](../../../interface-sets/plotter/live-job-time.md), [printer/live-job-time.yaml](../../../interface-sets/printer/live-job-time.md), [prusa/live-job-time.yaml](../../../interface-sets/prusa/live-job-time.md), [smoothie-glcd/live-job-time.yaml](../../../interface-sets/smoothie-glcd/live-job-time.md), [universal/live-job-time.yaml](../../../interface-sets/universal/live-job-time.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3088/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+32/−152).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+154/−119).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+300/−125).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/information/live-job-time.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: FileNotFoundError: [Errno 2] No such file or directory: 'examples/shared-screens/machine-v1/information/live-job-time.yaml\nexamples/interface-sets/universal-large/live-job-time.yaml\nexamples/interface-sets/universal-small/live-job-time.yaml'
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 03:25 examples/shared-screens/machine-v1/information/live-job-time.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 76. The 800×480 four outlined cards give the headings more emphasis than the missing readings. At 360 the paired rounded tiles are compact and readable; 256×144 shows four inline dashes; 640×172 has two rows of two facts and Refresh. No time or byte data is present in the simulated views. The source already has a combined running countdown in some roots. Historical job-time charts, phase timelines and storage-share diagrams are unwarranted: two durations and processed/total observations do not constitute a sampled history or independent categories. Proposal 1: time_remaining · revise | job_countdown; Elapsed and Est. left | Use explicitly bound numeric remaining and elapsed only inside the complete known, nonnegative, second-unit, running predicate. Prefer format:clock for lossless whole-second display, with size:small where measured. Hide the individual time cards under exactly the same condition. Keep independent validated text fallbacks, such as 5m 08s, for all other cases and the compact roots where the combined view would displace amount readings. | time_remaining format:words does not zero-pad subordinate units and drops seconds for durations above an hour. It also automatically reads machine.job elapsed/remaining when a binding evaluates null, and includes its own padding and elapsed line. Proposal 2: label · revise | n8/n11/n15/n18 compact fallback values | Retain the compact value primitives and replace missing dashes locally with No data or No reading if it fits. Keep Stale, zero and any independently valid observation. Verify the reported amount unit, reject negative or mismatched counts, format decimal bytes with boundary-aware rounding and preserve exact source counts for inspection. Only show a short idle indication from verified job state, not from four missing values. | label does not directly reproduce the centered inline compact presentation. Existing byte formatting assumes that every known progress/total is a byte count and can round a boundary to 1000.0 kB. Checks/uncertainties: Check 0, 59, 60, 308, 3599, 3600 and longer durations, invalid timestamps, paused, complete and changed jobs. Ensure no timer-driven decrement or fallback to stale machine fields. | Compare 999/1000, 10,200, near 1 MB and 2,800,000 byte cases, processed independently unavailable, and a known zero total. Check long values and unit visibility on all four geometries. | Check manual refresh_status, pending/no reply/not sent, touch and physical navigation, Back and recovery across all hosts. | The amount-unit contract, maximum counts, populated countdown layout and observation cadence are not supplied.

### Historical comparison or proposal — component-adoption-gallery.html #view10
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#view10). Historic evidence; reconcile actual current revision before acting.

Job timing: The controller has not supplied valid timing data. The screen keeps that distinction from zero elapsed time.

### Historical comparison or proposal — component-adoption-gallery.html #job-time
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#job-time). Historic evidence; reconcile actual current revision before acting.

Check remaining machining time: Earlier version. The screen source has changed since this capture. The larger countdown shows hours directly. Elapsed time stays below it, leaving the processed and total byte counts together. Core test 244 passed on ten interfaces. It checks stale, missing, paused and zero-time cases and the absence of machine requests. Both running views use the same reported durations.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-job-time.yaml: 3.49-inch bar, landscape cnc/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-job-time.yaml: 3.49-inch bar, landscape laser/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-job-time.yaml: 3.49-inch bar, landscape lathe/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-job-time.yaml: 3.49-inch bar, landscape marlin/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-job-time.yaml: 3.49-inch bar, landscape plotter/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-job-time.yaml: 3.49-inch bar, landscape printer/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-job-time.yaml: 3.49-inch bar, landscape prusa/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-job-time.yaml: 3.49-inch bar, landscape smoothie-glcd/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-job-time.yaml: 3.49-inch bar, landscape universal/live-job-time.yaml 1 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-job-time.yaml: 2.41-inch cnc/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-job-time.yaml: 2.41-inch laser/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-job-time.yaml: 2.41-inch lathe/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-job-time.yaml: 2.41-inch marlin/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-job-time.yaml: 2.41-inch plotter/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-job-time.yaml: 2.41-inch printer/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-job-time.yaml: 2.41-inch prusa/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-job-time.yaml: 2.41-inch smoothie-glcd/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-job-time.yaml: 2.41-inch universal/live-job-time.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-job-time.yaml: 1.85-inch round cnc/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-job-time.yaml: 1.85-inch round laser/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-job-time.yaml: 1.85-inch round lathe/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-job-time.yaml: 1.85-inch round marlin/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-job-time.yaml: 1.85-inch round plotter/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-job-time.yaml: 1.85-inch round printer/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-job-time.yaml: 1.85-inch round prusa/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-job-time.yaml: 1.85-inch round smoothie-glcd/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-job-time.yaml: 1.85-inch round universal/live-job-time.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-job-time.yaml: 3.49-inch bar, portrait cnc/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-job-time.yaml: 3.49-inch bar, portrait laser/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-job-time.yaml: 3.49-inch bar, portrait lathe/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-job-time.yaml: 3.49-inch bar, portrait marlin/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-job-time.yaml: 3.49-inch bar, portrait plotter/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-job-time.yaml: 3.49-inch bar, portrait printer/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-job-time.yaml: 3.49-inch bar, portrait prusa/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-job-time.yaml: 3.49-inch bar, portrait smoothie-glcd/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-job-time.yaml: 3.49-inch bar, portrait universal/live-job-time.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s5
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s5). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-job-time.yaml: Job timing: A clock identifies timing. Larger readings make elapsed and remaining seconds easier to compare. Missing byte counts say “No reading” where the number would appear.

### Historical comparison or proposal — astra-screen-design.html #live-job-time-0-4
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-job-time-0-4). Historic evidence; reconcile actual current revision before acting.

Give the clock the foreground: Stop · 80 × 28 → 80 × 40 px Make elapsed and remaining time the visual priority over processed and total counts. On the narrow portrait display, stack the four readings into full-width cards to use the empty vertical space and accommodate longer values. On round displays, give the clock row more room while keeping the controls inside the circular boundary. On larger panels, let the timing rows absorb spare height and keep Refresh compact. Preserve the existing short landscape rails and 144p layout. The unpictured short rectangular variants retain inline controls, with a shorter shared header to reduce scrolling. Verify actual long readings, round-edge clearance, unpictured roots and refresh capability after rendering. Review the missing portrait title symbol, raw duration formatting, percentage placement, rail continuity between destinations and Universal Large eligibility above 800 × 600 separately. No behavior or data changes.

### Historical comparison or proposal — astra-screen-design.html #live-job-time-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#live-job-time-0-2). Historic evidence; reconcile actual current revision before acting.

Give the clock the foreground: Layout changes · grow, icon stack, max height, text role Make elapsed and remaining time the visual priority over processed and total counts. On the narrow portrait display, stack the four readings into full-width cards to use the empty vertical space and accommodate longer values. On round displays, give the clock row more room while keeping the controls inside the circular boundary. On larger panels, let the timing rows absorb spare height and keep Refresh compact. Preserve the existing short landscape rails and 144p layout. The unpictured short rectangular variants retain inline controls, with a shorter shared header to reduce scrolling. Verify actual long readings, round-edge clearance, unpictured roots and refresh capability after rendering. Review the missing portrait title symbol, raw duration formatting, percentage placement, rail continuity between destinations and Universal Large eligibility above 800 × 600 separately. No behavior or data changes.

### Historical comparison or proposal — screen-layout-trials.html #saved34
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved34). Historic evidence; reconcile actual current revision before acting.

Job timing: Center the four measurements and make the elapsed and remaining values easier to compare. Missing readings stay explicit.

### Historical comparison or proposal — screen-layout-trials.html #saved34
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved34). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-job-time.yaml: Job timing: Center the four measurements and make the elapsed and remaining values easier to compare. Missing readings stay explicit.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../../docs/research/screen-reviews/cnc/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/live-job-time.yaml: # CNC Live Job Time Reviewed the initial browser frames with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the capture harness JPEG to target dimensions. Round and landscape were reviewed in scaled previews. Reproduction and frame hashes are in the [browser capture matrix](browser-capture-matrix.md). The compact scroll marker overlaps the edge between Elapsed and Remaining. On round, both titles are legible, but the Unknown values appear clipped near the card edge. Verify this from the original capture before changing the metric layout. The remaining cards start below the fold. Landscape shows the complete cards, including an unknown byte count displayed with its unit. See [shared findings](../shared-causes.md) for heading and scroll indicator issues. Alternate themes, focus, scrolled and native states remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../../docs/research/screen-reviews/laser/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/live-job-time.yaml: # Live job time The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `013c613f74b5640a8d7b1324ef3f5c6d3b6e9e00fe2a26a3cf4074b07d4447ec` | [Reviewed frame](../plotter/live-job-time.md) | Historical 720p browser replay JPEG SHA-256 `fffce8f3e53882b8174478cc429f77356ce94fdc799381c96b0ffbd87b07eb68` for laser. The initial viewport is byte-identical to the frame documented in the [marlin live-job-time review](../marlin/live-job-time.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `dee16e37d5e9670590e9bf379de86ccd143730fcd0d93ea573a9f03c81c8af1c`. Historical heading repeats. The unknown-duration guidance fits before the partially visible timing cards.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../../docs/research/screen-reviews/lathe/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/live-job-time.yaml: # Live job time Source is `examples/interface-sets/lathe/live-job-time.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `41a990509d7b89e17594d88df1e8a7168fe4f0a38e3388316bd3ab54302275e7`). The timing note and both Unknown values fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `5cf14e410ec7c68b6bb29d5806628aa5a2f1db5d8df3f48e2cfc5e0c62fd96dc` for lathe. The initial viewport is byte-identical to the frame documented in the [universal-small live-job-time review](../universal-small/live-job-time.md). Interaction is tracked separately. Historical desktop Lathe browser replay JPEG SHA-256 `4214403732c04b7cbee532ed44b5f55a5fd1e97dd56daad89a2908873302ae43`. Historical heading repeats. Both unknown timing readings and byte counters fit.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../../docs/research/screen-reviews/marlin/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/live-job-time.yaml: # Job timing Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3a7558d25b378c304c63a80faa93a01fa2d6459bd7e0bbcbe5340f1a070bd937`). The full heading and the readout warning fit. Elapsed and Remaining show Unknown rather than inferred values. The byte totals require scrolling or the denser layout. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The title repeats within the status card. The unknown-value advisory fits, and time cards begin at the lower clip. No control was activated. JPEG SHA-256 `a65c4c819840d9cb072a9b7e9c7f0b99ac9ad1eef974fe59a246c426757c749c`. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-job-time.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `fffce8f3e53882b8174478cc429f77356ce94fdc799381c96b0ffbd87b07eb68`.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../../docs/research/screen-reviews/plotter/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/live-job-time.yaml: # Job timing Historical round browser first frame at 360×360 with the synthetic profile (JPEG `013c613f74b5640a8d7b1324ef3f5c6d3b6e9e00fe2a26a3cf4074b07d4447ec`). The full heading and the readout warning fit. Elapsed and Remaining show Unknown rather than inferred values. The byte totals require scrolling or the denser layout. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../marlin/live-job-time.md#historical-compact-browser-followup). No control was activated. JPEG SHA-256 `a65c4c819840d9cb072a9b7e9c7f0b99ac9ad1eef974fe59a246c426757c749c`. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-job-time.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `fffce8f3e53882b8174478cc429f77356ce94fdc799381c96b0ffbd87b07eb68`.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../../docs/research/screen-reviews/printer/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/live-job-time.yaml: # Live job time Source is `examples/interface-sets/printer/live-job-time.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `f5baaa8b51f65ac7b6e0099dabce8f90f9dfa1929387cc77ed1cff73b2845c35`). The timing note and both Unknown values fit. The next row requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `dbc1af9ec16e0507d3e28de5a2d4719ea62d84ae4a2f73626009d61e6397f2d7`. Historical heading repeats. The unknown timing guidance fits. Readings start at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `f14e0b4e144ee796c13739170ffe689d631e5cbb5d6bcfc1e99d7ee25405b4cf`. Historical heading repeats. Both timing readings and byte counters fit.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../../docs/research/screen-reviews/prusa/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/live-job-time.yaml: # Job timing Historical round browser first frame at 360×360 with the synthetic profile (JPEG `e6a0544a83431388cf8b8999cf99a80c75dfdb7bcce706f5d09d01539e356770`). The full heading and the readout warning fit. Elapsed and Remaining show Unknown rather than inferred values. The byte totals require scrolling or the denser layout. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/live-job-time.md#historical-desktop-observation-overview). No control was activated. JPEG SHA-256 `fffce8f3e53882b8174478cc429f77356ce94fdc799381c96b0ffbd87b07eb68`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `ae74bfe0b404a72c60b74101a3bd137169b7afdaf6886ae1f06c8487bf4e1134` for prusa. The historical title repeats in the lead card. The unknown-value explanation fits. Elapsed and Remaining start at the scroll edge. No control was activated.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../../docs/research/screen-reviews/smoothie-glcd/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/live-job-time.yaml: # Job timing Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3a7558d25b378c304c63a80faa93a01fa2d6459bd7e0bbcbe5340f1a070bd937`). The full heading and the readout warning fit. Elapsed and Remaining show Unknown rather than inferred values. The byte totals require scrolling or the denser layout. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop observation overview 1280×720 engine viewport, scaled overview, synthetic fixture. Elapsed and remaining are explicitly Unknown. Both byte counts are unreported. The status card repeats the Job timing heading. No control was activated. JPEG SHA-256 `fffce8f3e53882b8174478cc429f77356ce94fdc799381c96b0ffbd87b07eb68`. ## Matched title comparison The disconnected browser replay substituted only the regenerated Job timing asset in the qualification bundle (build receipt `16505e96514e4a00891b05b030a7357c`). At 256×144, 360×360 round and 1280×720, the render model changed from two title nodes to one and retained the guidance, four readings, Refresh observations, Back and Stop. No control was activated. The same Linux renderer opened both sources with `frame_dump --run PACKAGE live-job-time.yaml OUT WIDTH HEIGHT --theme themes/blueprint-dark.yaml`. The inspected compact pair shows Elapsed and Remaining entering the initial view. Both larger pairs show all four readings, the subdued Refresh action and the fixed footer. All six runs report zero missing assets or failed reads. | Surface | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | Linux 256×144 | `53ca04f9334400928bbe257a4ab5ee6cb39a62e2c66bbb9035c546aba063cfb2` | `40de49669cb60ce7eef6bd15008d013c6aaa126cb2dff121d7dea8786ced6d1c` | | Linux 600×450 | `41a8967af81a5d73e38b067b371a33da2c704b67ae11ac4a01cfcc7f56b2ad66` | `17e82b19347c800f866cbb188766708ee6fb6b2eb80ed306e4c828bcead7d380` | | Linux 800×480 | `5edd163464821166f7cb568117e32ea66d8849a2ae1df02ad4add943b015a1cf` | `88c6ffc6f3a9bd0c24d5199770832d7d38fce4854ec3ad660c1be149a88d6388` | | Browser 144p | `b311cf1329ebc3e447dbbd09ba4d72ef1a6d5edd8a943422e265df7767f85e18` | `fc6cbb9787ecf0273fbc2ffb9c1a6b090618617ae8cdde46e573ad2619f9792e` | | Browser esp-round | `01ae46a21138a79bbf02672422a295fbac518ab5e54cf84304a3273a8212b3fe` | `9b49648b447fe3a010342c1495378c3a8f466aeab159b7b3ed74b6fa1b3ecf1a` | | Browser 720p | `6d8fd57530af996659a353214dc4d503671498e36e36eb77d7f175ba27d3b75a` | `4c37dd505ef9e9913ec859129b619a1258109203f88a4da15c129e27286cf140` | ### Historical compact initial viewport Browser replay JPEG SHA-256 `7ad45b4ca6a1d74e53bac0e4ecfa8b3d45a05fd2762d2d17f6b53b9640114591` for smoothie-glcd. The historical title repeats in the lead card. The unknown-value explanation fits. Elapsed and Remaining start at the scroll edge. No control was activated.

### Existing Markdown review (recorded at earlier revision) — live-job-time.md
Source: [live-job-time.md](../../../../docs/research/screen-reviews/universal/live-job-time.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/live-job-time.yaml: # Live job time Source is `examples/interface-sets/universal/live-job-time.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `d54df26e004a39e5a279539ea4bc961177b572e7819243b00924f65606fa4b8e`). The timing explanation and both complete Unknown values fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `cc0bff2e3ff4b22daea037eb9d62745471755a51b13e6e9b58395b0dc4b2a9ad`. Historical title repeats. Timing guidance fits and counters begin near the scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `f14e0b4e144ee796c13739170ffe689d631e5cbb5d6bcfc1e99d7ee25405b4cf`. Unknown timing and byte-count placeholders and Refresh fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R20 R20-S14 actual operator navigation
Synthetic read-only browser preview lathe, esp-square; staged YAML SHA-256 f1865054eb3bbea44f651faa8d5e6f6a88623942eecfd00787cbbbfaa9366cbd. R20-S14-F5: Job timing: 2m05s, 4m10s, 250 B and 1 kB.; R20-S14-F6: Verified elapsed and remaining state.. See docs/research/shift-notes.html#ref-R20-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S20 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 f1865054eb3bbea44f651faa8d5e6f6a88623942eecfd00787cbbbfaa9366cbd. R20-S20-F5: Timing values 0:02:05 and 0:04:10.; R20-S20-F6: Harness format expectation mismatched, not product data failure.. See docs/research/shift-notes.html#ref-R20-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S21 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 f1865054eb3bbea44f651faa8d5e6f6a88623942eecfd00787cbbbfaa9366cbd. R20-S21-F4: Timing shows elapsed 2m05s, No reading estimate.; R20-S21-F5: Timing state verified.. See docs/research/shift-notes.html#ref-R20-S21, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S23 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 f1865054eb3bbea44f651faa8d5e6f6a88623942eecfd00787cbbbfaa9366cbd. R20-S23-F5: Timing: 0:04:10 remaining, 0:02:05 elapsed, 250 B processed, 1.0 kB total.; R20-S23-F6: Actual timing observation matches numeric telemetry and format.. See docs/research/shift-notes.html#ref-R20-S23, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R26 astra-75-2: isolated comparison
Only passive bound text wrapping, max-lines and measured text roles. Exact nodes, layouts, data bindings, guards, all navigation/typed events, and wording retained; no change to data validity or machine behavior. 3/3 matching static pairs. Round original already shows all four labels/readings including Stale and No reading; candidate shrinks them unnecessarily. Keep original. Bar original already fits all four readings; candidate shrinks them, no improved visibility. Keep original. Wide original already fits every reading, candidate makes them smaller; no benefit. No production change or workflow approval. Baseline `f1865054eb3bbea44f651faa8d5e6f6a88623942eecfd00787cbbbfaa9366cbd`; draft `1c2ca7efab4b19931b8b4438016b67f0d045398dbd1931da24bbb82cf98e2453`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r26-astra-75-2).
