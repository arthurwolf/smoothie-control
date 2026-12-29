# Cancel job? — screen design history

**Source:** [cancel-confirm.yaml](cancel-confirm.yaml) · ID `universal-small-cancel-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2e14dbd3d7ec6f9a03e8cae8c6671cb9b92ede077fe5b5bcf77abd18c49c22fb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before ending the running job. It should make clear which job is affected and offer an obvious way to keep it.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `text` (35), `button` (28), `back` (14), `job_cancel` (7), `machine_request` (7), `navigate` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Cancel job?`, `Job path unavailable`, `Job state unavailable`, `Job control not permitted`, `Keep job`, `Cancel job now`, `Ends the job.`, `Back`, `Stop`, `Cancel`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "round", "max_width": 240, "min_height": 160, "max_height": 240, "priority": 27}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 29}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Cancel job…] Cancel job?
- Machine dashboard > [Job] Job > [Turning monitor] Turning monitor > [Cancel…] Cancel job?
- Machine dashboard > [Job] Job > [Drawing monitor] Drawing monitor > [Cancel…] Cancel job?

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [job-center.md](job-center.md), [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+519/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+32/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+12/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1852/−193).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+29/−369).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+14/−9).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+432/−62).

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

Catalogue case 380. All four simulated views show No active job to cancel, a usable Keep job and disabled Cancel job now. At 800×480 the inactive pair occupies a dominating band above substantial unused space; the circle, micro and short bar also spend valuable space on a choice with no active target. The consequential case is unseen. The source captures a path plus epoch, session and job-eligibility context; reported names and last choices are not equivalent to the captured file. Proposal 1: empty_state · accept | n7 | When a confirmed inactive job state has no outstanding cancellation result or changed context, center No active job to cancel in the remaining body. Suppress the redundant Keep/Cancel pair in this branch only. Retain Cancel job? and persistent exits. Treat unknown state separately. | Makes the idle result intelligible without pretending a job can be kept. Proposal 2: code · revise | n6 | Prefer a separate provenance label followed by the exact character-wrapped monospace path in the main reading viewport on all constrained roots. Compare medium block code on wide roots only for supported lengths with verified traversal. Preserve Reviewing, Reported, Last report and Last choice · unverified precedence; only screen.cancel_path may be requested. | code.block is a horizontally scrolling container capped at 400 characters, and small uses micro rather than the mono role. It does not guarantee physical reading access to a distinguishing suffix. Proposal 3: alert · accept | locked-job-cancel and n7 | Use a small nonclosable alert for failed identity checks, changed context, unsupported authority, not-sent and uncertain requests. Keep delivery status independent of reported job state so cancelling or inactive cannot mask a previously uncertain request. State accepted as accepted, not stopped. | Prevents a reassuring state label from concealing an unresolved cancellation. Proposal 4: stack · revise | dismiss-cancellation and n10/n9 | Keep the immediate Ends the job consequence before distinct equal-width buttons, with the existing destructive treatment and full Cancel job now caption where possible. Set or verify initial focus using the supported focus mechanism on the safe exit. Use Back for pending, uncertain, acknowledged or cancelling rather than implying undo; retain the original back action. Preserve the complete captured-context equality and eligibility checks on the actual command. | Changing the caption after a request is appropriate only when a cancellation has actually been attempted; not_sent may still allow deliberate retry. stack does not itself set initial focus. Proposal 5: scroll_area · accept | n6–n7 | Use one bounded vertical review region for overflowing path, state and reasons; keep decision buttons and shell outside where possible. On micro allow full reading via encoder and touch before commitment. | Retains full identity on short panels without shrinking the confirmation targets. Checks/uncertainties: Test idle, selected, complete, failed and unknown separately from starting, running, paused, suspended, pause_requested, resume_requested and cancelling. Resume-requested may be captured but is not an enabled cancellation state in the supplied action. | Check path changes, removed path, identical basenames, session/epoch changes, changed-context latch and stale choices. Reject missing or changed captured identity, permission failure, pending, uncertain and accepted repeat attempts. | Simulate exactly one job_cancel with the reviewed captured path. Check touch drags, repeated input, physical focus, long-text review, resize and safe return to every caller. Stop remains a separate push. | No active review, delivery transitions or host job-identity guarantees are pictured. Historical icon-only or sheet-based cancellation proposals would reduce explicit consequence, identity or exit clarity.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/cancel-confirm.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/cancel-confirm.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/cancel-confirm.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/cancel-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/cancel-confirm.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #cancel-confirm-1-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#cancel-confirm-1-0). Historic evidence; reconcile actual current revision before acting.

