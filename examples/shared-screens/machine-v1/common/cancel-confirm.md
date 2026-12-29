# Cancel job? — screen design history

**Source:** [cancel-confirm.yaml](cancel-confirm.yaml) · ID `machine-v1-common-cancel-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `679480818e8f1521e2e2fb7eaa2a0e0fe4013a4c9f6d2b7584825a8525ce4498` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before ending the running job. It should make clear which job is affected and offer an obvious way to keep it.

- Root kind: `container`.
- Component/node kinds in current source: `container` (40), `text` (40), `button` (32), `back` (16), `job_cancel` (8), `machine_request` (8), `navigate` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Cancel job?`, `Job path unavailable`, `Job state unavailable`, `Job control not permitted`, `Keep job`, `Cancel job now`, `Ends the job.`, `Back`, `Stop`, `Cancel`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 27}`; `{"shape": "round", "max_width": 479, "min_height": 320, "max_height": 479, "priority": 28}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 30}`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Cancel job…] Cancel job?
- Prusa: Home > [Job] Job > [Cancel job…] Cancel job?
- CNC: CNC operating modes > [Job] Job > [Machining monitor] Machining monitor > [Cancel…] Cancel job?

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (8, not a reachability claim): [job.md](../../../interface-sets/cnc/job.md), [job.md](../../../interface-sets/laser/job.md), [job.md](../../../interface-sets/lathe/job.md), [job.md](../../../interface-sets/plotter/job.md), [job.md](../../../interface-sets/printer/job.md), [job.md](../../../interface-sets/universal/job.md), [job.md](job.md), [workflow.md](../jobs/workflow.md).

Shared body for 9 explicit aliases: [cnc/cancel-confirm.yaml](../../../interface-sets/cnc/cancel-confirm.md), [laser/cancel-confirm.yaml](../../../interface-sets/laser/cancel-confirm.md), [lathe/cancel-confirm.yaml](../../../interface-sets/lathe/cancel-confirm.md), [marlin/cancel-confirm.yaml](../../../interface-sets/marlin/cancel-confirm.md), [plotter/cancel-confirm.yaml](../../../interface-sets/plotter/cancel-confirm.md), [printer/cancel-confirm.yaml](../../../interface-sets/printer/cancel-confirm.md), [prusa/cancel-confirm.yaml](../../../interface-sets/prusa/cancel-confirm.md), [smoothie-glcd/cancel-confirm.yaml](../../../interface-sets/smoothie-glcd/cancel-confirm.md), [universal/cancel-confirm.yaml](../../../interface-sets/universal/cancel-confirm.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2123/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+17/−12).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+18/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+493/−70).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-18 · Agent report (not independent verification), Codex 01a289d3-3a9d-7ce2-a723-1d30632f0737: examples/shared-screens/machine-v1/common/cancel-confirm.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 48. All four captures show no active job, yet 800×480 allocates two very large decision tiles, including disabled Cancel job now. The round view has a large gap between state and choices. On 144p and the short bar the inactive decision remains prominent. The important active review is unseen. The existing context captures epoch, session, a job-state eligibility Boolean and path; a reported name or last choice is not an authorized cancellation identity. Proposal 1: empty_state · revise | n7 | Show a centered empty_state only for a verified inactive job state with no outstanding delivery or changed context. Retain the task title and existing safe Back action and shell exits. For missing/untrusted state show Job state unavailable. Preserve a changed-job warning until fresh review; do not let an idle transition silently erase an outcome. | The current no-active predicate also catches missing and unrecognized state. It can hide a changed review, and simply removing the pair would change the safe exit's focus identity. Proposal 2: alert · revise | locked-job-cancel | Keep delivery feedback and context-change feedback independently visible using nondismissible bounded alerts where appropriate. Distinguish unavailable capability from verified denial. Retain the original context capture and changed latch, require the captured nonempty path to match the current authorized context at activation, and preserve every delivery exclusion. Show Back instead of Keep job after dispatch when leaving cannot undo the request. | The existing precedence can mask delivery feedback behind cancelling or changed state. A missing job.cancel capability is not necessarily a host permission denial. A short alert cannot store or correlate cancellation results. Proposal 3: scroll_area · accept | n6 | Put the full wrapped identity, reported state and Ends the job consequence in one labeled vertical reading viewport when necessary. Retain Reviewing, Reported, Last report and unverified provenance. Keep choice buttons and Stop navigation outside it. | Long paths remain distinguishable without clipping the final filename or obscuring the safe choice. Proposal 4: stack · accept | dismiss-cancellation | Group Keep job and Cancel job now in equal-width separated targets, center their icons and labels and use a persistent themed disabled border. Keep the safe action first in focus order. On wide roots use spare height for the reviewed identity; avoid the round middle gap when content fits. | Balances intentional commitment against the obvious safe exit without a second confirmation overlay. Checks/uncertainties: Test all nine callers with idle, selected, complete, failed, unknown, starting, running, paused, suspended, pause_requested, resume_requested and cancelling states. Preserve the narrower dispatch-eligible state set. | Only an unchanged captured context, authorized capability and explicit activation may issue job_cancel with screen.cancel_path. Never use session.job_path or reported_name as the payload. | Simulate pending, not_sent, uncertain, acknowledged, duplicate input, path change, session/epoch change and interruption; never infer stopped motion from acknowledgement. | Check long near-identical mono paths, full physical reading, priority of Keep/Back, exit and Stop separation on the circle and both short rectangles. Stop pushes its own route. | Only inactive layouts are supplied. Context initialization timing, actual host authority, request correlation and behavior after reconnect need evidence. A slide, sheet or hold is not a substitute for the existing explicit review and guards.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/cancel-confirm.yaml: 3.49-inch bar, landscape cnc/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/cancel-confirm.yaml: 3.49-inch bar, landscape laser/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/cancel-confirm.yaml: 3.49-inch bar, landscape lathe/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/cancel-confirm.yaml: 3.49-inch bar, landscape marlin/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/cancel-confirm.yaml: 3.49-inch bar, landscape plotter/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/cancel-confirm.yaml: 3.49-inch bar, landscape printer/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/cancel-confirm.yaml: 3.49-inch bar, landscape prusa/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/cancel-confirm.yaml: 3.49-inch bar, landscape smoothie-glcd/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/cancel-confirm.yaml: 3.49-inch bar, landscape universal/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/cancel-confirm.yaml: 2.41-inch cnc/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/cancel-confirm.yaml: 2.41-inch laser/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/cancel-confirm.yaml: 2.41-inch lathe/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/cancel-confirm.yaml: 2.41-inch marlin/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/cancel-confirm.yaml: 2.41-inch plotter/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/cancel-confirm.yaml: 2.41-inch printer/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/cancel-confirm.yaml: 2.41-inch prusa/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/cancel-confirm.yaml: 2.41-inch smoothie-glcd/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/cancel-confirm.yaml: 2.41-inch universal/cancel-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/cancel-confirm.yaml: 1.85-inch round cnc/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/cancel-confirm.yaml: 1.85-inch round laser/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/cancel-confirm.yaml: 1.85-inch round lathe/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/cancel-confirm.yaml: 1.85-inch round marlin/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/cancel-confirm.yaml: 1.85-inch round plotter/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/cancel-confirm.yaml: 1.85-inch round printer/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/cancel-confirm.yaml: 1.85-inch round prusa/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/cancel-confirm.yaml: 1.85-inch round smoothie-glcd/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/cancel-confirm.yaml: 1.85-inch round universal/cancel-confirm.yaml 4 14.4 x 4.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/cancel-confirm.yaml: 3.49-inch bar, portrait cnc/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/cancel-confirm.yaml: 3.49-inch bar, portrait laser/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/cancel-confirm.yaml: 3.49-inch bar, portrait lathe/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/cancel-confirm.yaml: 3.49-inch bar, portrait marlin/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/cancel-confirm.yaml: 3.49-inch bar, portrait plotter/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/cancel-confirm.yaml: 3.49-inch bar, portrait printer/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/cancel-confirm.yaml: 3.49-inch bar, portrait prusa/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/cancel-confirm.yaml: 3.49-inch bar, portrait smoothie-glcd/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/cancel-confirm.yaml: 3.49-inch bar, portrait universal/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-23
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-23). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/cancel-confirm.yaml: Cancel job?: Cancellation is tied to the job being reviewed. If controller playback changes before the request is sent, the old confirmation cannot cancel the replacement job. Session transcript line 15049. Cancel confirmation checks that the reviewed job still matches controller playback when the command is sent. Before route examples/interface-sets/marlin/cancel-confirm.yaml · source SHA-256 3530243a405317b19de52750b040b4de4e799c98e970281d3606bb80acc6f07e After route examples/interface-sets/marlin/cancel-confirm.yaml · source SHA-256 c38f47f851a6b4b1d9c8d739942f14068e0d0481bd5d7f7def834b773f4487d3

### Historical comparison or proposal — research-screen-comparisons.html #comparison-7
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-7). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/cancel-confirm.yaml: Cancel job?: The cancellation surface distinguishes pending, unsent, acknowledged and uncertain requests, and prevents duplicate submission while awaiting a result. Session transcript line 14676. Keep Back and Stop at the bottom of the jog screen, with Exact and Map available in the scrollable controls on standard-height displays. Before route examples/interface-sets/lathe/cancel-confirm.yaml · source SHA-256 6b603e93640cd5982b41531d5b34f114dca118475a9b007068317e1cc61e32fc After route examples/interface-sets/lathe/cancel-confirm.yaml · source SHA-256 c8d86764a0efd9591c371cda1ccb0874705490090dad847fc222f1d85074c24c

### Historical comparison or proposal — astra-screen-design.html #cancel-confirm-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#cancel-confirm-0-2). Historic evidence; reconcile actual current revision before acting.

Give the cancellation decision the full width it needs: Keep job · 80 × 60 → 166 × 59 px The narrow portrait render truncates the destructive action while leaving most of the display empty. Stack the two choices as equal full-width buttons with inline symbols, retaining the separate Back and Stop footer. On rectangular panels, give the decision tiles more height and center the consequence beneath them. On the round shared layout, enlarge and separate the decision row from the emergency footer. Keep the shortest layouts and compact round fallback unchanged because additional height risks clipping. The narrow portrait title lacks a symbol, which needs a structural edit outside this patch. Unpictured roots, populated job paths, enabled cancellation and round-edge clearance remain unverified. Review Universal Large eligibility separately against the requested threshold above 800 × 600, particularly the 600 × 450, 640 × 480 and 800 × 480 presets.

### Historical comparison or proposal — astra-screen-design.html #cancel-confirm-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#cancel-confirm-0-0). Historic evidence; reconcile actual current revision before acting.

Give the cancellation decision the full width it needs: Keep job · 169 × 96 → 169 × 156 px The narrow portrait render truncates the destructive action while leaving most of the display empty. Stack the two choices as equal full-width buttons with inline symbols, retaining the separate Back and Stop footer. On rectangular panels, give the decision tiles more height and center the consequence beneath them. On the round shared layout, enlarge and separate the decision row from the emergency footer. Keep the shortest layouts and compact round fallback unchanged because additional height risks clipping. The narrow portrait title lacks a symbol, which needs a structural edit outside this patch. Unpictured roots, populated job paths, enabled cancellation and round-edge clearance remain unverified. Review Universal Large eligibility separately against the requested threshold above 800 × 600, particularly the 600 × 450, 640 × 480 and 800 × 480 presets.

### Historical comparison or proposal — astra-screen-design.html #cancel-confirm-0-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#cancel-confirm-0-1). Historic evidence; reconcile actual current revision before acting.

Give the cancellation decision the full width it needs: Keep job · 385 × 104 → 385 × 201 px The narrow portrait render truncates the destructive action while leaving most of the display empty. Stack the two choices as equal full-width buttons with inline symbols, retaining the separate Back and Stop footer. On rectangular panels, give the decision tiles more height and center the consequence beneath them. On the round shared layout, enlarge and separate the decision row from the emergency footer. Keep the shortest layouts and compact round fallback unchanged because additional height risks clipping. The narrow portrait title lacks a symbol, which needs a structural edit outside this patch. Unpictured roots, populated job paths, enabled cancellation and round-edge clearance remain unverified. Review Universal Large eligibility separately against the requested threshold above 800 × 600, particularly the 600 × 450, 640 × 480 and 800 × 480 presets.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Cancellation without a verified filename: Identical screens at each size. Both show a disabled cancellation button. Only the service tests can show whether a direct request is refused.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../../docs/research/screen-reviews/cnc/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/cancel-confirm.yaml: # CNC Cancel Confirm Browser default-theme start frame at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Reviewed the compact frame at target dimensions from the harness JPEG and the round and landscape frames in scaled contact sheets. Exact scene hashes and capture reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). The round title truncates to “Cancel…” although the advisory and both choices remain distinguishable. Compact and landscape show the full title and disabled cancel action. No command was sent. See [shared findings](../shared-causes.md) for round titles and the scroll marker. Scrolled, focused, alternate theme and native states remain open where applicable. ## Current simulated cancellation The matching WebAssembly runtime loaded the current reviewed-job guard at 360×360 round, 256×144 and 640×172. It displayed the captured path, emitted one cancellation intent to the fixture, and displayed the observed cancelling state. A repeated activation while pending emitted no second request. Changing the reported path disabled the control and showed the reopen instruction. Disconnect likewise disabled cancellation and prompted reconnection. These checks exercised button focus and synthetic snapshots. Real controller response and rendered fit remain open.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../../docs/research/screen-reviews/laser/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/cancel-confirm.yaml: # Laser cancel confirm ## Browser initial 256×144 Warning copy, disabled cancel and return are distinct. No control was activated. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. No controller action was exercised. ## Browser initial 360×360 round The heading renders as “Cancel…”. The frame predates the [shared two-line title repair](../shared-causes.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. ## Browser initial 1280×720 desktop The full title and both choices fit. The cancel choice is disabled in this fixture. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../../docs/research/screen-reviews/lathe/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/cancel-confirm.yaml: # Lathe cancel confirm ## Browser initial 256×144 Warning copy, disabled cancel and return are distinct. No control was activated. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. No controller action was exercised. ## Browser initial 360×360 round The heading renders as “Cancel…”. The frame predates the [shared two-line title repair](../shared-causes.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `b6d1e67eb225bf16d5480b5922779042cffa09fe801344143f1f1323b467e539`. ## Browser initial 1280×720 desktop The full title and both choices fit. The cancel choice is disabled in this fixture. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `356cac9124a7b6c78bebd7cd3ce1c16831921d3643fa94acd931daeef8df739d`.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../../docs/research/screen-reviews/marlin/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/cancel-confirm.yaml: # Marlin cancel confirm ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`. Alternate states and interactions need separate evidence. ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning wraps across two lines. The disabled cancel and return captions are legible. No machine action was exercised. JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. ## Round browser consequence copy 360×360 round viewport. Complete warning and both choices fit. The heading is truncated to “Cancel…”. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The heading, full warning and both choices are visible. Cancel remains disabled in this state. No machine action was exercised. JPEG SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../../docs/research/screen-reviews/plotter/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/cancel-confirm.yaml: # Plotter cancel confirm ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`. Alternate states and interactions need separate evidence. ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning wraps across two lines. The disabled cancel and return captions are legible. No machine action was exercised. JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. ## Round browser consequence copy 360×360 round viewport. Complete warning and both choices fit. The heading is truncated to “Cancel…”. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The heading, full warning and both choices are visible. Cancel remains disabled in this state. No machine action was exercised. JPEG SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../../docs/research/screen-reviews/printer/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/cancel-confirm.yaml: # Printer cancel confirm ## Browser initial 256×144 The explanatory copy, disabled cancel and enabled return are distinguishable. A selected active job remains a separate fixture. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `8740c9882c682f814fe8250d249a3fdff250512f6f57813ec40c0cbb130daff8`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay The disabled cancellation and enabled return remain distinguishable. The longer title wraps to two lines. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `a61eb6e6420fbe7d8020fc892a75e36b082a2e7015b04ec8295f1ab5e8c6c3c3`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 Warning and both actions fit. Cancelling remains disabled with the idle fixture. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `c551487c7d3a7458c52b142a2caab8788271f5ccaf0723737183151677dc379b`. Viewed in the desktop overview. No active controller.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../../docs/research/screen-reviews/prusa/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/cancel-confirm.yaml: # Prusa cancel confirm ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`. Alternate states and interactions need separate evidence. ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning wraps across two lines. The disabled cancel and return captions are legible. No machine action was exercised. JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. ## Round browser consequence copy 360×360 round viewport. Complete warning and both choices fit. The heading is truncated to “Cancel…”. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The heading, full warning and both choices are visible. Cancel remains disabled in this state. No machine action was exercised. JPEG SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../../docs/research/screen-reviews/smoothie-glcd/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/cancel-confirm.yaml: # Smoothie Glcd cancel confirm ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`. Alternate states and interactions need separate evidence. ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning wraps across two lines. The disabled cancel and return captions are legible. No machine action was exercised. JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. ## Round browser consequence copy 360×360 round viewport. Complete warning and both choices fit. The heading is truncated to “Cancel…”. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `7120e5a641579f9b7710e1a676be8d575c9ff5b9d6895d99a5ba211319601c52`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The heading, full warning and both choices are visible. Cancel remains disabled in this state. No machine action was exercised. JPEG SHA-256 `7e8be90412b18fe32b58cfc02d6271de4c865e3672c6f882b9f528f72bc1c96f`.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../../docs/research/screen-reviews/universal/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/cancel-confirm.yaml: # Universal cancel confirm ## Browser initial 256×144 The explanatory copy, disabled cancel and enabled return are distinguishable. A selected active job remains a separate fixture. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `8740c9882c682f814fe8250d249a3fdff250512f6f57813ec40c0cbb130daff8`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay The disabled cancellation and enabled return remain distinguishable. The longer title wraps to two lines. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `a61eb6e6420fbe7d8020fc892a75e36b082a2e7015b04ec8295f1ab5e8c6c3c3`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 Warning and both actions fit. Cancelling remains disabled with the idle fixture. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `c551487c7d3a7458c52b142a2caab8788271f5ccaf0723737183151677dc379b`. Viewed in the desktop overview. No active controller.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R24 R24-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 679480818e8f1521e2e2fb7eaa2a0e0fe4013a4c9f6d2b7584825a8525ce4498. R24-S1-F3: Last report path, identity unverified and locked-control reason are legible. Keep job is separate from the muted cancellation button.; R24-S1-F4: Same cancellation safeguard verified; no control command.. See docs/research/shift-notes.html#ref-R24-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 679480818e8f1521e2e2fb7eaa2a0e0fe4013a4c9f6d2b7584825a8525ce4498. R24-S2-F3: Cancel needs the job file name, not reported. Keep job and disabled Cancel now are separate; extensive empty area.; R24-S2-F4: Same safeguard verified, no actual cancellation.. See docs/research/shift-notes.html#ref-R24-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S8 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 679480818e8f1521e2e2fb7eaa2a0e0fe4013a4c9f6d2b7584825a8525ce4498. R24-S8-F3: Cancel confirmation shows unverified file identity, Keep job, disabled Cancel now.; R24-S8-F4: Same disabled cancellation control verified.. See docs/research/shift-notes.html#ref-R24-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S9 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 679480818e8f1521e2e2fb7eaa2a0e0fe4013a4c9f6d2b7584825a8525ce4498. R24-S9-F3: Cancel confirmation shows unverified file identity, Keep job, disabled Cancel now.; R24-S9-F4: Same disabled cancellation control verified.. See docs/research/shift-notes.html#ref-R24-S9, exact trace and actual capture. No production change or physical qualification.