Give the cancellation decision the full width it needs: Keep job · 174 × 96 → 174 × 156 px The narrow portrait render truncates the destructive action while leaving most of the display empty. Stack the two choices as equal full-width buttons with inline symbols, retaining the separate Back and Stop footer. On rectangular panels, give the decision tiles more height and center the consequence beneath them. On the round shared layout, enlarge and separate the decision row from the emergency footer. Keep the shortest layouts and compact round fallback unchanged because additional height risks clipping. The narrow portrait title lacks a symbol, which needs a structural edit outside this patch. Unpictured roots, populated job paths, enabled cancellation and round-edge clearance remain unverified. Review Universal Large eligibility separately against the requested threshold above 800 × 600, particularly the 600 × 450, 640 × 480 and 800 × 480 presets.

### Existing Markdown review (recorded at earlier revision) — cancel-confirm.md
Source: [cancel-confirm.md](../../../docs/research/screen-reviews/universal-small/cancel-confirm.md). Historic evidence; reconcile actual current revision before acting.

# Universal Small cancel confirm ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/cancel-confirm.md). SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. Alternate states and interactions need separate evidence. ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. The complete warning wraps across two lines. The disabled cancel and return captions are legible. No machine action was exercised. JPEG SHA-256 `69da6891ac60787d780f6d92c160729a72bd54b7d43409dba52f7f68291afbfc`. ## Round browser consequence copy 360×360 round viewport. Complete warning and both choices fit. The compact Universal Small layout shows the full heading. The older standard layout truncates it to “Cancel…”. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `197eb30dde30b2abc0dae2f3ccfe164bdb051ba76954ca4b588056a3356f8b1f`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The heading, full warning and both choices are visible. Cancel remains disabled in this state. No machine action was exercised. JPEG SHA-256 `a26ac1ac3bd894214f310964252eed76275eb41ef20411a33cddc9d9c8d80548`. The rebuilt browser theme matrix uses the synthetic qualification profile. Reviewed Material, Cyberpunk, Light and Blueprint at 360×360 round, 256×144 rectangular, and 360×360 round within a 390 px browser viewport. The title, consequence copy and Keep job / return fit at each size in all four palettes. The disabled Cancel job now is visibly subdued and the separate Stop action remains distinct. The 390 px browser presentation shows the Stop focus outline, including on Light. No cancellation or stop was invoked. | Browser preview | Material JPEG SHA-256 | Cyberpunk JPEG SHA-256 | Light JPEG SHA-256 | Blueprint JPEG SHA-256 | | --- | --- | --- | --- | --- | | Round | `2aec8753dea53bcb6c864245bf8902ed77583678a2e44370654c5b31ba07c420` | `bd72b7353f716a62d994e68305b5de70e4809efa598ff537d1ae67727ee7c17a` | `8e934c1e18c0181b9a063d83dbf1c39b82fce91c72ebdd1b5223513675789343` | `78975cff7f7666c97c1c1c322938e40badc8b2db4533a1f09d317c2b9896311e` | | Compact rectangle | `8740c9882c682f814fe8250d249a3fdff250512f6f57813ec40c0cbb130daff8` | `c1ed911acb9f107120d847c6ae161880f6acf7bc979cc591862341b4a8b632e6` | `0901bf8efdc40b254fdf95fdbd8f49fd8bbc823addbc042facebb37097711c48` | `fda1617505aadb0086bd418b2110bb54fe1beb97cc0c6291755671b4df2b2adf` | | Narrow browser, round panel | `3a2554bc4801458a2647f65f67d8a1896cf9a000505f88ae8b03112e17ce8eba` | `0054c525d7c92a9e4a85609541c886999b1fdcadb0c8ed54af726b6c5b27f11a` | `527a1b6b2b177d697268ba300bc0738c4ee647176208bce56d0b060b320daed4` | `27181f73a96953393ba620e85fc75ee3dc11855a8d0a2a23369116b690262282` |

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
